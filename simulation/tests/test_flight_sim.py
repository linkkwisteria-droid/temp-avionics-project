import csv

from flight_sim import DATA_DIR, SimConfig, load_thrust, simulate


def test_phases_happen_once_and_in_order():
    order = []
    for s in simulate():
        if not order or order[-1] != s.phase:
            order.append(s.phase)
    assert order == ["PAD", "BOOST", "COAST", "DESCENT", "LANDED"]


def test_same_seed_gives_same_data():
    assert simulate(SimConfig(seed=1)) == simulate(SimConfig(seed=1))
    assert simulate(SimConfig(seed=1)) != simulate(SimConfig(seed=2))


def test_values_are_physically_sensible():
    samples = simulate(SimConfig(altitude_noise_m=0, accel_noise_g=0))
    assert samples[0].accel_g == 1.0  # 靜止直立時加速度計讀到 +1 g
    assert all(s.true_altitude_m >= 0 for s in samples)
    # 尾段餘燒結束後只剩阻力，方向與運動相反，所以讀數不會是正的。
    burn_end = 10000 + load_thrust()[-1][0] * 1000
    assert all(-0.2 < s.accel_g <= 0 for s in samples if s.phase == "COAST" and s.time_ms > burn_end)
    descent = [s.true_velocity_mps for s in samples if s.phase == "DESCENT"]
    assert abs(descent[-1] - (-11.0)) < 0.1


def test_thrust_curve_is_the_uno12_test_data():
    curve = load_thrust()
    impulse = sum((n0 + n1) / 2 * (t1 - t0) for (t0, n0), (t1, n1) in zip(curve, curve[1:]))
    assert abs(impulse - 20.9) < 0.1  # OpenRocket 讀同一個檔算出 20.86 N·s
    assert max(n for _, n in curve) == 40.6344


def test_matches_openrocket():
    """簡化的一維模擬要和 OpenRocket 的垂直、無風結果接近，才可以拿來測試。"""
    lines = (DATA_DIR.parent / "openrocket/uno12_vertical.csv").read_text().splitlines()
    rows = list(csv.DictReader(x for x in lines if not x.startswith("#")))
    top = max(rows, key=lambda r: float(r["altitude_m"]))
    ours = simulate(SimConfig(altitude_noise_m=0, accel_noise_g=0))
    ours_top = max(ours, key=lambda s: s.true_altitude_m)
    assert abs(ours_top.true_altitude_m / float(top["altitude_m"]) - 1) < 0.03
    assert abs((ours_top.time_ms / 1000 - 10) - float(top["t_s"])) < 0.15
    fastest = max(float(r["velocity_z_ms"]) for r in rows)
    assert abs(max(s.true_velocity_mps for s in ours) / fastest - 1) < 0.03
