"""解析地面韌體從 USB 送來的文字行。格式定義在 docs/interfaces.md。"""

from __future__ import annotations

import math
from dataclasses import dataclass, fields

SUPPORTED_VERSION = 1
STATES = ("BOOT", "SELF_TEST", "CONFIG", "PAD", "BOOST", "COAST", "DESCENT", "LANDED")
FLAG_NAMES = {
    1 << 0: "SIMULATED",
    1 << 1: "ALTITUDE_INVALID",
    1 << 2: "ACCEL_INVALID",
    1 << 3: "BATTERY_INVALID",
    1 << 4: "SELF_TEST_FAILED",
    1 << 5: "STATE_TIMEOUT",
    1 << 6: "GPS_INVALID",
    1 << 7: "LOG_FAILED",
}


@dataclass(frozen=True)
class Telemetry:
    sequence: int
    time_ms: int
    state: str
    altitude_m: float
    velocity_mps: float
    accel_g: float
    battery_mv: int
    flags: int
    latitude: float | None  # 沒有定位時是 None，不可當成 0
    longitude: float | None
    satellites: int
    rssi_dbm: float | None
    snr_db: float | None


CSV_FIELDS = [f.name for f in fields(Telemetry)]


# 控制板與相機的狀態行，由 link.py 與 station.py 處理，不是遙測也不是錯誤。
OTHER_PREFIXES = ("GMB,", "BTN,", "CAM,")


def parse_line(line: str) -> Telemetry | None:
    """回傳一筆遙測；空行與 # 開頭的訊息回傳 None；格式錯誤丟出 ValueError。"""
    line = line.strip()
    if not line or line.startswith(("#", *OTHER_PREFIXES)):
        return None
    parts = line.split(",")
    if parts[0] != "TLM":
        raise ValueError("not a TLM line")
    if len(parts) != 15:
        raise ValueError(f"expected 15 fields, got {len(parts)}")
    if int(parts[1]) != SUPPORTED_VERSION:
        raise ValueError(f"unsupported packet version {parts[1]}")
    if parts[4] not in STATES:
        raise ValueError(f"unknown state {parts[4]}")
    # float("nan") 不會出錯，但會讓後面的角度計算變成亂數，所以在這裡擋掉。
    if not all(math.isfinite(float(v)) for v in parts[5:] if v):
        raise ValueError("number is not finite")
    return Telemetry(
        sequence=int(parts[2]),
        time_ms=int(parts[3]),
        state=parts[4],
        altitude_m=float(parts[5]),
        velocity_mps=float(parts[6]),
        accel_g=float(parts[7]),
        battery_mv=int(parts[8]),
        flags=int(parts[9]),
        latitude=float(parts[10]) if parts[10] else None,
        longitude=float(parts[11]) if parts[11] else None,
        satellites=int(parts[12]),
        rssi_dbm=float(parts[13]) if parts[13] else None,
        snr_db=float(parts[14]) if parts[14] else None,
    )


def flag_names(flags: int) -> list[str]:
    return [name for bit, name in FLAG_NAMES.items() if flags & bit]


def missed_packets(previous: int, current: int) -> int:
    """序號只有 16 bit，65535 之後回到 0，所以要取餘數。"""
    step = (current - previous) % 65536
    return max(step - 1, 0)
