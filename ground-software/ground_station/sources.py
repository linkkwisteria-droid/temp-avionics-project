"""資料來源：序列埠或重播檔。兩者都是一次給一行文字，後面的程式不必分辨。"""

from __future__ import annotations

import time
from collections.abc import Iterator
from pathlib import Path

from .protocol import parse_line


def replay_lines(path: Path, speed: float) -> Iterator[str]:
    """依照封包裡的時間間隔重播。speed=1 是原速，0 是不等待。"""
    previous_ms: int | None = None
    with path.open(encoding="utf-8", errors="replace") as f:
        for line in f:
            try:
                telemetry = parse_line(line)
            except ValueError:
                telemetry = None
            if telemetry is not None:
                if speed > 0 and previous_ms is not None:
                    # 重開機會讓時間倒退，這時不等待。
                    time.sleep(max(telemetry.time_ms - previous_ms, 0) / 1000 / speed)
                previous_ms = telemetry.time_ms
            yield line


def serial_lines(port: str, baud: int) -> Iterator[str]:
    # 放在函式裡 import，只用重播功能的人就不必安裝 pyserial。
    import serial

    with serial.Serial(port, baud, timeout=1) as connection:
        buffer = b""
        while True:
            # 逾時會先拿到半行，所以自己累積到換行才交出去。
            buffer += connection.read(max(connection.in_waiting, 1))
            *complete, buffer = buffer.split(b"\n")
            for raw in complete:
                yield raw.decode("utf-8", errors="replace")
