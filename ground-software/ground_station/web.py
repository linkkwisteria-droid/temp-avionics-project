"""網頁介面。只在本機開放（127.0.0.1），給附近的人看的網頁在控制板的 WiFi 熱點上。"""

from __future__ import annotations

import json
import sys
import threading
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

from .link import ReplayLink, SerialLink
from .recorder import Recorder
from .station import Station

WEB = Path(__file__).parent / "web"
FILES = {
    "/": ("index.html", "text/html; charset=utf-8"),
    "/app.js": ("app.js", "text/javascript; charset=utf-8"),
    "/style.css": ("style.css", "text/css; charset=utf-8"),
}
MAX_BODY = 10_000
AIM_PERIOD_S = 0.1


def make_server(station: Station, port: int) -> ThreadingHTTPServer:
    class Handler(BaseHTTPRequestHandler):
        def log_message(self, *_: object) -> None:
            pass

        def _allowed(self) -> bool:
            # 同一台電腦上的其他網站也能對 127.0.0.1 發出請求，
            # 檢查 Host 與 Origin 才能確定是我們自己的頁面。
            hosts = {f"127.0.0.1:{self.server.server_port}", f"localhost:{self.server.server_port}"}
            origin = self.headers.get("Origin")
            if self.headers.get("Host") in hosts and (
                origin is None or origin in {f"http://{h}" for h in hosts}
            ):
                return True
            self._reply(403, "application/json", b'{"error":"forbidden"}')
            return False

        def _reply(self, status: int, kind: str, body: bytes) -> None:
            self.send_response(status)
            self.send_header("Content-Type", kind)
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(body)

        def _json(self, status: int, value: object) -> None:
            self._reply(status, "application/json", json.dumps(value).encode())

        def do_GET(self) -> None:
            if not self._allowed():
                return
            if self.path in FILES:
                name, kind = FILES[self.path]
                self._reply(200, kind, (WEB / name).read_bytes())
            elif self.path == "/api/state":
                self._json(200, station.snapshot())
            elif self.path == "/video.mjpg":
                self._video()
            else:
                self._json(404, {"error": "not found"})

        def _video(self) -> None:
            self.send_response(200)
            self.send_header("Content-Type", "multipart/x-mixed-replace; boundary=frame")
            self.end_headers()
            seen = 0
            try:
                while not stopping.is_set():
                    seen, jpeg = station.wait_frame(seen, 1.0)
                    if jpeg is None:
                        continue
                    header = f"--frame\r\nContent-Type: image/jpeg\r\nContent-Length: {len(jpeg)}\r\n\r\n"
                    self.wfile.write(header.encode() + jpeg + b"\r\n")
            except OSError:
                pass  # 瀏覽器關掉頁面

        def do_POST(self) -> None:
            if not self._allowed():
                return
            if self.path != "/api/command":
                self._json(404, {"error": "not found"})
                return
            try:
                length = int(self.headers.get("Content-Length", 0))
                if not 0 < length <= MAX_BODY:
                    raise ValueError("內容長度不正確")
                body = json.loads(self.rfile.read(length))
                if not isinstance(body, dict):
                    raise ValueError("格式錯誤")
                station.command(body.get("name"), body.get("value"))
            except (ValueError, UnicodeDecodeError) as error:
                self._json(400, {"error": str(error)})
                return
            self._json(200, {"ok": True})

    stopping = threading.Event()
    server = ThreadingHTTPServer(("127.0.0.1", port), Handler)
    server.daemon_threads = True
    server.stopping = stopping
    return server


def serve(args) -> int:
    link = ReplayLink(args.replay, args.speed) if args.replay else SerialLink(args.port, args.baud)
    stop = threading.Event()
    with Recorder(args.out) as recorder:
        try:
            station = Station(link, recorder, args.settings)
        except (ValueError, OSError) as error:
            print(f"設定檔有問題（{args.settings}）：{error}", file=sys.stderr)
            return 1
        try:
            server = make_server(station, args.http_port)
        except OSError as error:
            print(f"無法開啟連接埠 {args.http_port}：{error}", file=sys.stderr)
            return 1

        def aim_loop() -> None:
            while not stop.wait(AIM_PERIOD_S):
                station.send_aim()

        workers = [
            threading.Thread(target=link.run, args=(station.handle, stop), daemon=True),
            threading.Thread(target=aim_loop, daemon=True),
        ]
        for worker in workers:
            worker.start()
        url = f"http://127.0.0.1:{server.server_port}/"
        print(f"地面站：{url}（按 Ctrl+C 停止）")
        if not args.no_browser:
            webbrowser.open(url)
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            print("已停止")
        finally:
            stop.set()
            server.stopping.set()
            server.server_close()
            for worker in workers:
                worker.join(timeout=2)
            print(f"已存檔：{recorder.raw_path}、{recorder.csv_path}")
    return 0
