import csv
from datetime import datetime
from pathlib import Path

import pytest

from ground_station.__main__ import main, run
from ground_station.protocol import flag_names, missed_packets, parse_line
from ground_station.recorder import Recorder

REPO = Path(__file__).resolve().parents[2]
# 和 firmware/tests/test/test_packet 的 test_text_line 使用同一行，確保兩邊格式一致。
LINE = (
    "TLM,1,4660,12345,COAST,412.3,-8.1,-0.05,3987,9,"
    "22.9967123,-120.2200456,11,-87.5,9.3"
)


def test_parse_line():
    t = parse_line(LINE)
    assert (t.sequence, t.time_ms, t.state) == (4660, 12345, "COAST")
    assert (t.altitude_m, t.velocity_mps, t.accel_g) == (412.3, -8.1, -0.05)
    assert (t.battery_mv, t.rssi_dbm, t.snr_db) == (3987, -87.5, 9.3)
    assert (t.latitude, t.longitude, t.satellites) == (22.9967123, -120.2200456, 11)
    assert flag_names(t.flags) == ["SIMULATED", "BATTERY_INVALID"]


def test_empty_radio_fields_and_comments():
    assert parse_line("TLM,1,1,2,PAD,0.0,0.0,1.00,0,73,,,0,,\r\n").rssi_dbm is None
    assert parse_line("# hello") is None
    assert parse_line("GMB,AUTO,1.0,2.0,0") is None
    assert parse_line(LINE.replace("22.9967123,-120.2200456", ",")).latitude is None
    assert parse_line("\n") is None


@pytest.mark.parametrize(
    "line",
    ["garbage", "TLM,1,1", LINE.replace("TLM,1", "TLM,9"), LINE.replace("COAST", "FLYING"),
     LINE.replace("412.3", "x"), LINE.replace("412.3", "nan")],
)
def test_bad_lines_raise(line):
    with pytest.raises(ValueError):
        parse_line(line)


def test_missed_packets_wraps():
    assert missed_packets(10, 11) == 0
    assert missed_packets(10, 14) == 3
    assert missed_packets(65535, 0) == 0
    assert missed_packets(5, 5) == 0


def test_run_counts_and_saves(tmp_path):
    def line(seq, ms):
        return f"TLM,1,{seq},{ms},PAD,0.0,0.0,1.00,0,73,,,0,,\n"

    # 1 -> 4 掉兩包；中間有一行壞掉；最後時間倒退代表重開機，不算掉包。
    lines = [line(1, 1000), line(4, 4000), "broken\n", line(0, 500)]
    with Recorder(tmp_path) as recorder:
        assert run(lines, recorder) == (3, 2, 1)
    assert recorder.raw_path.read_text(encoding="utf-8") == "".join(lines)
    with recorder.csv_path.open(encoding="utf-8", newline="") as f:
        assert [r["sequence"] for r in csv.DictReader(f)] == ["1", "4", "0"]


def test_recorder_never_overwrites(tmp_path):
    now = datetime(2027, 1, 1)
    with Recorder(tmp_path, now) as a, Recorder(tmp_path, now) as b:
        assert a.raw_path != b.raw_path


def test_replay_simulated_flight(tmp_path, capsys):
    replay = REPO / "simulation" / "data" / "nominal_replay.txt"
    assert main(["--replay", str(replay), "--speed", "0", "--out", str(tmp_path)]) == 0
    output = capsys.readouterr().out
    for state in ("PAD", "BOOST", "COAST", "DESCENT", "LANDED"):
        assert state in output
    assert len(list(tmp_path.glob("*.csv"))) == 1
