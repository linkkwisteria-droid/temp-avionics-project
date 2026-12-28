"""解析地面韌體從 USB 送來的文字行。格式定義在 docs/interfaces.md。"""

from __future__ import annotations

from dataclasses import dataclass, fields

SUPPORTED_VERSION = 0
STATES = ("BOOT", "SELF_TEST", "CONFIG", "PAD", "BOOST", "COAST", "DESCENT", "LANDED")
FLAG_NAMES = {
    1 << 0: "SIMULATED",
    1 << 1: "ALTITUDE_INVALID",
    1 << 2: "ACCEL_INVALID",
    1 << 3: "BATTERY_INVALID",
    1 << 4: "SELF_TEST_FAILED",
    1 << 5: "STATE_TIMEOUT",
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
    rssi_dbm: float | None
    snr_db: float | None


CSV_FIELDS = [f.name for f in fields(Telemetry)]


def parse_line(line: str) -> Telemetry | None:
    """回傳一筆遙測；空行與 # 開頭的訊息回傳 None；格式錯誤丟出 ValueError。"""
    line = line.strip()
    if not line or line.startswith("#"):
        return None
    parts = line.split(",")
    if parts[0] != "TLM":
        raise ValueError("not a TLM line")
    if len(parts) != 12:
        raise ValueError(f"expected 12 fields, got {len(parts)}")
    if int(parts[1]) != SUPPORTED_VERSION:
        raise ValueError(f"unsupported packet version {parts[1]}")
    if parts[4] not in STATES:
        raise ValueError(f"unknown state {parts[4]}")
    return Telemetry(
        sequence=int(parts[2]),
        time_ms=int(parts[3]),
        state=parts[4],
        altitude_m=float(parts[5]),
        velocity_mps=float(parts[6]),
        accel_g=float(parts[7]),
        battery_mv=int(parts[8]),
        flags=int(parts[9]),
        rssi_dbm=float(parts[10]) if parts[10] else None,
        snr_db=float(parts[11]) if parts[11] else None,
    )


def flag_names(flags: int) -> list[str]:
    return [name for bit, name in FLAG_NAMES.items() if flags & bit]


def missed_packets(previous: int, current: int) -> int:
    """序號只有 16 bit，65535 之後回到 0，所以要取餘數。"""
    step = (current - previous) % 65536
    return max(step - 1, 0)
