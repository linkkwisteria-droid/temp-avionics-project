import importlib.util
import re
import sys
from pathlib import Path

import pytest

from flight_analysis.__main__ import main
from flight_analysis.analysis import BODY_AXIS, COLUMNS, analyze, read_log

REPO = Path(__file__).resolve().parents[2]


def _simulation():
    spec = importlib.util.spec_from_file_location("flight_sim", REPO / "simulation" / "flight_sim.py")
    module = importlib.util.module_from_spec(spec)
    sys.modules["flight_sim"] = module  # dataclass 需要能找到自己的模組
    spec.loader.exec_module(module)
    return module


SIM = _simulation()


def write_log(path, samples=None, state=lambda s: s.phase, pressure=None, tail=""):
    """用模擬飛行寫出和 flight_log.cpp 相同格式的檔案。"""
    lines = [",".join(COLUMNS)]
    for s in samples or SIM.simulate():
        pa = 100800.0 * (1 - s.altitude_m / 44330.77) ** (1 / 0.190263) if pressure is None else pressure
        lines.append(
            f"{s.time_ms},{state(s)},0.010,0.020,{s.accel_g:.3f},1.0,2.0,2.0,{pa:.1f},25.0,"
            f"{s.altitude_m:.2f},{s.true_velocity_mps:.2f},230000000,1202000000,10.0,9,3900,0")
    path.write_text("\n".join(lines) + "\n" + tail, encoding="utf-8")
    return path


def test_results_match_the_true_values(tmp_path):
    samples = SIM.simulate()
    r = analyze(read_log(write_log(tmp_path / "FLT0001.CSV", samples)))
    top = max(samples, key=lambda s: s.true_altitude_m)
    launch = next(s.time_ms for s in samples if s.phase == "BOOST")
    burnout = next(s.time_ms for s in samples if s.phase == "COAST")
    landed = next(s.time_ms for s in samples if s.phase == "LANDED")
    assert r.launch_ms == pytest.approx(launch, abs=40)
    assert r.burnout_ms == pytest.approx(burnout, abs=60)
    assert r.apogee_m == pytest.approx(top.true_altitude_m, abs=2)
    assert r.apogee_ms == pytest.approx(top.time_ms, abs=800)
    assert r.max_velocity_mps == pytest.approx(max(s.true_velocity_mps for s in samples), rel=0.05)
    assert r.descent_rate_mps == pytest.approx(11.0, abs=0.7)
    assert r.landing_ms == pytest.approx(landed, abs=1000)
    assert r.landing_position == pytest.approx((23.0, 120.2))
    assert r.min_battery_v == 3.9
    assert r.warnings == []


def test_power_loss_keeps_the_good_part(tmp_path):
    log = read_log(write_log(tmp_path / "a.csv", tail="99999,LAND"))
    assert log.bad_lines == 1
    assert analyze(log).apogee_m > 40


def test_log_ending_before_landing_is_reported(tmp_path):
    samples = [s for s in SIM.simulate() if s.phase != "LANDED"]
    r = analyze(read_log(write_log(tmp_path / "a.csv", samples)))
    assert r.landing_ms is None and any("落地" in w for w in r.warnings)


def test_gap_is_reported(tmp_path):
    samples = [s for s in SIM.simulate() if not 15000 < s.time_ms < 15500]
    r = analyze(read_log(write_log(tmp_path / "a.csv", samples)))
    assert (r.gaps, r.longest_gap_ms) == (1, 500)


def test_onboard_mistake_is_reported(tmp_path):
    late = lambda s: "COAST" if s.phase == "DESCENT" and s.time_ms < 16500 else s.phase
    r = analyze(read_log(write_log(tmp_path / "a.csv", state=late)))
    assert any("最高點" in w for w in r.warnings)


def test_bench_log_without_launch(tmp_path):
    samples = [s for s in SIM.simulate() if s.phase == "PAD"]
    path = write_log(tmp_path / "a.csv", samples)
    r = analyze(read_log(path))
    assert r.launch_ms is None and r.apogee_m is None
    assert main([str(path)]) == 0  # 沒有起飛也要能產生報告


def test_broken_barometer_still_reports_acceleration(tmp_path):
    path = write_log(tmp_path / "a.csv", pressure=0.0)
    r = analyze(read_log(path))
    assert r.apogee_m is None and r.max_accel_g > 4
    assert main([str(path)]) == 0


def test_wrong_file_is_rejected(tmp_path, capsys):
    path = tmp_path / "a.csv"
    path.write_text("a,b\n1,2\n")
    assert main([str(path)]) == 1
    assert "欄位" in capsys.readouterr().err


def test_report_is_labelled_as_simulated(tmp_path):
    path = write_log(tmp_path / "FLT0001.CSV")
    assert main([str(path), "--simulated"]) == 0
    text = path.with_suffix(".html").read_text(encoding="utf-8")
    assert "這是模擬資料" in text and text.count("<svg") == 3


def test_body_axis_matches_the_firmware():
    source = (REPO / "firmware/flight/src/real_sensors.cpp").read_text(encoding="utf-8")
    axis = int(re.search(r"kBodyAxis = (\d)", source)[1])
    assert BODY_AXIS == ("ax_g", "ay_g", "az_g")[axis]


def test_columns_match_the_firmware():
    source = (REPO / "firmware/flight/src/flight_log.cpp").read_text(encoding="utf-8")
    assert ",".join(COLUMNS) in source.replace('"\n           "', "")
