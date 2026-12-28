"""產生 P1b 航電架（滑軌與兩片端板），並檢查零件有沒有互相卡到。

執行：python mechanical/p1b-enclosure/enclosure.py
需要：pip install cadquery（Python 3.13 可用，3.15 目前沒有安裝檔）
"""

import math
import sys
from pathlib import Path

import cadquery as cq

import params as p

OUT = Path(__file__).parent / "exports"

LENGTH = p.TAIL_GAP + 2 * p.PCB_L + p.BOARD_GAP + p.NOSE_GAP
MAIN_Z = p.TAIL_GAP
UPPER_Z = MAIN_Z + p.PCB_L + p.BOARD_GAP
PCB_BACK_Y = p.PCB_FRONT_Y - p.PCB_T
PLATE_TOP_Y = PCB_BACK_Y - p.STANDOFF_H
PLATE_BOT_Y = PLATE_TOP_Y - p.PLATE_T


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
# 主板倒過來裝：USB 朝尾端，接頭 J3 才會正對上層板的 J4。


def main_xz(bx, by):
    return -(bx - p.PCB_W / 2), MAIN_Z + by


def upper_xz(bx, by):
    return bx - p.PCB_W / 2, UPPER_Z + p.PCB_L - by


def part(to_xz, bx0, by0, bx1, by1, height, base=0.0):
    (xa, za), (xb, zb) = to_xz(bx0, by0), to_xz(bx1, by1)
    y = p.PCB_FRONT_Y + base
    return box(min(xa, xb), max(xa, xb), y, y + height, min(za, zb), max(za, zb))


def components():
    """電子零件的佔用空間，只用來檢查干涉，不列印。"""
    gps_x, gps_z = upper_xz(21.27, 1.0)
    buz_x, buz_z = upper_xz(7.30, 49.05)
    return {
        "main_pcb": box(-20, 20, PCB_BACK_Y, p.PCB_FRONT_Y, MAIN_Z, MAIN_Z + p.PCB_L),
        "upper_pcb": box(-20, 20, PCB_BACK_Y, p.PCB_FRONT_Y, UPPER_Z, UPPER_Z + p.PCB_L),
        # 高度 = 排針座 2.5 + XIAO 1.2 + 接頭 3.9 + Wio 板與模組約 4.4
        "xiao_wio": part(main_xz, 2.21, 1.6, 20.01, 24.1, 12.0),
        "microsd": part(main_xz, 21.16, 5.0, 39.16, 24.95, 7.0),
        "imu": part(main_xz, 6.03, 26.19, 31.43, 43.97, 6.5),
        "baro": part(main_xz, 17.58, 47.75, 32.58, 59.25, 6.5),
        "gps": part(upper_xz, 8.67, 1.0, 33.87, 39.9, 8.6, base=5.0),
        "gps_sma": cyl(3.2, gps_z, gps_z + 10, gps_x, p.PCB_FRONT_Y + 5 + 4),
        "buzzer": cyl_y(6.0, p.PCB_FRONT_Y, p.PCB_FRONT_Y + 9.5, buz_x, buz_z),
        "battery": box(-p.BAT_W / 2, p.BAT_W / 2, PLATE_BOT_Y - p.BAT_T, PLATE_BOT_Y, p.BAT_Z, p.BAT_Z + p.BAT_L),
    }


# ---- 列印件 ----------------------------------------------------------------


def post_positions():
    dx, dz = p.PCB_W / 2 - p.PCB_HOLE_INSET, p.PCB_HOLE_INSET
    return [(x, z0 + z) for z0 in (MAIN_Z, UPPER_Z) for x in (-dx, dx) for z in (dz, p.PCB_L - dz)]


def sled():
    """滑軌。底面是平的，可以平放列印，不需要支撐。"""
    s = box(-20, 20, PLATE_BOT_Y, PLATE_TOP_Y, p.FIT, LENGTH - p.FIT)
    margin = p.STANDOFF_D / 2 + 1.5
    spans = []
    for z0 in (MAIN_Z, UPPER_Z):
        spans.append((z0 + p.PCB_HOLE_INSET + margin, z0 + p.PCB_L - p.PCB_HOLE_INSET - margin))
    for a, b in spans:  # 板邊沒有銅柱的地方不需要材料
        for x in (-21, p.RAIL_X[1]):
            s = s.cut(box(x, x + 21 - p.RAIL_X[1], PLATE_BOT_Y - 1, PLATE_TOP_Y + 1, a, b))
    # 電池背後保留實心：板子背面的焊點不能有機會刺到電池
    bat0, bat1 = p.BAT_Z - 1, p.BAT_Z + p.BAT_L + 1
    for a, b in spans:
        for w0, w1 in ((a, min(b, bat0)), (max(a, bat1), b)):
            if w1 - w0 < 8:
                continue
            n = max(1, round((w1 - w0) / 24))
            step = (w1 - w0 + 2) / n  # 每 24 mm 左右留一條 2 mm 橫桿
            for k in range(n):
                z = w0 + k * step
                s = s.cut(box(-p.WINDOW_X, p.WINDOW_X, PLATE_BOT_Y - 1, PLATE_TOP_Y + 1, z, z + step - 2))
    for x in (-p.RAIL_X[1], p.RAIL_X[0]):
        s = s.union(box(x, x + p.RAIL_X[1] - p.RAIL_X[0], PLATE_TOP_Y, PLATE_TOP_Y + p.RAIL_H, 8.5, LENGTH - 8.5))
    for x, z in post_positions():
        s = s.union(cyl_y(p.STANDOFF_D / 2, PLATE_TOP_Y - 0.1, PCB_BACK_Y, x, z))
    for x in (-15.2, 12.2):  # 電池束帶槽
        for z in (p.BAT_Z + 4, p.BAT_Z + p.BAT_L - 14):
            s = s.cut(box(x, x + 3, PLATE_BOT_Y - 1, PLATE_TOP_Y + 0.01, z, z + 10))
    for x, z in post_positions():
        s = s.cut(cyl_y(p.PILOT_M2 / 2, PLATE_BOT_Y - 1, PCB_BACK_Y + 1, x, z))
    for x in clamp_screws_x():
        for z in (4.0, LENGTH - 4.0):
            s = s.cut(cyl_y(p.CLEAR_M2 / 2, PLATE_BOT_Y - 1, PLATE_TOP_Y + 1, x, z))
    return s


def clamp_screws_x():
    c = (p.CLAMP_X[0] + p.CLAMP_X[1]) / 2
    return (-c, c)


def end_plate(tail):
    """端板。先以尾端的方向建模，頭端再鏡射到另一頭。"""
    e = cyl(p.END_OD / 2, -p.END_T, 0)
    y0, y1 = PLATE_BOT_Y - p.CLAMP_LIP, PLATE_TOP_Y + p.CLAMP_LIP
    for a, b in ((-p.CLAMP_X[1], -p.CLAMP_X[0]), p.CLAMP_X):
        e = e.union(box(a, b, y0, y1, -0.1, p.CLAMP_LEN))
    for a in p.BODY_SCREW_ANGLES:
        boss = box(p.BOSS_R, 30, -p.BOSS_W / 2, p.BOSS_W / 2, -0.1, p.BOSS_LEN)
        e = e.union(boss.rotate((0, 0, 0), (0, 0, 1), a).intersect(cyl(p.END_OD / 2, -1, 20)))
    e = e.cut(box(-21, 21, PLATE_BOT_Y - p.FIT, PLATE_TOP_Y + p.FIT, 0, 20))
    for x in clamp_screws_x():
        e = e.cut(cyl_y(p.PILOT_M2 / 2, y0 - 1, y1 + 1, x, 4.0))
        e = e.cut(cyl_y(p.CLEAR_M2 / 2, PLATE_TOP_Y, y1 + 1, x, 4.0))
    for a in p.BODY_SCREW_ANGLES:
        e = e.cut(radial(p.BODY_SCREW_PILOT / 2, a, p.BOSS_LEN / 2, 15, 30))
    if not tail:
        return e.mirror("XY").translate((0, 0, LENGTH))
    sd_x = main_xz(30.16, 0)[0]
    e = e.union(box(sd_x - 5, sd_x + 5, p.PCB_FRONT_Y + 2.5, p.PCB_FRONT_Y + 5.0, -0.1, p.SD_STOP_Z))
    (ux, uy), (uw, uh) = p.USB_POS, p.USB_SIZE
    e = e.cut(box(ux - uw / 2, ux + uw / 2, uy - uh / 2, uy + uh / 2, -5, 1))
    for (x, y), d in ((p.ANT_POS, p.ANT_D), (p.SWITCH_POS, p.SWITCH_D)):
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
        "sled": sled(),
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
    print(f"total length {LENGTH + 2 * p.END_T:.1f} mm, printed mass {total:.1f} g (100% infill)")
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
