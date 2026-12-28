"""執行：python -m ground_station --replay 檔案  或  --port COM5，加上 --web 開啟網頁介面"""

from __future__ import annotations

import argparse
import sys
from collections.abc import Iterable
from pathlib import Path

from .protocol import Telemetry, flag_names, missed_packets, parse_line
from .recorder import Recorder
from .sources import replay_lines, serial_lines


def format_row(t: Telemetry, missed_total: int) -> str:
    signal = "無線電 --" if t.rssi_dbm is None else f"RSSI {t.rssi_dbm:.0f} dBm SNR {t.snr_db:.1f} dB"
    flags = " ".join(flag_names(t.flags))
    return (
        f"#{t.sequence:<5} {t.time_ms / 1000:8.1f}s {t.state:<9} "
        f"高度 {t.altitude_m:7.1f} m  速度 {t.velocity_mps:6.1f} m/s  "
        f"加速度 {t.accel_g:5.2f} g  {signal}  累計掉包 {missed_total}  {flags}"
    )


def run(lines: Iterable[str], recorder: Recorder) -> tuple[int, int, int]:
    """處理所有輸入行，回傳（有效筆數、掉包數、格式錯誤行數）。"""
    received = missed = bad = 0
    previous: Telemetry | None = None
    for line in lines:
        # 先存原始資料再解析：就算解析程式有錯，資料也還在。
        recorder.write_raw(line)
        try:
            telemetry = parse_line(line)
        except ValueError as error:
            bad += 1
            print(f"! 無法解析：{error}", file=sys.stderr)
            continue
        if telemetry is None:
            if line.strip():
                print(line.strip())
            continue
        # 空中端重開機後時間會倒退、序號重來，這不算掉包。
        if previous is not None and telemetry.time_ms >= previous.time_ms:
            missed += missed_packets(previous.sequence, telemetry.sequence)
        previous = telemetry
        received += 1
        recorder.write_telemetry(telemetry)
        print(format_row(telemetry, missed))
    return received, missed, bad


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="ground_station", description="顯示並儲存火箭遙測")
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument("--port", help="序列埠，例如 COM5 或 /dev/ttyACM0")
    source.add_argument("--replay", type=Path, help="重播檔（.txt）")
    parser.add_argument("--baud", type=int, default=115200)
    parser.add_argument("--speed", type=float, default=1.0, help="重播倍速，0 表示不等待")
    parser.add_argument("--out", type=Path, default=Path("logs"), help="存檔資料夾")
    parser.add_argument("--web", action="store_true", help="開啟網頁介面")
    parser.add_argument("--no-browser", action="store_true", help="不自動開啟瀏覽器")
    parser.add_argument("--http-port", type=int, default=8151, help="網頁介面的連接埠")
    parser.add_argument("--settings", type=Path, default=Path("settings.json"), help="設定檔")
    args = parser.parse_args(argv)

    if args.replay and not args.replay.is_file():
        parser.error(f"找不到檔案：{args.replay}")

    # 有些 Windows 終端機的編碼印不出中文；改用替代字元，不要讓程式中斷。
    for stream in (sys.stdout, sys.stderr):
        if hasattr(stream, "reconfigure"):
            stream.reconfigure(errors="replace")

    if args.web:
        from .web import serve

        return serve(args)

    lines = replay_lines(args.replay, args.speed) if args.replay else serial_lines(args.port, args.baud)
    with Recorder(args.out) as recorder:
        try:
            received, missed, bad = run(lines, recorder)
            print(f"結束：收到 {received} 筆，掉包 {missed}，格式錯誤 {bad}")
        except KeyboardInterrupt:
            print("已停止")
        except OSError as error:  # 包含序列埠打不開或 USB 被拔掉
            print(f"連線中斷：{error}", file=sys.stderr)
            return 1
        finally:
            print(f"已存檔：{recorder.raw_path}、{recorder.csv_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
