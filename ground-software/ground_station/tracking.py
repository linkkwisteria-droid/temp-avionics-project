"""追箭：由火箭的 GPS 與氣壓高度算出雲台要轉到的角度。

不需要在地面站另外裝 GPS：只要量「地面站到發射架的距離」和「方位角」，
再記住火箭在發射架上時的 GPS 位置，就能反推地面站的位置。
雲台的 0 度定義為正對發射架，所以開始前要先把雲台對準發射架。
"""

from __future__ import annotations

import math
from dataclasses import dataclass

from .protocol import Telemetry

METERS_PER_DEGREE = 111_320.0  # 每一度緯度約 111 公里；幾公里內這樣算就夠準
MAX_PREDICT_S = 3.0  # 斷訊超過這個時間就停在最後預測的位置，不再往外猜


@dataclass(frozen=True)
class Aim:
    pan_deg: float
    tilt_deg: float
    range_m: float
    source: str  # "gps" 或 "altitude"（沒有定位，假設火箭在發射架正上方）
    predicted_s: float


def offset_m(lat: float, lon: float, origin: tuple[float, float]) -> tuple[float, float]:
    """回傳相對原點的（向東、向北）公尺數。"""
    north = (lat - origin[0]) * METERS_PER_DEGREE
    # 經線越靠近兩極越擠，所以東西向要乘上 cos(緯度)。
    east = (lon - origin[1]) * METERS_PER_DEGREE * math.cos(math.radians(origin[0]))
    return east, north


def wrap_180(deg: float) -> float:
    return (deg + 180.0) % 360.0 - 180.0


class Tracker:
    def __init__(self) -> None:
        self.pad: tuple[float, float] | None = None
        self.reset()

    def reset(self) -> None:
        """清掉飛行中的估計，保留發射架位置。"""
        self._last: Telemetry | None = None
        self._received_at = 0.0
        self._position = (0.0, 0.0)
        self._velocity = (0.0, 0.0)
        self._fix_ms: int | None = None

    def set_pad(self, telemetry: Telemetry) -> bool:
        if telemetry.latitude is None or telemetry.longitude is None:
            return False
        self.pad = (telemetry.latitude, telemetry.longitude)
        # 保留最新一包：否則按下按鈕後，要等下一包才會再有目標角度。
        self._position = self._velocity = (0.0, 0.0)
        self._fix_ms = telemetry.time_ms
        return True

    def update(self, t: Telemetry, now: float) -> None:
        if self._last is not None and t.time_ms < self._last.time_ms:
            self.reset()  # 空中端重開機
        self._last = t
        self._received_at = now
        if self.pad is None or t.latitude is None or t.longitude is None:
            return
        position = offset_m(t.latitude, t.longitude, self.pad)
        if self._fix_ms is not None and t.time_ms > self._fix_ms:
            dt = (t.time_ms - self._fix_ms) / 1000
            self._velocity = tuple((a - b) / dt for a, b in zip(position, self._position))
        self._position = position
        self._fix_ms = t.time_ms

    def aim(self, now: float, distance_m: float, bearing_deg: float, height_m: float = 0.0) -> Aim | None:
        """height_m：地面站比發射架高多少。還沒收過資料時回傳 None。"""
        t = self._last
        if t is None or distance_m <= 0:
            return None
        ahead = min(max(now - self._received_at, 0.0), MAX_PREDICT_S)
        altitude = t.altitude_m
        east, north = self._position
        if t.state in ("BOOST", "COAST", "DESCENT"):
            altitude += t.velocity_mps * ahead
            # 位置可能比這一包舊（GPS 失鎖），要從最後一次定位的時間開始推算。
            stale = (t.time_ms - self._fix_ms) / 1000 if self._fix_ms is not None else 0.0
            travel = min(stale, MAX_PREDICT_S) + ahead
            east += self._velocity[0] * travel
            north += self._velocity[1] * travel
        altitude = max(altitude, 0.0)
        bearing = math.radians(bearing_deg)
        east += distance_m * math.sin(bearing)
        north += distance_m * math.cos(bearing)
        ground = math.hypot(east, north)
        up = altitude - height_m
        azimuth = math.degrees(math.atan2(east, north))
        return Aim(
            pan_deg=wrap_180(azimuth - bearing_deg),
            tilt_deg=math.degrees(math.atan2(up, ground)),
            range_m=math.hypot(ground, up),
            source="gps" if self._fix_ms is not None else "altitude",
            predicted_s=ahead,
        )
