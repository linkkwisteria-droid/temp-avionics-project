"""產生一段含雜訊的模擬飛行，用來測試狀態機與電腦端程式。

只用 Python 內建套件，不必另外安裝。

推力曲線是 UNO12 靜態測試的處理檔；重量、外形與阻力係數取自 small-rocket-1151
的 OpenRocket 設計檔。這些是「設計值」，不是秤重或飛行實測，見 simulation/README.md。

執行：python simulation/flight_sim.py
"""

from __future__ import annotations

import argparse
import csv
import math
import random
from dataclasses import dataclass
from pathlib import Path

G = 9.80665
# 測試用座標與風速，不是真實發射場。
PAD_LAT, PAD_LON = 23.0, 120.2
WIND_EAST_MPS = 3.0
DATA_DIR = Path(__file__).parent / "data"
MOTOR_FILE = Path(__file__).parent / "motors" / "UNO-12_R_processed.eng"
AIR_DENSITY = 1.21  # kg/m^3，和 OpenRocket 在發射高度算出的值相同


def load_thrust(path: Path = MOTOR_FILE) -> list[tuple[float, float]]:
    """讀 .eng 推力曲線，回傳 (秒, 牛頓)。分號開頭是註解，第一行有效資料是馬達規格。"""
    lines = [x.split() for x in path.read_text(encoding="utf-8").splitlines()
             if x.strip() and not x.startswith(";")]
    return [(0.0, 0.0)] + [(float(t), float(n)) for t, n in lines[1:]]


def thrust_at(curve: list[tuple[float, float]], t: float) -> float:
    for (t0, n0), (t1, n1) in zip(curve, curve[1:]):
        if t0 <= t < t1:
            return n0 + (n1 - n0) * (t - t0) / (t1 - t0)
    return 0.0


@dataclass
class SimConfig:
    pad_s: float = 10.0
    liftoff_mass_kg: float = 0.680  # 含發動機
    motor_mass_kg: float = 0.172  # .eng 把整顆當成會燒完；真正的推進劑重量待確認（Q01）
    diameter_m: float = 0.056
    drag_coefficient: float = 0.512
    descent_speed: float = 11.0  # 開傘後的終端速度，m/s
    landed_s: float = 15.0
    step_s: float = 0.02
    altitude_noise_m: float = 0.6
    accel_noise_g: float = 0.15
    seed: int = 2027  # 固定亂數種子，每次產生的資料才會一樣


@dataclass
class Sample:
    time_ms: int
    phase: str  # 模擬中的真實階段，用來對答案
    altitude_m: float  # 含雜訊
    accel_g: float  # 含雜訊，沿箭身方向
    true_altitude_m: float
    true_velocity_mps: float


def simulate(config: SimConfig | None = None) -> list[Sample]:
    c = config or SimConfig()
    rng = random.Random(c.seed)
    samples: list[Sample] = []
    altitude = velocity = 0.0
    landed_at: float | None = None
    step = 0
    curve = load_thrust()
    peak = max(n for _, n in curve)
    total_impulse = sum((n0 + n1) / 2 * (t1 - t0) for (t0, n0), (t1, n1) in zip(curve, curve[1:]))
    area = math.pi * (c.diameter_m / 2) ** 2
    mass = c.liftoff_mass_kg

    while True:
        t = step * c.step_s
        thrust = thrust_at(curve, t - c.pad_s)
        if landed_at is not None:
            phase = "LANDED"
        elif (not samples or samples[-1].phase == "PAD") and thrust <= mass * G:
            phase = "PAD"  # 推力還沒大過重量，火箭不會離地
        elif thrust > 0.05 * peak:
            phase = "BOOST"  # 尾段推力不到最大值的 5%，當成已經燒完
        elif velocity > 0 and (not samples or samples[-1].phase != "DESCENT"):
            phase = "COAST"
        else:
            phase = "DESCENT"

        # 加速度計量到的是「扣掉重力以外的力」：
        # 靜止時地面撐住它，所以讀到 +1 g；滑行時只剩阻力，接近 0 g。
        if phase in ("PAD", "LANDED"):
            felt = G
            velocity = 0.0
        else:
            drag = 0.5 * AIR_DENSITY * c.drag_coefficient * area * velocity * abs(velocity)
            if phase in ("BOOST", "COAST"):
                felt = (thrust - drag) / mass
            else:
                # 降落傘的阻力把速度拉向終端速度，1 秒左右穩定。
                felt = G + (-c.descent_speed - velocity) / 1.0

        samples.append(
            Sample(
                time_ms=round(t * 1000),
                phase=phase,
                altitude_m=altitude + rng.gauss(0, c.altitude_noise_m),
                accel_g=felt / G + rng.gauss(0, c.accel_noise_g),
                true_altitude_m=altitude,
                true_velocity_mps=velocity,
            )
        )

        # 重量隨已經送出的衝量等比例減少，和 OpenRocket 的算法相同。
        mass -= c.motor_mass_kg * thrust * c.step_s / total_impulse
        if phase not in ("PAD", "LANDED"):
            velocity += (felt - G) * c.step_s
            altitude += velocity * c.step_s
            if phase == "DESCENT" and altitude <= 0:
                altitude = 0.0
                landed_at = t
        if landed_at is not None and t - landed_at >= c.landed_s:
            return samples
        step += 1


def write_csv(samples: list[Sample], path: Path) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", newline="", encoding="utf-8") as f:
        writer = csv.writer(f, lineterminator="\n")
        writer.writerow(
            ["time_ms", "phase", "altitude_m", "accel_g", "true_altitude_m", "true_velocity_mps"]
        )
        for s in samples:
            writer.writerow(
                [
                    s.time_ms,
                    s.phase,
                    f"{s.altitude_m:.2f}",
                    f"{s.accel_g:.3f}",
                    f"{s.true_altitude_m:.2f}",
                    f"{s.true_velocity_mps:.2f}",
                ]
            )


def write_replay(samples: list[Sample], path: Path) -> None:
    """寫成和地面韌體 USB 輸出相同的格式，讓電腦端程式不接硬體也能測試。

    間隔和空中韌體相同：地面每 1 秒、飛行中每 0.2 秒。
    """
    path.parent.mkdir(parents=True, exist_ok=True)
    base_flags = (1 << 0) | (1 << 3)  # 模擬資料、電池電壓無效
    with path.open("w", newline="\n", encoding="utf-8") as f:
        f.write("# simulated flight, not real data\n")
        picked = [
            s for s in samples
            if s.time_ms % (1000 if s.phase in ("PAD", "LANDED") else 200) == 0
        ]
        launch_ms = next(s.time_ms for s in samples if s.phase == "BOOST")
        drift_m = 0.0
        for seq, s in enumerate(picked):
            if s.phase not in ("PAD", "LANDED"):
                drift_m = WIND_EAST_MPS * (s.time_ms - launch_ms) / 1000
            longitude = PAD_LON + drift_m / (111320 * math.cos(math.radians(PAD_LAT)))
            # 推進時加速度大，GPS 很可能失鎖；故意留空，讓追箭程式練習沒有定位的情況。
            gps_lost = s.phase == "BOOST"
            position = "," if gps_lost else f"{PAD_LAT:.7f},{longitude:.7f}"
            flags = base_flags | (1 << 6 if gps_lost else 0)
            f.write(
                f"TLM,1,{seq},{s.time_ms},{s.phase},{s.altitude_m:.1f},"
                f"{s.true_velocity_mps:.1f},{s.accel_g:.2f},0,{flags},{position},10,,\n"
            )


def main() -> None:
    parser = argparse.ArgumentParser(description="產生模擬飛行資料")
    parser.add_argument("--out", type=Path, default=DATA_DIR, help="輸出資料夾")
    parser.add_argument("--seed", type=int, default=SimConfig.seed, help="亂數種子")
    args = parser.parse_args()

    samples = simulate(SimConfig(seed=args.seed))
    write_csv(samples, args.out / "nominal_flight.csv")
    write_replay(samples, args.out / "nominal_replay.txt")
    apogee = max(s.true_altitude_m for s in samples)
    print(f"{len(samples)} samples, apogee {apogee:.0f} m (design values, not a real flight) -> {args.out}")


if __name__ == "__main__":
    main()
