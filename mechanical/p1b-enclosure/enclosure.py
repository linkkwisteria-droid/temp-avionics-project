"""產生 P1b 航電架（側軌、電池托盤與兩片端板），並檢查零件有沒有互相卡到。

執行：python mechanical/p1b-enclosure/enclosure.py
需要：pip install cadquery（Python 3.13 可用，3.15 目前沒有安裝檔）
"""

import math
import sys
from pathlib import Path

import cadquery as cq

import params as p

OUT = Path(__file__).parent / "exports"

LENGTH = p.TAIL_GAP + p.PCB_L + p.NOSE_GAP  # 兩片端板內側的距離
BOARD_Z = p.TAIL_GAP
IN_Y = p.STACK_GAP / 2  # 兩板內側面
OUT_Y = IN_Y + p.PCB_T  # 兩板外側面
SENSOR_Z = LENGTH + p.END_T + p.SENSOR_STANDOFF
GPS_Z = SENSOR_Z + p.DISC_T + p.GPS_STANDOFF


def box(x0, x1, y0, y1, z0, z1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0, centered=False).translate((x0, y0, z0))


def cyl(r, z0, z1, x=0.0, y=0.0):
    return cq.Workplane("XY").circle(r).extrude(z1 - z0).translate((x, y, z0))


def cyl_y(r, y0, y1, x, z):
    """沿 Y 方向的圓柱，用來做銅柱與螺絲孔。"""
    return cq.Workplane("XZ").circle(r).extrude(-(y1 - y0)).translate((x, y0, z))


def radial(r, angle, z, r0, r1):
    """從中心往外的圓柱，用來做側面的孔。"""
    s = cq.Workplane("YZ").circle(r).extrude(r1 - r0).translate((r0, 0, z))
    return s.rotate((0, 0, 0), (0, 0, 1), angle)


# ---- 電路板座標轉成箭身座標 -------------------------------------------------
# 主板與任務板方向相同：USB 端朝箭尾，正面都朝 +Y。主板正面對著任務板背面。


def hole(col, row):
    """洞洞板的欄（A = 0）與列（1 = 0）轉成箭身的 x、z。"""
    return 3.49 + 2.54 * col - p.PCB_W / 2, BOARD_Z + 5.87 + 2.54 * row


def main_front(x0, x1, z0, z1, h):
    return box(x0, x1, -IN_Y, -IN_Y + h, z0, z1)


def main_back(x0, x1, z0, z1, h):
    return box(x0, x1, -OUT_Y - h, -OUT_Y, z0, z1)


def rec_front(x0, x1, z0, z1, h):
    return box(x0, x1, OUT_Y, OUT_Y + h, z0, z1)


def disc(z):
    a = p.DISC_FLAT / 2
    c = a * math.tan(math.pi / 8)
    pts = [(a, -c), (a, c), (c, a), (-c, a), (-a, c), (-a, -c), (-c, -a), (c, -a)]
    d = cq.Workplane("XY").polyline(pts).close().extrude(p.DISC_T).translate((0, 0, z))
    for sx, sy in disc_holes():
        d = d.cut(cyl(p.CLEAR_M2 / 2, z - 1, z + 3, sx, sy))
    return d


def disc_holes():
    return [(x, y) for x in (-p.DISC_HOLE, p.DISC_HOLE) for y in (-p.DISC_HOLE, p.DISC_HOLE)]


def components():
    """電子零件的佔用空間，只用來檢查干涉，不列印。"""
    z0, z1 = BOARD_Z, BOARD_Z + p.PCB_L
    bx, bz = hole(1, 3.5)
    mw, ml, mt = p.MAIN_BAT
    rw, rl, rt = p.REC_BAT
    ry = OUT_Y + p.REC_TRAY_H + p.TRAY_T
    top = SENSOR_Z + p.DISC_T
    out = {
        "main_pcb": box(-20, 20, -OUT_Y, -IN_Y, z0, z1),
        "mission_pcb": box(-20, 20, IN_Y, OUT_Y, z0, z1),
        # Heltec：墊高 5 mm（底面有 3.6 mm 高的電池座），螢幕朝外
        "heltec": main_back(-10.2, 15.3, z0 + 3.1, z0 + 53.4, 6.6),
        "heltec_oled": main_back(-6.8, 11.9, z0 + 17.7, z0 + 51.0, 11.6).cut(main_back(-20, 20, z0, z0 + 60, 6.6)),
        "heltec_usb": main_back(-2.0, 7.1, z0 + 2.4, z0 + 10.0, 9.8).cut(main_back(-20, 20, z0, z0 + 60, 6.6)),
        # LoRa 的 IPEX 座在靠 USB 的那一端，同軸線直接往尾端走
        "lora_coax": main_back(-6.9, -3.1, z0 - 2, z0 + 15.0, 9.4).cut(main_back(-7.5, -2.5, z0 - 3, z0 + 16, 6.6)),
        "main_resistors": main_back(-17.8, -12.7, z0 + 4.6, z0 + 48.0, 3.0),
        "microsd": main_front(-4.0, 14.1, z0 + 5.0, z0 + 24.9, 7.0),
        "sd_card": main_front(-0.5, 10.5, z0 + 4.1, z0 + 5.0, 6.0),
        "buzzer": cyl_y(6.0, -IN_Y, -IN_Y + 9.5, bx, bz),
        "charger": main_front(-18.9, -1.5, z0 + 25.0, z0 + 53.0, 7.8),
        "signal_socket": box(15.2, 17.8, -IN_Y, IN_Y, z0 + 35.1, z0 + 55.4),
        "power_socket": box(15.2, 17.8, -IN_Y, IN_Y, z0 + 24.9, z0 + 35.1),
        "payload_socket": box(15.2, 17.8, -IN_Y, IN_Y, z0 + 4.6, z0 + 24.9),
        "boost": rec_front(-12.9, -4.8, z0 + 27.4, z0 + 40.5, 4.1),
        "servo_cap": cyl_y(3.15, OUT_Y, OUT_Y + 11, hole(6.5, 13)[0], hole(0, 13)[1]),
        "mosfet": rec_front(5.0, 12.7, z0 + 37.5, z0 + 42.8, 5.2),
        "output_jst": rec_front(3.9, 13.9, z0 + 48.2, z0 + 54.0, 7.0),
        "servo_pins": rec_front(-15.3, -7.6, z0 + 50.3, z0 + 52.9, 8.5),
        "payload_jst": rec_front(-16.4, -3.9, z0 + 43.1, z0 + 48.9, 7.0),
        # TO-92 與自復保險絲要折平，才放得進電池托盤底下
        "payload_switch": rec_front(-17.7, 10.2, z0 + 8.4, z0 + 25.0, 5.5),
        "main_battery": box(-mw / 2, mw / 2, -ml / 2, ml / 2, LENGTH - p.BAT_PAD - mt, LENGTH - p.BAT_PAD),
        "recovery_battery": box(-rw / 2, rw / 2, ry, ry + rt, z0 + p.REC_BAT_Z, z0 + p.REC_BAT_Z + rl),
        "sensor_pcb": disc(SENSOR_Z),
        "gps_pcb": disc(GPS_Z),
        # IMU 晶片在模組正中間，所以模組置中 = 晶片在箭身中心線上
        "imu": box(-12.7, 12.7, -8.89, 8.89, top, top + 6.5),
        "gps": box(-10, 10, -3, 19, GPS_Z + p.DISC_T + 0.5, GPS_Z + p.DISC_T + 7.5),
        "magnetometer": box(-6.8, 6.8, -21.3, -10.3, GPS_Z + p.DISC_T + 0.5, GPS_Z + p.DISC_T + 5.5),
        "baro": box(-6.3, 8.8, -21.7, -10.1, top, top + 6.5),
        # 尾端板內側的零件
        "antenna_jack": cyl(4.0, 0, 10, *p.ANT_POS),
        "main_switch": box(p.MAIN_SWITCH_POS[0] - 4, p.MAIN_SWITCH_POS[0] + 4, p.MAIN_SWITCH_POS[1] - 3, p.MAIN_SWITCH_POS[1] + 3, 0, 12),
        "arm_switch": box(p.ARM_SWITCH_POS[0] - 4, p.ARM_SWITCH_POS[0] + 4, p.ARM_SWITCH_POS[1] - 3, p.ARM_SWITCH_POS[1] + 3, 0, 12),
    }
    for i, (x, y) in enumerate(disc_holes()):
        out[f"standoff_a{i}"] = cyl(1.9, LENGTH + p.END_T, SENSOR_Z, x, y)
        out[f"standoff_b{i}"] = cyl(1.9, SENSOR_Z + p.DISC_T, GPS_Z, x, y)
    return out


# ---- 列印件 ----------------------------------------------------------------


def corner_z():
    return BOARD_Z + p.PCB_HOLE_INSET, BOARD_Z + p.PCB_L - p.PCB_HOLE_INSET


def rail(side):
    """側軌。夾在兩塊板之間，同時決定兩板的距離。可以平放列印，不需要支撐。"""
    x0 = p.PCB_W / 2 + p.FIT
    r = box(x0, p.RAIL_X, -IN_Y, IN_Y, p.FIT, LENGTH - p.FIT)
    for a, b in ((p.FIT, BOARD_Z + p.BOSS_L), (BOARD_Z + p.PCB_L - p.BOSS_L + 0.8, LENGTH - p.FIT)):
        r = r.union(box(p.BOSS_X, p.RAIL_X, -IN_Y, IN_Y, a, b))
    # 端部不需要整塊實心，挖掉裡面減重
    for a, b in ((-1, BOARD_Z - 1.5), (BOARD_Z + p.PCB_L + 1.5, LENGTH + 1)):
        r = r.cut(box(p.BOSS_X - 1, 18.6, -IN_Y - 1, IN_Y + 1, a, b))
    for z in corner_z():
        r = r.cut(cyl_y(p.PILOT_M2 / 2, -IN_Y - 1, IN_Y + 1, p.PCB_W / 2 - p.PCB_HOLE_INSET, z))
    for z0, z1 in ((-1, 9), (LENGTH - 9, LENGTH + 1)):
        r = r.cut(cyl(p.PILOT_M2 / 2, z0, z1, p.AXIAL_X, 0))
    return r if side > 0 else r.mirror("YZ")


def tray(battery, height, z_off, zs):
    """回收電池托盤，和任務板的角落螺絲一起鎖。"""
    w, length, _ = battery
    y0, y1 = OUT_Y + height, OUT_Y + height + p.TRAY_T
    z0 = BOARD_Z + z_off
    t = box(-w / 2, w / 2, y0, y1, z0, z0 + length)
    ends = [z - 2.4 for z in zs] + [z + 2.4 for z in zs]
    for side in (-1, 1):
        a, b = sorted((side * min(w / 2 - 1, 15.6), side * 19.6))
        t = t.union(box(a, b, y0, y1, min(ends), max(ends + [min(ends) + 12])))
        for z in zs:
            t = t.union(cyl_y(2.0, OUT_Y, y1, side * 18, z))
    for side in (-1, 1):
        for z in zs:
            t = t.cut(cyl_y(p.CLEAR_M2 / 2, OUT_Y - 1, y1 + 1, side * 18, z))
        x = side * (w / 2 - 3)  # 束帶槽
        t = t.cut(box(x - 1.2, x + 1.2, y0 - 1, y1 + 1, z0 + length / 2 - 5, z0 + length / 2 + 5))
    return t


def end_plate(tail):
    """端板。先以尾端的方向建模，頭端再鏡射到另一頭。"""
    e = cyl(p.END_OD / 2, -p.END_T, 0)
    for a in p.BODY_SCREW_ANGLES:
        boss = box(p.BOSS_R, 30, -p.BOSS_W / 2, p.BOSS_W / 2, -0.1, p.BOSS_LEN)
        e = e.union(boss.rotate((0, 0, 0), (0, 0, 1), a).intersect(cyl(p.END_OD / 2, -1, 20)))
        e = e.cut(radial(p.BODY_SCREW_PILOT / 2, a, p.BOSS_LEN / 2, 15, 30))
    for x in (-p.AXIAL_X, p.AXIAL_X):
        e = e.cut(cyl(p.CLEAR_M2 / 2, -5, 1, x, 0))
    if not tail:
        # 主電池平貼在這片板子內側，用束帶穿過兩側的長孔綁住
        for side in (-1, 1):
            a, b = sorted((side * 15.6, side * 17.6))
            e = e.cut(box(a, b, 7, 13, -5, 1))
            a, b = sorted((side * 4.8, side * 9))
            e = e.cut(box(a, b, 18.8, 22, -5, 1))  # 任務板的線
        e = e.cut(box(-7, 7, -22, -18.8, -5, 1))  # 到感測板的焊線
        for x, y in disc_holes():
            e = e.cut(cyl(p.CLEAR_M2 / 2, -5, 1, x, y))
        return e.mirror("XY").translate((0, 0, LENGTH))
    (sx, sy), (sw, sh) = p.SD_POS, p.SD_SIZE
    e = e.union(box(sx - sw / 2, sx + sw / 2, sy - sh / 2, sy + sh / 2, -0.1, p.SD_STOP_Z))
    (ux, uy), (uw, uh) = p.USB_POS, p.USB_SIZE
    e = e.cut(box(ux - uw / 2, ux + uw / 2, uy - uh / 2, uy + uh / 2, -5, 1))
    for (x, y), d in ((p.ANT_POS, p.ANT_D), (p.MAIN_SWITCH_POS, p.SWITCH_D), (p.ARM_SWITCH_POS, p.SWITCH_D)):
        e = e.cut(cyl(d / 2, -5, 1, x, y))
    return e


def usb_plug():
    """TPU 塞子，飛行時塞住 USB 開口。"""
    (x, y), (w, h) = p.USB_POS, p.USB_SIZE
    z = -p.END_T
    s = box(x - w / 2 + 0.1, x + w / 2 - 0.1, y - h / 2 + 0.1, y + h / 2 - 0.1, z, z + 4)
    s = s.cut(box(x - w / 2 + 1.3, x + w / 2 - 1.3, y - h / 2 + 1.3, y + h / 2 - 1.3, z + 1, z + 5))
    return s.union(box(x - w / 2 - 1.5, x + w / 2 + 1.5, y - h / 2 - 1.5, y + h / 2 + 1.5, z - 0.8, z))


def build():
    return {
        "rail_left": rail(-1),
        "rail_right": rail(1),
        "recovery_tray": tray(p.REC_BAT, p.REC_TRAY_H, p.REC_BAT_Z, corner_z()[:1]),
        "tail_plate": end_plate(tail=True),
        "nose_plate": end_plate(tail=False),
        "usb_plug": usb_plug(),
    }


def overlap(a, b):
    return a.intersect(b).val().Volume() if a.intersect(b).solids().size() else 0.0


def check(parts, comps):
    """回傳所有重疊的組合。小於 0.5 mm3 視為剛好碰到。"""
    bad = []
    names = list(parts) + list(comps)
    solids = {**parts, **comps}
    for i, a in enumerate(names):
        for b in names[i + 1 :]:
            v = overlap(solids[a], solids[b])
            if v > 0.5:
                bad.append((a, b, round(v, 1)))
    for n, s in solids.items():
        bb = s.val().BoundingBox()
        r = max(math.hypot(v.X, v.Y) for v in s.vertices().vals()) if s.vertices().size() else 0
        if max(r, bb.xmax, -bb.xmin, bb.ymax, -bb.ymin) > p.BODY_BORE / 2:
            bad.append((n, "body_bore", round(r, 2)))
    return bad


def main():
    OUT.mkdir(exist_ok=True)
    parts, comps = build(), components()
    total = 0.0
    for name, s in parts.items():
        n = s.solids().size()
        g = sum(x.Volume() for x in s.solids().vals()) * p.DENSITY
        total += g
        print(f"{name:10s} solids={n} mass={g:5.1f} g valid={s.val().isValid()}")
        if n != 1:
            print("  錯誤：零件斷成好幾塊")
            return 1
        cq.exporters.export(s, str(OUT / f"{name}.step"))
        cq.exporters.export(s, str(OUT / f"{name}.stl"), tolerance=0.05, angularTolerance=0.2)
    asm = cq.Assembly(name="p1b_enclosure")
    for name, s in {**parts, **comps}.items():
        asm.add(s, name=name)
    asm.export(str(OUT / "assembly.step"))
    print(f"total length {GPS_Z + p.DISC_T + 8.5 + p.END_T:.1f} mm, printed mass {total:.1f} g (100% infill)")
    if total > p.MASS_BUDGET:
        print(f"  錯誤：超過重量預算 {p.MASS_BUDGET} g")
        return 1
    bad = check(parts, comps)
    for b in bad:
        print("  重疊：", *b)
    print("干涉檢查：", "有問題" if bad else "通過")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
