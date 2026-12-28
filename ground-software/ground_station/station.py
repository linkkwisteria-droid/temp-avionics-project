"""地面站的核心：收資料、存檔、判斷警報、計算追箭角度。網頁只負責顯示。"""

from __future__ import annotations

import json
import math
import threading
import time
from collections import deque
from dataclasses import asdict, dataclass, fields
from pathlib import Path

from .protocol import Telemetry, flag_names, missed_packets, parse_line
from .recorder import Recorder
from .tracking import Tracker

HISTORY = 3600
BAD_FLAGS = {
    "ALTITUDE_INVALID": "氣壓計沒有讀值",
    "ACCEL_INVALID": "加速度計沒有讀值",
    "SELF_TEST_FAILED": "空中端自我檢查失敗",
    "LOG_FAILED": "空中端 microSD 沒有在記錄",
}


@dataclass
class Settings:
    distance_m: float = 100.0  # 地面站到發射架
    bearing_deg: float = 0.0  # 從地面站看發射架的方位角，北 = 0、東 = 90
    height_m: float = 0.0  # 地面站比發射架高多少
    pan_trim_deg: float = 0.0
    tilt_trim_deg: float = 0.0
    link_lost_s: float = 5.0
    battery_low_v: float = 3.5

    LIMITS = {
        "distance_m": (1.0, 5000.0),
        "bearing_deg": (0.0, 360.0),
        "height_m": (-500.0, 500.0),
        "pan_trim_deg": (-45.0, 45.0),
        "tilt_trim_deg": (-45.0, 45.0),
        "link_lost_s": (2.0, 60.0),
        "battery_low_v": (2.5, 4.2),
    }

    def update(self, values: dict) -> None:
        """全部檢查通過才套用，不會只改到一半。"""
        checked = {}
        for name, value in values.items():
            if name not in self.LIMITS:
                raise ValueError(f"沒有這個設定：{name}")
            if isinstance(value, bool) or not isinstance(value, (int, float)) or not math.isfinite(value):
                raise ValueError(f"{name} 必須是數字")
            low, high = self.LIMITS[name]
            if not low <= value <= high:
                raise ValueError(f"{name} 必須在 {low:g} 到 {high:g} 之間")
            checked[name] = float(value)
        for name, value in checked.items():
            setattr(self, name, value)

    @classmethod
    def load(cls, path: Path) -> "Settings":
        settings = cls()
        if path.is_file():
            settings.update(json.loads(path.read_text(encoding="utf-8")))
        return settings

    def save(self, path: Path) -> None:
        # 先寫暫存檔再改名：寫到一半斷電也不會弄壞原本的設定。
        temporary = path.with_suffix(".tmp")
        temporary.write_text(json.dumps(asdict(self), indent=2), encoding="utf-8")
        temporary.replace(path)


class Station:
    def __init__(self, link, recorder: Recorder, settings_path: Path, clock=time.monotonic) -> None:
        self.link = link
        self.settings = Settings.load(settings_path)
        self.tracker = Tracker()
        self._settings_path = settings_path
        self._recorder = recorder
        self._clock = clock
        self._lock = threading.RLock()
        self._latest: Telemetry | None = None
        self._latest_at = 0.0
        self._history: deque[list] = deque(maxlen=HISTORY)
        self._events: deque[dict] = deque(maxlen=100)
        self._event_id = 0
        self._received = self._missed = self._bad = 0
        self._max_altitude = 0.0
        self._gimbal: dict | None = None
        self._gimbal_at = 0.0
        self._frame: bytes | None = None
        self._frame_id = 0
        self._frame_at = 0.0
        self.frame_ready = threading.Condition()

    # ---- 收資料 ----
    def handle(self, item: str | bytes) -> None:
        if isinstance(item, bytes):
            self._handle_frame(item)
        else:
            self._handle_line(item)

    def _handle_frame(self, jpeg: bytes) -> None:
        with self._lock:
            self._recorder.write_frame(jpeg)
        with self.frame_ready:
            self._frame, self._frame_at = jpeg, self._clock()
            self._frame_id += 1
            self.frame_ready.notify_all()

    def wait_frame(self, after: int, timeout: float) -> tuple[int, bytes | None]:
        with self.frame_ready:
            self.frame_ready.wait_for(lambda: self._frame_id > after, timeout)
            return self._frame_id, self._frame if self._frame_id > after else None

    def _handle_line(self, line: str) -> None:
        with self._lock:
            self._recorder.write_raw(line)
            now = self._clock()
            if line.startswith("GMB,"):
                self._handle_gimbal(line, now)
                return
            if line.startswith("BTN,MARK"):
                self._event("控制板按下標記")
                return
            try:
                t = parse_line(line)
            except ValueError:
                self._bad += 1
                return
            if t is None:
                if line.startswith("#"):
                    self._event(line[1:].strip())
                return
            self._handle_telemetry(t, now)

    def _handle_gimbal(self, line: str, now: float) -> None:
        try:
            _, mode, pan, tilt, stale = line.split(",")
            self._gimbal = {"mode": mode, "pan": float(pan), "tilt": float(tilt), "stale": stale == "1"}
            self._gimbal_at = now
        except ValueError:
            self._bad += 1

    def _handle_telemetry(self, t: Telemetry, now: float) -> None:
        previous = self._latest
        if previous is not None and t.time_ms < previous.time_ms:
            self._event("空中端重新開機，時間歸零")
            self._history.clear()
            self._max_altitude = 0.0
        elif previous is not None:
            self._missed += missed_packets(previous.sequence, t.sequence)
        if previous is None or previous.state != t.state:
            self._event(f"飛行階段：{t.state}")
        self._latest, self._latest_at = t, now
        self._received += 1
        self._recorder.write_telemetry(t)
        if "ALTITUDE_INVALID" not in flag_names(t.flags):
            self._max_altitude = max(self._max_altitude, t.altitude_m)
        self.tracker.update(t, now)
        self._history.append([t.time_ms / 1000, t.altitude_m, t.velocity_mps, t.rssi_dbm])

    def _event(self, text: str) -> None:
        self._event_id += 1
        self._events.append({"id": self._event_id, "time": time.strftime("%H:%M:%S"), "text": text})

    # ---- 追箭 ----
    def aim(self):
        with self._lock:
            s = self.settings
            return self.tracker.aim(self._clock(), s.distance_m, s.bearing_deg, s.height_m)

    def send_aim(self) -> None:
        aim = self.aim()
        if aim is not None:
            s = self.settings
            self.link.send(f"AIM,{aim.pan_deg + s.pan_trim_deg:.1f},{aim.tilt_deg + s.tilt_trim_deg:.1f}")

    # ---- 操作：全部只影響地面設備 ----
    def command(self, name: str, value=None) -> None:
        with self._lock:
            if name == "mode":
                if value not in ("AUTO", "HOLD", "HOME"):
                    raise ValueError("模式只能是 AUTO、HOLD、HOME")
                self.link.send(f"MODE,{value}")
            elif name == "silence":
                self.link.send("ACK")
            elif name == "mark":
                self._event("電腦按下標記")
                self._recorder.write_raw("BTN,MARK,PC")
            elif name == "set_pad":
                if self._latest is None or self._latest.state in ("BOOST", "COAST", "DESCENT"):
                    raise ValueError("火箭在發射架上而且有收到資料時才能記錄位置")
                if not self.tracker.set_pad(self._latest):
                    raise ValueError("GPS 還沒有定位")
                self._event("已記住發射架位置")
            elif name == "settings":
                if not isinstance(value, dict):
                    raise ValueError("設定格式錯誤")
                self.settings.update(value)
                self.settings.save(self._settings_path)
                self._event("設定已更新")
            else:
                raise ValueError("沒有這個操作")

    # ---- 給網頁的狀態 ----
    def alarms(self, now: float) -> list[str]:
        out = []
        if not self.link.connected:
            out.append("控制板沒有連線")
        t = self._latest
        if t is None:
            return out
        if now - self._latest_at > self.settings.link_lost_s:
            out.append(f"已 {now - self._latest_at:.0f} 秒沒有收到火箭資料")
        names = flag_names(t.flags)
        out += [text for name, text in BAD_FLAGS.items() if name in names]
        if "BATTERY_INVALID" not in names and t.battery_mv / 1000 < self.settings.battery_low_v:
            out.append(f"空中端電池偏低：{t.battery_mv / 1000:.2f} V")
        return out

    def snapshot(self) -> dict:
        with self._lock:
            now = self._clock()
            aim = self.aim()
            total = self._received + self._missed
            gimbal_ok = self._gimbal is not None and now - self._gimbal_at < 2
            return {
                "link": {"name": self.link.name, "connected": self.link.connected},
                "telemetry": asdict(self._latest) if self._latest else None,
                "flags": flag_names(self._latest.flags) if self._latest else [],
                "age_s": now - self._latest_at if self._latest else None,
                "max_altitude_m": self._max_altitude,
                "received": self._received,
                "missed": self._missed,
                "loss_percent": 100 * self._missed / total if total else 0.0,
                "bad_lines": self._bad,
                "gimbal": self._gimbal if gimbal_ok else None,
                "aim": asdict(aim) if aim else None,
                "pad_set": self.tracker.pad is not None,
                "video_age_s": now - self._frame_at if self._frame else None,
                "alarms": self.alarms(now),
                "events": list(self._events),
                "settings": asdict(self.settings),
                "files": self._recorder.raw_path.name,
                "history": list(self._history)[-900:],
            }
