import http.client
import json
import math
import struct
import threading
from pathlib import Path

import pytest

from ground_station.link import Demux, crc16
from ground_station.protocol import parse_line
from ground_station.recorder import Recorder
from ground_station.station import Settings, Station
from ground_station.tracking import METERS_PER_DEGREE, Tracker
from ground_station.web import make_server

REPO = Path(__file__).resolve().parents[2]
PAD = (23.0, 120.2)


def line(seq=0, ms=0, state="PAD", alt=0.0, vel=0.0, north=0.0, east=0.0, gps=True, flags=0, battery=4000):
    lat = PAD[0] + north / METERS_PER_DEGREE
    lon = PAD[1] + east / (METERS_PER_DEGREE * math.cos(math.radians(PAD[0])))
    position = f"{lat:.7f},{lon:.7f}" if gps else ","
    return f"TLM,1,{seq},{ms},{state},{alt},{vel},1.0,{battery},{flags},{position},10,-80,9"


def frame(jpeg):
    return struct.pack("<2sIH", b"\xa5\x5a", len(jpeg), crc16(jpeg)) + jpeg


class FakeLink:
    name, connected = "fake", True

    def __init__(self):
        self.sent = []

    def send(self, text):
        self.sent.append(text)


@pytest.fixture
def station(tmp_path):
    clock = [0.0]
    with Recorder(tmp_path / "logs") as recorder:
        s = Station(FakeLink(), recorder, tmp_path / "settings.json", clock=lambda: clock[0])
        s.now = clock
        yield s


# ---- USB 分流 ----
def test_crc_matches_firmware():
    assert crc16(b"123456789") == 0x29B1


def test_demux_any_split():
    jpeg = bytes(range(256)) * 4  # 內含換行與 0xA5
    data = b"# hi\r\n" + frame(jpeg) + b"GMB,HOLD,0.0,0.0,0\n"
    for size in (1, 7, 5000):
        demux, out = Demux(), []
        for i in range(0, len(data), size):
            out += demux.feed(data[i : i + size])
        assert out == ["# hi", jpeg, "GMB,HOLD,0.0,0.0,0"]


def test_demux_recovers_after_bad_frame():
    bad = bytearray(frame(b"x" * 100))
    bad[50] ^= 1
    out = Demux().feed(bytes(bad) + b"\nTLM,ok\n" + frame(b"good"))
    assert out[-2:] == ["TLM,ok", b"good"]


# ---- 追箭 ----
def test_aim_geometry():
    t = Tracker()
    assert t.aim(0, 100, 0) is None
    assert t.set_pad(parse_line(line()))
    # 地面站在發射架南方 100 m（發射架在正北）；火箭向東偏 100 m、高 141.4 m。
    t.update(parse_line(line(ms=1000, state="COAST", alt=141.42, east=100)), 0.0)
    aim = t.aim(0.0, 100, 0)
    assert aim.pan_deg == pytest.approx(45, abs=0.1)
    assert aim.tilt_deg == pytest.approx(45, abs=0.1)
    assert aim.source == "gps"


def test_pan_wraps_across_north():
    t = Tracker()
    t.set_pad(parse_line(line()))
    t.update(parse_line(line(ms=1000, east=30)), 0.0)
    assert 0 < t.aim(0.0, 100, 350).pan_deg < 30


def test_without_gps_assumes_above_pad():
    t = Tracker()
    t.update(parse_line(line(ms=1, state="COAST", alt=100, gps=False)), 0.0)
    aim = t.aim(0.0, 100, 123)
    assert (aim.source, round(aim.pan_deg), round(aim.tilt_deg)) == ("altitude", 0, 45)


def test_prediction_stops_after_signal_loss():
    t = Tracker()
    t.update(parse_line(line(ms=1, state="COAST", alt=100, vel=50, gps=False)), 0.0)
    assert t.aim(1.0, 100, 0).tilt_deg > t.aim(0.0, 100, 0).tilt_deg
    assert t.aim(3.0, 100, 0) == t.aim(60.0, 100, 0)


def test_simulated_flight_stays_inside_antenna_beam():
    """整段模擬飛行的指向誤差要小於天線半波束寬（假設 30 度）。"""
    import csv

    truth = {}
    with (REPO / "simulation/data/nominal_flight.csv").open(encoding="utf-8") as f:
        for row in csv.DictReader(f):
            truth[int(row["time_ms"])] = row
    launch = min(ms for ms, r in truth.items() if r["phase"] == "BOOST")
    land = min(ms for ms, r in truth.items() if r["phase"] == "LANDED")
    packets = {}
    for text in (REPO / "simulation/data/nominal_replay.txt").read_text(encoding="utf-8").splitlines():
        t = parse_line(text)
        if t:
            packets[t.time_ms] = t
    tracker = Tracker()
    tracker.set_pad(packets[0])
    distance, delay = 100.0, 200  # 無線電、USB 與舵機反應合計延遲的假設值
    worst = 0.0
    for ms in range(0, land, 100):
        if ms - delay in packets:
            tracker.update(packets[ms - delay], ms / 1000)
        aim = tracker.aim(ms / 1000, distance, 0)
        if aim is None:
            continue
        altitude = float(truth[ms]["true_altitude_m"])
        east = 3.0 * max(ms - launch, 0) / 1000
        pan, tilt = math.atan2(east, distance), math.atan2(altitude, math.hypot(east, distance))
        a, b = math.radians(aim.pan_deg), math.radians(aim.tilt_deg)
        cosine = math.sin(tilt) * math.sin(b) + math.cos(tilt) * math.cos(b) * math.cos(pan - a)
        worst = max(worst, math.degrees(math.acos(min(cosine, 1.0))))
    print(f"worst pointing error {worst:.1f} deg")
    assert worst < 30


# ---- 地面站 ----
def test_state_alarms_and_loss(station):
    station.handle(line(seq=1, ms=1000, battery=3300))
    station.handle(line(seq=3, ms=3000, battery=3300, flags=1 << 7))
    s = station.snapshot()
    assert (s["received"], s["missed"]) == (2, 1)
    assert any("3.30 V" in a for a in s["alarms"]) and any("microSD" in a for a in s["alarms"])
    station.now[0] = 6.0
    assert any("沒有收到" in a for a in station.snapshot()["alarms"])


def test_bad_input_does_not_stop_station(station):
    for text in ("TLM,1", "GMB,x", "", "GMB,AUTO,a,b,c", "???"):
        station.handle(text)
    station.handle(line())
    assert station.snapshot()["received"] == 1


def test_commands_only_reach_ground_equipment(station):
    station.handle(line())
    station.command("mode", "AUTO")
    station.command("silence")
    station.command("set_pad")
    station.command("mark")
    station.send_aim()
    assert [s.split(",")[0] for s in station.link.sent] == ["MODE", "ACK", "AIM"]
    for name, value in (("fire", None), ("PAD", None), ("mode", "ARM"), (None, None)):
        with pytest.raises(ValueError):
            station.command(name, value)


def test_pad_cannot_change_in_flight(station):
    station.handle(line(state="COAST"))
    with pytest.raises(ValueError):
        station.command("set_pad")


def test_settings_are_checked_and_saved(station, tmp_path):
    station.command("settings", {"distance_m": 150, "bearing_deg": 90})
    assert Settings.load(tmp_path / "settings.json").distance_m == 150
    for bad in ({"distance_m": 0}, {"distance_m": "5"}, {"x": 1}, {"height_m": float("nan")}):
        with pytest.raises(ValueError):
            station.command("settings", {"bearing_deg": 10, **bad})
    assert station.settings.bearing_deg == 90  # 有一項錯就全部不套用


# ---- 網頁 ----
def test_http(station):
    server = make_server(station, 0)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    try:
        def request(method, path, body=None, **headers):
            c = http.client.HTTPConnection("127.0.0.1", server.server_port, timeout=5)
            c.request(method, path, body, headers)
            r = c.getresponse()
            return r.status, r.read()

        station.handle(line())
        station.handle(b"\xff\xd8jpeg")
        assert request("GET", "/")[0] == 200
        state = json.loads(request("GET", "/api/state")[1])
        assert state["telemetry"]["state"] == "PAD" and state["video_age_s"] == 0
        assert request("GET", "/../protocol.py")[0] == 404
        body = json.dumps({"name": "mode", "value": "HOLD"})
        assert request("POST", "/api/command", body)[0] == 200
        assert request("POST", "/api/command", "[1]")[0] == 400
        # 別的網站或別的網域名稱不可以操作地面站。
        assert request("POST", "/api/command", body, Origin="http://evil.example")[0] == 403
        assert request("GET", "/api/state", Host="evil.example")[0] == 403
        assert station.link.sent == ["MODE,HOLD"]
    finally:
        server.shutdown()
        server.server_close()
