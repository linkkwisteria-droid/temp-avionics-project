"""產生 P1b 航電外殼，並檢查零件有沒有互相卡到。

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
R_IN = p.TUBE_OD / 2 - p.TUBE_WALL
R_SPIGOT = R_IN - p.FIT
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


def tube():
    t = cyl(p.TUBE_OD / 2, 0, LENGTH)
    for z in (0, LENGTH - p.BAND_LEN):
        t = t.union(cyl(p.BAND_OD / 2, z, z + p.BAND_LEN))
    t = t.cut(cyl(R_IN, -1, LENGTH + 1))
    for z in (p.SPIGOT_LEN / 2, LENGTH - p.SPIGOT_LEN / 2):
        for a in p.SCREW_ANGLES:
            t = t.cut(radial(p.SCREW_CLEAR / 2, a, z, 15, 30))
            # 沉頭：螺絲頭不能凸出，否則塞不進箭身
            r = p.BAND_OD / 2
            cone = cq.Solid.makeCone(
                p.SCREW_CLEAR / 2, p.SCREW_HEAD / 2, 1.2, pnt=cq.Vector(r - 1.2, 0, z), dir=cq.Vector(1, 0, 0)
            )
            t = t.cut(cq.Workplane(obj=cone).rotate((0, 0, 0), (0, 0, 1), a))
    baro_z = main_xz(25, 53.5)[1]
    for a in (80, 90, 100):  # 三個小孔，避免單孔堵住或受側風影響
        t = t.cut(radial(p.VENT_D / 2, a, baro_z, 15, 30))
    led_x, led_z = upper_xz(35.24, 43.97)
    t = t.cut(radial(p.LED_D / 2, math.degrees(math.atan2(p.PCB_FRONT_Y + 4, led_x)), led_z, 15, 30))
    return t


def spigot(z0, z1):
    return cyl(R_SPIGOT, z0, z1).cut(cyl(R_SPIGOT - p.SPIGOT_WALL, z0 - 1, z1 + 1))


def tail_sled():
    """尾蓋與滑軌做成一件，拆三顆螺絲就能整組抽出。"""
    g = p.GASKET_T
    s = cyl(p.BAND_OD / 2, -g - p.FLANGE_T, -g).union(spigot(-g, p.SPIGOT_LEN))
    s = s.union(box(-20, 20, PLATE_BOT_Y, PLATE_TOP_Y, -g, LENGTH - 0.5))
    for sign in (-1, 1):
        a, b = sorted((sign * p.RAIL_X[0], sign * p.RAIL_X[1]))
        s = s.union(box(a, b, PLATE_BOT_Y - p.RAIL_H, PLATE_BOT_Y, -g, LENGTH - p.SPIGOT_LEN - 2))
    posts = []
    for z0 in (MAIN_Z, UPPER_Z):
        for x in (-1, 1):
            for z in (p.PCB_HOLE_INSET, p.PCB_L - p.PCB_HOLE_INSET):
                posts.append((x * (p.PCB_W / 2 - p.PCB_HOLE_INSET), z0 + z))
    for x, z in posts:
        s = s.union(cyl_y(p.STANDOFF_D / 2, PLATE_TOP_Y - 0.1, PCB_BACK_Y, x, z))
    # 減重孔，避開電池與銅柱
    for z0 in (MAIN_Z, UPPER_Z):
        for z in (z0 + 8, z0 + 34):
            if z + 18 < p.BAT_Z or z > p.BAT_Z + p.BAT_L:
                s = s.cut(box(-11, 11, PLATE_BOT_Y - 1, PLATE_TOP_Y + 1, z, z + 18))
    # 電池束帶槽
    for x in (-15.2, 12.2):
        for z in (p.BAT_Z + 4, p.BAT_Z + p.BAT_L - 14):
            s = s.cut(box(x, x + 3, PLATE_BOT_Y - 1, PLATE_TOP_Y + 1, z, z + 10))
    for x, z in posts:
        s = s.cut(cyl_y(p.SCREW_PILOT / 2, PLATE_BOT_Y - 1, PCB_BACK_Y + 1, x, z))
    # 擋住記憶卡，震動時才不會退出來
    sd_x = main_xz(30.16, 0)[0]
    s = s.union(box(sd_x - 5, sd_x + 5, p.PCB_FRONT_Y + 2.5, p.PCB_FRONT_Y + 6.5, -g - 0.1, p.SD_STOP_Z))
    lo, hi = -g - p.FLANGE_T - 1, p.SPIGOT_LEN + 1
    (ux, uy), (uw, uh) = p.USB_POS, p.USB_SIZE
    s = s.cut(box(ux - uw / 2, ux + uw / 2, uy - uh / 2, uy + uh / 2, lo, hi))
    for (x, y), d in ((p.ANT_POS, p.ANT_D), (p.SWITCH_POS, p.SWITCH_D)):
        s = s.cut(cyl(d / 2, lo, hi, x, y)).cut(cyl(5.0, -g, hi, x, y))
    for a in p.SCREW_ANGLES:
        s = s.cut(radial(p.SCREW_PILOT / 2, a, p.SPIGOT_LEN / 2, 15, 30))
    return s


def nose_cap():
    g = p.GASKET_T
    c = cyl(p.BAND_OD / 2, LENGTH + g, LENGTH + g + p.FLANGE_T).union(spigot(LENGTH - p.SPIGOT_LEN, LENGTH + g))
    # 溝槽卡住滑軌前端，減少晃動
    c = c.cut(box(-20.3, 20.3, PLATE_BOT_Y - 0.25, PLATE_TOP_Y + 0.25, LENGTH - p.SPIGOT_LEN - 1, LENGTH))
    for a in p.SCREW_ANGLES:
        c = c.cut(radial(p.SCREW_PILOT / 2, a, LENGTH - p.SPIGOT_LEN / 2, 15, 30))
    return c


def gasket(z0):
    return cyl(p.BAND_OD / 2, z0, z0 + p.GASKET_T).cut(cyl(R_IN, z0 - 1, z0 + p.GASKET_T + 1))


def usb_plug():
    """TPU 塞子，飛行時塞住 USB 開口。"""
    (x, y), (w, h) = p.USB_POS, p.USB_SIZE
    z = -p.GASKET_T - p.FLANGE_T
    s = box(x - w / 2 + 0.1, x + w / 2 - 0.1, y - h / 2 + 0.1, y + h / 2 - 0.1, z, z + 5)
    return s.union(box(x - w / 2 - 1.5, x + w / 2 + 1.5, y - h / 2 - 1.5, y + h / 2 + 1.5, z - 1, z))


def build():
    return {
        "tube": tube(),
        "tail_sled": tail_sled(),
        "nose_cap": nose_cap(),
        "gasket": gasket(LENGTH),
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
        total += g * (2 if name == "gasket" else 1)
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
    print(f"total length {LENGTH + 2 * (p.GASKET_T + p.FLANGE_T):.1f} mm, printed mass {total:.1f} g (100% infill)")
    bad = check(parts, comps)
    for b in bad:
        print("  重疊：", *b)
    print("干涉檢查：", "有問題" if bad else "通過")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
