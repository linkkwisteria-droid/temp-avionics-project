"""讀取飛行紀錄並計算結果。這裡只做計算，畫圖在 report.py。

分析時不相信機上的判斷，直接從感測資料重新找出起飛、最高點與落地，
再和機上狀態機比較。兩邊差太多，就代表門檻值或濾波要調整。
"""

from __future__ import annotations

import csv
import math
from dataclasses import dataclass, field
from pathlib import Path
from statistics import median

G = 9.80665
BODY_AXIS = "az_g"  # 沿箭身的軸，和 firmware/flight/src/real_sensors.cpp 的 kBodyAxis 相同
STATES = ("BOOT", "SELF_TEST", "CONFIG", "PAD", "BOOST", "COAST", "DESCENT", "LANDED")
COLUMNS = (
    "time_ms", "state", "ax_g", "ay_g", "az_g", "gx_dps", "gy_dps", "gz_dps", "pressure_pa",
    "temp_c", "altitude_m", "velocity_mps", "lat_e7", "lon_e7", "gps_alt_m", "sats", "battery_mv",
    "detect",
)
GAP_MS = 100  # 正常每 20 ms 一筆，超過這個間隔就算有缺漏
ACCEL_LIMIT_G = 31.5  # 量程是 ±32 g，接近上限代表可能已經截掉


@dataclass(frozen=True)
class Row:
    time_ms: int
    state: str
    accel_g: float  # 沿箭身
    gyro_dps: float  # 三軸合成
    pressure_pa: float
    altitude_m: float  # 機上濾波後
    latitude: float | None
    longitude: float | None
    battery_mv: int


@dataclass
class Log:
    rows: list[Row]
    bad_lines: int


@dataclass
class Result:
    samples: int
    duration_s: float
    bad_lines: int
    gaps: int
    longest_gap_ms: int
    launch_ms: int | None = None
    burnout_ms: int | None = None
    apogee_ms: int | None = None
    landing_ms: int | None = None
    apogee_m: float | None = None
    max_accel_g: float | None = None
    max_velocity_mps: float | None = None
    descent_rate_mps: float | None = None
    landing_position: tuple[float, float] | None = None
    min_battery_v: float | None = None
    onboard: dict[str, int] = field(default_factory=dict)  # 機上狀態第一次出現的時間
    warnings: list[str] = field(default_factory=list)
    altitude: list[float] = field(default_factory=list)  # 重新計算的高度，和 rows 一一對應
    velocity: list[float] = field(default_factory=list)


def read_log(path: Path) -> Log:
    """讀檔。壞掉的行跳過並計數：突然斷電時，最後一行常常只寫到一半。"""
    rows: list[Row] = []
    bad = 0
    with path.open(encoding="utf-8", errors="replace", newline="") as f:
        reader = csv.reader(f)
        header = next(reader, None)
        if header is None or tuple(header) != COLUMNS:
            raise ValueError("欄位和 FLTnnnn.CSV 不同，請確認檔案來源與韌體版本")
        while True:
            try:
                values = next(reader)
            except StopIteration:
                break
            except csv.Error:
                bad += 1
                continue
            row = _parse(values)
            # 時間倒退代表檔案損壞；同一個檔案不會跨越兩次開機。
            if row is None or (rows and row.time_ms <= rows[-1].time_ms):
                bad += 1
                continue
            rows.append(row)
    return Log(rows, bad)


def _parse(values: list[str]) -> Row | None:
    if len(values) != len(COLUMNS):
        return None
    v = dict(zip(COLUMNS, values))
    try:
        if v["state"] not in STATES:
            return None
        numbers = {k: float(v[k]) for k in COLUMNS if k != "state"}
    except ValueError:
        return None
    if not all(math.isfinite(n) for n in numbers.values()):
        return None
    fixed = numbers["lat_e7"] != 0 or numbers["lon_e7"] != 0  # 韌體沒有定位時寫 0
    return Row(
        time_ms=int(numbers["time_ms"]),
        state=v["state"],
        accel_g=numbers[BODY_AXIS],
        gyro_dps=math.sqrt(sum(numbers[k] ** 2 for k in ("gx_dps", "gy_dps", "gz_dps"))),
        pressure_pa=numbers["pressure_pa"],
        altitude_m=numbers["altitude_m"],
        latitude=numbers["lat_e7"] / 1e7 if fixed else None,
        longitude=numbers["lon_e7"] / 1e7 if fixed else None,
        battery_mv=int(numbers["battery_mv"]),
    )


def pressure_to_altitude(pressure_pa: float, reference_pa: float) -> float:
    """和韌體 units.cpp 相同的標準大氣公式。"""
    return 44330.77 * (1.0 - (pressure_pa / reference_pa) ** 0.190263)


def _smooth(times: list[int], values: list[float], half_ms: int) -> list[float]:
    """前後各取 half_ms 的平均。事後分析看得到未來的資料，所以不會像機上濾波那樣延遲。"""
    out = []
    lo = hi = 0
    total = 0.0
    for t in times:
        while hi < len(times) and times[hi] <= t + half_ms:
            total += values[hi]
            hi += 1
        while times[lo] < t - half_ms:
            total -= values[lo]
            lo += 1
        out.append(total / (hi - lo))
    return out


def _slope(times: list[int], values: list[float], half: int) -> list[float]:
    out = []
    last = len(times) - 1
    for i in range(len(times)):
        a, b = max(i - half, 0), min(i + half, last)
        out.append((values[b] - values[a]) / ((times[b] - times[a]) / 1000) if b > a else 0.0)
    return out


def _find_launch(rows: list[Row]) -> int | None:
    """加速度連續 100 ms 都大於 3 g 的起點。只看一筆的話，敲一下就會誤判。"""
    start = None
    for i, row in enumerate(rows):
        if row.accel_g <= 3.0:
            start = None
        elif start is None:
            start = i
        elif row.time_ms - rows[start].time_ms >= 100:
            return start
    return None


def analyze(log: Log) -> Result:
    rows = log.rows
    if len(rows) < 2:
        raise ValueError("有效資料少於 2 筆，無法分析")
    times = [r.time_ms for r in rows]
    steps = [b - a for a, b in zip(times, times[1:])]
    result = Result(
        samples=len(rows),
        duration_s=(times[-1] - times[0]) / 1000,
        bad_lines=log.bad_lines,
        gaps=sum(s > GAP_MS for s in steps),
        longest_gap_ms=max(steps),
    )
    for row in rows:
        result.onboard.setdefault(row.state, row.time_ms)
    batteries = [r.battery_mv for r in rows if r.battery_mv >= 2500]  # 更低代表沒有接電池量測
    if batteries:
        result.min_battery_v = min(batteries) / 1000

    launch = _find_launch(rows)
    # 有些取樣會讀不到氣壓（寫成 0），用前一筆有效值補上，圖才不會掉到幾萬公尺。
    ground = [r.pressure_pa for r in (rows[:launch] if launch else rows[:50]) if r.pressure_pa > 30000]
    if ground:
        reference, height, raw = median(ground), 0.0, []
        for r in rows:
            if r.pressure_pa > 30000:
                height = pressure_to_altitude(r.pressure_pa, reference)
            raw.append(height)
        result.altitude = _smooth(times, raw, 200)
        result.velocity = _slope(times, result.altitude, 10)
    else:
        result.warnings.append("沒有有效的氣壓資料，無法計算高度")

    if launch is None:
        result.warnings.append("沒有找到起飛（加速度連續 0.1 秒大於 3 g）")
        _add_warnings(result, rows)
        return result

    result.launch_ms = times[launch]
    result.max_accel_g = max(r.accel_g for r in rows[launch:])
    # 推力結束後只剩阻力，沿箭身的加速度會降到 0.5 g 以下。
    burnout = next((i for i in range(launch, len(rows)) if rows[i].accel_g < 0.5), None)
    if burnout is not None:
        result.burnout_ms = times[burnout]
    if result.altitude:
        apogee = max(range(launch, len(rows)), key=result.altitude.__getitem__)
        result.apogee_ms = times[apogee]
        result.apogee_m = result.altitude[apogee]
        result.max_velocity_mps = max(result.velocity[launch : apogee + 1])
        _find_landing(result, rows, times, apogee)
    _add_warnings(result, rows)
    return result


def _find_landing(result: Result, rows: list[Row], times: list[int], apogee: int) -> None:
    """最後高度的 ± 3 m 內，從那之後不再離開，就算落地。"""
    final = median(result.altitude[-50:])
    landing = len(rows) - 1
    while landing > apogee and abs(result.altitude[landing] - final) <= 3.0:
        landing -= 1
    # 落地後至少要有 3 秒資料，否則可能只是紀錄中斷。
    if landing == apogee or times[-1] - times[landing] < 3000:
        result.warnings.append("紀錄在落地前就結束，或找不到落地")
        return
    result.landing_ms = times[landing]
    # 開傘後要一兩秒速度才會穩定，所以略過下降的前 40%。
    begin = apogee + (landing - apogee) * 2 // 5
    if times[landing] > times[begin]:
        drop = result.altitude[begin] - result.altitude[landing]
        result.descent_rate_mps = drop / ((times[landing] - times[begin]) / 1000)
    fixes = [(r.latitude, r.longitude) for r in rows[landing:] if r.latitude is not None]
    if fixes:
        result.landing_position = (median(f[0] for f in fixes), median(f[1] for f in fixes))


def _add_warnings(result: Result, rows: list[Row]) -> None:
    if result.bad_lines:
        result.warnings.append(f"有 {result.bad_lines} 行無法解析，已略過")
    if result.gaps:
        result.warnings.append(f"資料中斷 {result.gaps} 次，最長 {result.longest_gap_ms} ms")
    if any(abs(r.accel_g) >= ACCEL_LIMIT_G for r in rows):
        result.warnings.append("加速度接近 ±32 g 上限，真實值可能更大")
    if result.launch_ms is not None:
        for state, own, name in (
            ("BOOST", result.launch_ms, "起飛"),
            ("DESCENT", result.apogee_ms, "最高點"),
        ):
            if own is None:
                continue
            if state not in result.onboard:
                result.warnings.append(f"機上沒有判斷出{name}")
            elif abs(result.onboard[state] - own) > 2000:
                diff = (result.onboard[state] - own) / 1000
                result.warnings.append(f"機上判斷的{name}和分析結果差 {diff:+.1f} 秒")
