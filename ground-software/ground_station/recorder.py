"""把收到的資料存成兩個檔案：原始文字（可重播）與 CSV（可用試算表打開）。"""

from __future__ import annotations

import csv
from datetime import datetime
from pathlib import Path

from .protocol import CSV_FIELDS, Telemetry


class Recorder:
    def __init__(self, folder: Path, now: datetime | None = None) -> None:
        folder.mkdir(parents=True, exist_ok=True)
        base = (now or datetime.now()).strftime("%Y%m%d-%H%M%S")
        name, n = base, 1
        while (folder / f"{name}.txt").exists() or (folder / f"{name}.csv").exists():
            n += 1
            name = f"{base}-{n}"
        self.raw_path = folder / f"{name}.txt"
        self.csv_path = folder / f"{name}.csv"
        # "x" 模式：檔案已存在就報錯，絕不覆蓋以前的飛行資料。
        self.video_path = folder / f"{name}.mjpeg"
        self._video = None  # 真的收到影像才建立檔案
        self._raw = self.raw_path.open("x", encoding="utf-8", newline="\n")
        self._csv = self.csv_path.open("x", encoding="utf-8", newline="")
        self._writer = csv.writer(self._csv)
        self._writer.writerow(["received_at", *CSV_FIELDS])
        self._csv.flush()

    def write_raw(self, line: str) -> None:
        self._raw.write(line.rstrip("\r\n") + "\n")
        self._raw.flush()  # 每行都寫出去，程式突然關閉也只會少最後一行

    def write_telemetry(self, t: Telemetry, received_at: datetime | None = None) -> None:
        stamp = (received_at or datetime.now()).isoformat(timespec="milliseconds")
        values = [getattr(t, name) for name in CSV_FIELDS]
        self._writer.writerow([stamp, *("" if v is None else v for v in values)])
        self._csv.flush()

    def write_frame(self, jpeg: bytes) -> None:
        if self._video is None:
            self._video = self.video_path.open("xb")
        self._video.write(jpeg)

    def close(self) -> None:
        if self._video is not None:
            self._video.close()
        self._raw.close()
        self._csv.close()

    def __enter__(self) -> "Recorder":
        return self

    def __exit__(self, *_: object) -> None:
        self.close()
