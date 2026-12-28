"""產生一段含雜訊的模擬飛行，用來測試狀態機與電腦端程式。

只用 Python 內建套件，不必另外安裝。

!!! 所有火箭參數都是假設值，不代表 UNO12 或任何真實火箭 !!!
推力曲線（Q01）與火箭重量（Q02）還沒有資料，見 docs/design-decisions.md。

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


@dataclass
class SimConfig:
    pad_s: float = 10.0
    burn_s: float = 1.5
    thrust_accel: float = 70.0  # 推力除以質量，m/s^2
    drag_per_m: float = 0.0015  # 阻力加速度 = 係數 * 速度平方
    descent_speed: float = 8.0  # 開傘後的終端速度，m/s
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

    while True:
        t = step * c.step_s
        if landed_at is not None:
            phase = "LANDED"
        elif t < c.pad_s:
            phase = "PAD"
        elif t < c.pad_s + c.burn_s:
            phase = "BOOST"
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
            drag = c.drag_per_m * velocity * abs(velocity)
            if phase == "BOOST":
                felt = c.thrust_accel - drag
            elif phase == "COAST":
                felt = -drag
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


def write_replay(samples: list[Sample], path: Path, period_ms: int = 1000) -> None:
    """寫成和地面韌體 USB 輸出相同的格式，讓電腦端程式不接硬體也能測試。"""
    path.parent.mkdir(parents=True, exist_ok=True)
    base_flags = (1 << 0) | (1 << 3)  # 模擬資料、電池電壓無效
    with path.open("w", newline="\n", encoding="utf-8") as f:
        f.write("# simulated flight, not real data\n")
        picked = [s for s in samples if s.time_ms % period_ms == 0]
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
    print(f"{len(samples)} samples, apogee {apogee:.0f} m (assumed rocket) -> {args.out}")


if __name__ == "__main__":
    main()
