"""和控制板之間的連線。同一條 USB 上有文字行，也有影像。"""

from __future__ import annotations

import struct
import threading
import time
from collections.abc import Callable
from pathlib import Path

from .sources import replay_lines

FRAME_MAGIC = b"\xa5\x5a"
FRAME_HEADER = 8
MAX_FRAME = 120_000
MAX_LINE = 1000


def crc16(data: bytes) -> int:
    """CRC-16/CCITT-FALSE，和 firmware/lib/avionics_core/src/crc16.cpp 相同。"""
    # 用查表：影像很大，逐 bit 計算在 Python 會太慢。
    crc = 0xFFFF
    for byte in data:
        crc = ((crc << 8) & 0xFFFF) ^ _CRC_TABLE[(crc >> 8) ^ byte]
    return crc


def _make_table() -> list[int]:
    table = []
    for value in range(256):
        crc = value << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021 if crc & 0x8000 else crc << 1) & 0xFFFF
        table.append(crc)
    return table


_CRC_TABLE = _make_table()


class Demux:
    """把收到的位元組分成文字行與影像。壞掉的影像丟掉，不影響後面的文字。"""

    def __init__(self) -> None:
        self._buffer = b""

    def feed(self, data: bytes) -> list[str | bytes]:
        self._buffer += data
        out: list[str | bytes] = []
        while self._buffer:
            if self._buffer[:1] == FRAME_MAGIC[:1]:
                if len(self._buffer) < FRAME_HEADER:
                    break
                magic, size, crc = struct.unpack_from("<2sIH", self._buffer)
                if magic != FRAME_MAGIC or not 0 < size <= MAX_FRAME:
                    self._buffer = self._buffer[1:]
                    continue
                end = FRAME_HEADER + size
                if len(self._buffer) < end:
                    break
                frame = self._buffer[FRAME_HEADER:end]
                if crc16(frame) == crc:
                    out.append(frame)
                    self._buffer = self._buffer[end:]
                else:
                    self._buffer = self._buffer[1:]
                continue
            newline = self._buffer.find(b"\n")
            magic_at = self._buffer.find(FRAME_MAGIC[:1])
            if magic_at >= 0 and (newline < 0 or magic_at < newline):
                self._buffer = self._buffer[magic_at:]  # 影像前面不完整的文字
            elif newline >= 0:
                try:
                    out.append(self._buffer[:newline].decode("ascii").rstrip("\r"))
                except UnicodeDecodeError:
                    pass  # 壞掉影像的殘骸，不是文字
                self._buffer = self._buffer[newline + 1 :]
            elif len(self._buffer) > MAX_LINE:
                self._buffer = b""
            else:
                break
        return out


Handler = Callable[[str | bytes], None]


class SerialLink:
    """序列埠。USB 拔掉會一直重試，重新插上就恢復。"""

    def __init__(self, port: str, baud: int) -> None:
        self.name = port
        self.connected = False
        self._baud = baud
        self._connection = None
        self._lock = threading.Lock()

    def send(self, line: str) -> None:
        with self._lock:
            if self._connection is None:
                return
            try:
                self._connection.write(line.encode("ascii") + b"\n")
            except OSError:
                pass  # 讀取端會發現斷線並重連

    def run(self, handler: Handler, stop: threading.Event) -> None:
        import serial

        while not stop.is_set():
            try:
                with serial.Serial(self.name, self._baud, timeout=0.2, write_timeout=0.2) as connection:
                    with self._lock:
                        self._connection = connection
                    self.connected = True
                    demux = Demux()
                    while not stop.is_set():
                        for item in demux.feed(connection.read(max(connection.in_waiting, 1))):
                            handler(item)
            except OSError:
                pass
            finally:
                self.connected = False
                with self._lock:
                    self._connection = None
            stop.wait(1.0)


class ReplayLink:
    """重播檔加上假的雲台，不接硬體也能練習整個操作流程。"""

    def __init__(self, path: Path, speed: float) -> None:
        self.name = f"重播 {path.name}"
        self.connected = False
        self._path = path
        self._speed = speed
        self._mode, self._pan, self._tilt = "HOLD", 0.0, 0.0
        self._handler: Handler | None = None

    def send(self, line: str) -> None:
        kind, _, rest = line.partition(",")
        if kind == "AIM" and self._mode == "AUTO":
            pan, tilt = (float(v) for v in rest.split(","))
            self._pan, self._tilt = min(max(pan, -85.0), 85.0), min(max(tilt, 0.0), 90.0)
        elif kind == "MODE":
            self._mode = "MANUAL" if rest == "HOME" else rest
            if rest == "HOME":
                self._pan = self._tilt = 0.0
        if self._handler is not None:
            self._handler(f"GMB,{self._mode},{self._pan:.1f},{self._tilt:.1f},0")

    def run(self, handler: Handler, stop: threading.Event) -> None:
        self._handler = handler
        self.connected = True
        handler(f"GMB,{self._mode},0.0,0.0,0")
        for line in replay_lines(self._path, self._speed):
            if stop.is_set():
                break
            if not line.startswith("GMB,"):  # 用假的雲台取代錄下來的角度
                handler(line.rstrip("\r\n"))
        self.connected = False
