from flight_sim import SimConfig, simulate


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
    # 滑行時只剩阻力，方向與運動相反，所以讀數不會是正的。
    assert all(-2.0 < s.accel_g <= 0 for s in samples if s.phase == "COAST")
    descent = [s.true_velocity_mps for s in samples if s.phase == "DESCENT"]
    assert abs(descent[-1] - (-8.0)) < 0.1
