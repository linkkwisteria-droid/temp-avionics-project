"""產生密封航電艙、內部骨架與可更換的介面件，並檢查放不放得下。

執行：python mechanical/avionics-capsule/capsule.py
需要：pip install cadquery（Python 3.13）
"""

import math
import sys
from pathlib import Path

import cadquery as cq

import params as p

OUT = Path(__file__).parent / "exports"

# ---- 各段的位置 -------------------------------------------------------------
RAIL_Z0 = p.CAP_L + p.PAD
BOARD_Z0 = RAIL_Z0 + 2.6
BOARD_Z1 = BOARD_Z0 + p.PCB_L
MID_Z = BOARD_Z1 + 2.0
BAT_Z0 = MID_Z + p.BULKHEAD_T
TOP_Z = BAT_Z0 + p.BAT_L
TOP_Z1 = TOP_Z + p.BULKHEAD_T
SENSOR_Z = TOP_Z1 + p.SENSOR_STANDOFF
GPS_Z = SENSOR_Z + p.PCB_T + p.GPS_STANDOFF
GPS_TOP = GPS_Z + p.PCB_T + p.GPS_H
BOSS_H = p.INSERT_L + 0.3
END_Z = GPS_TOP + 0.8 + BOSS_H + p.END_WALL  # 箭頭端外側
BORE_R = p.TUBE_ID / 2


def box(x0, x1, y0, y1, z0, z1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0, centered=False).translate((x0, y0, z0))


def cyl(r, z0, z1, x=0.0, y=0.0):
    return cq.Workplane("XY").circle(r).extrude(z1 - z0).translate((x, y, z0))


def cone(r0, r1, z0, z1, x=0.0, y=0.0):
    return cq.Workplane("XY").circle(r0).workplane(offset=z1 - z0).circle(r1).loft().translate((x, y, z0))


def radial(r, angle, z, r0, r1):
    s = cq.Workplane("YZ").circle(r).extrude(r1 - r0).translate((r0, 0, z))
    return s.rotate((0, 0, 0), (0, 0, 1), angle)


def polar(r, angle):
    a = math.radians(angle)
    return r * math.cos(a), r * math.sin(a)


def octagon(z):
    d = p.DISC_FLAT / math.cos(math.pi / 8)
    s = cq.Workplane("XY").polygon(8, d).extrude(p.PCB_T).rotate((0, 0, 0), (0, 0, 1), 22.5).translate((0, 0, z))
    return s


# ---- 艙體與蓋子 -------------------------------------------------------------


def shell():
    """箭頭端封死的圓筒。列印時箭頭端朝下，不需要支撐。"""
    c, od = p.COLLAR_L, p.TUBE_OD / 2
    s = cyl(od, 0, END_Z).union(cyl(p.COLLAR_OD / 2, 0, c)).union(cone(p.COLLAR_OD / 2, od, c, c + 1.5))
    s = s.cut(cyl(BORE_R, -1, END_Z - p.END_WALL))
    s = s.cut(cyl(p.MOUTH_ID / 2, -1, 9.0)).cut(cone(p.MOUTH_ID / 2, BORE_R, 9.0, 10.5))
    for a in p.IF_ANGLES:
        x, y = polar(p.IF_R, a)
        s = s.union(cyl(4.0, END_Z - p.END_WALL - BOSS_H, END_Z - 1, x, y))
        s = s.cut(cyl(p.INSERT_D / 2, END_Z - BOSS_H, END_Z + 1, x, y))
    # 四條肋頂住骨架，艙蓋鎖上後骨架前後都不會動。+X 那條較長，用來固定方向
    for a in (0, 90, 180, 270):
        z0 = TOP_Z1 - (1.6 if a == 0 else 0)
        rib = box(p.DISC_FLAT / 2 + 0.4, BORE_R + 0.3, -3, 3, z0, END_Z - 1).rotate((0, 0, 0), (0, 0, 1), a)
        s = s.union(rib)
    for a in p.SCREW_ANGLES:
        s = s.cut(radial(1.7, a, p.SCREW_Z, 18, 25))
        head = cq.Workplane("YZ").circle(1.7).workplane(offset=1.6).circle(3.2).loft()
        r = p.COLLAR_OD / 2
        s = s.cut(head.translate((r - 1.6 + 0.05, 0, p.SCREW_Z)).rotate((0, 0, 0), (0, 0, 1), a))
    return s


def seal_test():
    """密封試片：只有開口那一段的短艙，配上真的艙蓋，用來先測會不會漏水。"""
    h = 50.0
    s = shell().intersect(cyl(40, -1, h)).union(cyl(p.TUBE_OD / 2, h - p.END_WALL, h))
    return s


def cap():
    """有兩條 O 形環的艙蓋，所有線都從這裡出去。外側面朝下列印。"""
    rp, rg = p.PLUG_D / 2, p.GROOVE_D / 2
    s = cyl(p.COLLAR_OD / 2, -p.SHOULDER_T, 0).union(cyl(rp, 0, p.CAP_L))
    for z in p.GROOVE_Z:
        # 上側做成 45 度斜面，列印時才不會下垂。海水的壓力也會把環往斜面推緊
        g = cyl(30, z, z + p.GROOVE_W).cut(cyl(rg, z, z + p.GROOVE_W))
        z1 = z + p.GROOVE_W
        t = rp - rg
        g = g.union(cyl(rp, z1, z1 + t).cut(cone(rg, rp, z1, z1 + t)))
        s = s.cut(g)
    floor = 8.5
    s = s.cut(cyl(15.2, floor, p.CAP_L + 1))
    o = -p.SHOULDER_T
    for a in p.SCREW_ANGLES:
        s = s.cut(radial(p.INSERT_D / 2, a, p.SCREW_Z, rp - p.INSERT_L, 25))
    for a in p.IF_ANGLES:
        s = s.cut(cyl(p.INSERT_D / 2, o - 1, o + BOSS_H, *polar(p.IF_R, a)))
    for a in p.CABLE_ANGLES:
        x, y = polar(p.CABLE_R, a)
        s = s.cut(cyl(p.CABLE_D / 2, o - 1, floor + 1, x, y)).cut(cyl(p.POT_D / 2, p.POT_Z, floor + 1, x, y))
    rt, rc = p.VENT_TAP_D / 2, p.VENT_CHAMFER_D / 2
    depth = (rc - rt) / math.tan(math.radians(30))  # 規格書要求 60 度倒角
    return s.cut(cyl(rt, o - 1, floor + 1)).cut(cone(rc, rt, o, o + depth))


# ---- 內部骨架 ---------------------------------------------------------------


def rail(side):
    """左右側軌。主板邊緣插進溝裡，內側面朝下平放列印。"""
    y0, y1 = p.RAIL_Y
    s = box(p.RAIL_X, 25, y0, y1, RAIL_Z0, TOP_Z).intersect(cyl(p.SLED_R, RAIL_Z0, TOP_Z))
    s = s.cut(box(0, p.MAIN_W / 2 + 0.2, p.MAIN_Y - 0.2, p.MAIN_Y + p.PCB_T + 0.2, RAIL_Z0 - 1, BOARD_Z1 + 0.3))
    # 主板插到底後，在這裡鎖一顆 M2 擋住它
    pin = cq.Workplane("XZ").circle(0.8).extrude(-12).translate((p.RAIL_X + 1.2, -5, RAIL_Z0 + 1.5))
    s = s.cut(pin)
    s = s.cut(box(0, p.RAIL_X + 1.3, -1, 20, MID_Z - 0.1, MID_Z + p.BULKHEAD_T + 0.1))
    for z in (BAT_Z0 + 8, TOP_Z - 12):  # 電池束帶
        s = s.cut(box(0, 25, 3.2, 5.4, z, z + 5))
    for y in (1.9, 6.9):
        s = s.cut(cyl(0.8, TOP_Z - 9, TOP_Z + 1, 17.2, y))
    return s if side > 0 else s.mirror("YZ")


def mid_bulkhead():
    z = MID_Z
    s = cyl(p.SLED_R, z, z + p.BULKHEAD_T)
    y0, y1 = p.RAIL_Y
    for sx in (-1, 1):
        a, b = sorted((sx * (p.RAIL_X + 1.1), sx * 30))
        s = s.cut(box(a, b, y0 - 0.2, y1 + 0.2, z - 1, z + 5))
    s = s.cut(box(-9, 9, 11, 16, z - 1, z + 5))  # 線從上下兩個開口通過
    return s.cut(box(-9, 9, -16, -11, z - 1, z + 5))


def top_bulkhead():
    z = TOP_Z
    s = cyl(p.SLED_R, z, z + p.BULKHEAD_T)
    for sx in (-1, 1):
        for y in (1.9, 6.9):
            s = s.cut(cyl(1.1, z - 1, z + 5, sx * 17.2, y))
            s = s.cut(cone(1.1, 2.1, z + p.BULKHEAD_T - 1.1, z + p.BULKHEAD_T + 0.01, sx * 17.2, y))
        for sy in (-1, 1):
            s = s.cut(cyl(1.1, z - 1, z + 5, sx * p.DISC_HOLES[0], sy * p.DISC_HOLES[1]))
    s = s.cut(box(-7, 7, -17, -11, z - 1, z + 5)).cut(box(-7, 7, 11, 17, z - 1, z + 5))
    return s.cut(box(p.DISC_FLAT / 2 - 0.2, 25, -3.4, 3.4, z + p.BULKHEAD_T - 1.9, z + 5))


# ---- 介面件：不同安裝方式只換這些 -------------------------------------------
# 自己的座標：Z = 0 貼著艙的端面，往外是 +Z


def plate():
    r, t = p.COLLAR_OD / 2, p.IF_PLATE
    s = cyl(r, 0, t)
    for a in p.IF_ANGLES:
        x, y = polar(p.IF_R, a)
        s = s.cut(cyl(1.7, -1, t + 1, x, y)).cut(cone(1.7, 3.3, t - 1.7, t + 0.01, x, y))
    # 中間避開透氣閥，十字開口讓線與空氣通過；邊緣的缺口讓線轉到艙的外側
    s = s.cut(cyl(p.VENT_HEAD_D / 2 + 1, -1, t + 1))
    s = s.cut(box(-14.5, 14.5, -5, 5, -1, t + 1)).cut(box(-6, 6, -14.5, 14.5, -1, t + 1))
    for sy in (-1, 1):
        y0, y1 = sorted((sy * 19.5, sy * 30))
        s = s.cut(box(-4, 4, y0, y1, -1, t + 1))
    return s


def chopstick_adapter():
    """竹筷座。竹筷卡進 V 形口，艙不會轉動，也不會只壓在一個點。"""
    t, h = p.IF_PLATE, 12.0
    s = plate()
    w = p.CHOP_D / 2 + p.FIT
    yz = [(-7.5, t - 0.5), (7.5, t - 0.5), (7.5, t + h), (w + 2.5, t + h), (w, t + h - 4), (w, t + 2), (-w, t + 2), (-w, t + h - 4), (-w - 2.5, t + h), (-7.5, t + h)]
    for x0 in (15.0, -24.0):
        b = cq.Workplane("YZ").polyline(yz).close().extrude(9.0).translate((x0, 0, 0))
        s = s.union(b.intersect(cyl(p.COLLAR_OD / 2, 0, t + h)))
    return s


LUG_R, LUG_ANGLES, LUG_SPAN = 21.4, (0, 120, 240), 34


def sector(r0, r1, z0, z1, angle, span):
    n = 12
    pts = [polar(r1, angle - span / 2 + span * i / n) for i in range(n + 1)]
    pts += [polar(r0, angle + span / 2 - span * i / n) for i in range(n + 1)]
    return cq.Workplane("XY").polyline(pts).close().extrude(z1 - z0).translate((0, 0, z0))


def stack_male():
    """串接卡榫的公座：插進母座後轉 60 度，再用 M3 止付螺絲鎖住。"""
    t = p.IF_PLATE
    s = plate().union(cyl(20.0, t - 0.5, t + 5.1).cut(cyl(17.8, t - 1, t + 6)))
    for a in LUG_ANGLES:
        s = s.union(sector(19.0, LUG_R, t + 2.3, t + 5.1, a, LUG_SPAN))
    return s.cut(radial(1.3, 0, t + 3.7, 17, 23))


def stack_female():
    t = p.IF_PLATE
    top = t + 5.4
    s = plate().union(cyl(p.COLLAR_OD / 2, t, top).cut(cyl(20.0 + p.FIT, t - 1, top + 1)))
    s = s.cut(cyl(LUG_R + p.FIT, t, t + 3.4))
    for a in LUG_ANGLES:
        s = s.cut(sector(19.0, LUG_R + p.FIT, t, top + 1, a, LUG_SPAN + 6))
    return s.cut(radial(1.7, 60, t + 1.7, 21, 25))


def build():
    return {
        "shell": shell(),
        "cap": cap(),
        "rail_left": rail(-1),
        "rail_right": rail(1),
        "mid_bulkhead": mid_bulkhead(),
        "top_bulkhead": top_bulkhead(),
    }


def interfaces():
    return {
        "if_blank": plate(),
        "if_chopstick": chopstick_adapter(),
        "if_stack_male": stack_male(),
        "if_stack_female": stack_female(),
        "seal_test": seal_test(),
    }


def components():
    """電子零件的佔用空間，不列印。"""
    y = p.MAIN_Y
    out = y + p.PCB_T  # 主板朝外那一面，Heltec 焊在這裡
    m1 = y - p.STACK_GAP
    m0 = m1 - p.PCB_T  # 任務板朝外那一面
    bw, bl, bt = p.MAIN_BAT
    rw, rl, rt = p.REC_BAT
    z = BOARD_Z0
    c = {
        "main_pcb": box(-p.MAIN_W / 2, p.MAIN_W / 2, y, out, z, BOARD_Z1),
        "mission_pcb": box(-p.MISSION_W / 2, p.MISSION_W / 2, m0, m1, z, BOARD_Z1),
        "between_boards": box(-14, 14, m1, y, z + 4.7, BOARD_Z1 - 4.7),
        # 從電路圖正面看，欄 A 在這裡的 +X 側。Heltec 比中心偏 1.27 mm，讓出排母的位置
        "heltec": box(-11.5, 14.05, out, out + 7.4, z + 3.0, z + 53.3).union(box(-8.1, 10.6, out + 5, out + 11.6, z + 14, z + 51)),
        "main_back_parts": box(-14.5, 14.5, out, out + 4, z + 55.5, BOARD_Z1),
        "mission_parts": box(-9.5, 9.5, m0 - 7.7, m0, z + 17, BOARD_Z1).union(box(-14.2, 14.2, m0 - 4.2, m0, z + 17, BOARD_Z1)),
        # 兩個臥式 JST 接頭，前面留給插頭與轉彎的線
        "mission_connectors": box(-12.6, 12.6, m0 - 6.1, m0, z + 4.2, z + 15.7),
        "mission_plugs": box(-10.5, 10.5, m0 - 6.1, m0, p.CAP_L + 0.5, z + 4.2),
        "main_battery": box(-bw / 2, bw / 2, -1 - bt, -1, BAT_Z0 + 1, BAT_Z0 + 1 + bl),
        "recovery_battery": box(-rw / 2, rw / 2, 0.5, 0.5 + rt, BAT_Z0 + 6, BAT_Z0 + 6 + rl),
        "lora_antenna": box(17.2, 18.2, -6.5, -0.5, RAIL_Z0 + 3, RAIL_Z0 + 73),
        "vent": cyl(p.VENT_HEAD_D / 2, -p.SHOULDER_T - p.VENT_HEAD_H, -p.SHOULDER_T).union(
            cyl(p.VENT_TAP_D / 2 - 0.05, -p.SHOULDER_T, -p.SHOULDER_T + p.VENT_THREAD_L)
        ),
        "sensor_pcb": octagon(SENSOR_Z),
        "gps_pcb": octagon(GPS_Z),
        "imu": box(-12.7, 12.7, -8.9, 8.9, SENSOR_Z + p.PCB_T, SENSOR_Z + p.PCB_T + 6.5),
        "gps": box(-10, 10, -11, 11, GPS_Z + p.PCB_T, GPS_TOP),
        "baro": box(-6.2, 8.8, -12.8, -1.2, GPS_Z - 5.3, GPS_Z),
        "magnetometer": box(-6.8, 6.8, 0.1, 11.2, GPS_Z - 5.3, GPS_Z),
    }
    for i, (sx, sz) in enumerate(((1, 1), (1, -1), (-1, 1), (-1, -1))):
        # 四支 11 mm M2 銅柱，把任務板鎖在主板上
        post = cq.Workplane("XZ").circle(2.0).extrude(p.STACK_GAP).translate((sx * 12.7, y, z + 35 + sz * 32.5))
        c[f"board_post{i}"] = post
    for i, (sx, sy) in enumerate(((1, 1), (1, -1), (-1, 1), (-1, -1))):
        x, yy = sx * p.DISC_HOLES[0], sy * p.DISC_HOLES[1]
        c[f"standoff_a{i}"] = cyl(2.0, TOP_Z1, SENSOR_Z, x, yy)
        c[f"standoff_b{i}"] = cyl(2.0, SENSOR_Z + p.PCB_T, GPS_Z, x, yy)
        c[f"nut{i}"] = cyl(1.9, GPS_Z + p.PCB_T, GPS_Z + p.PCB_T + 1.8, x, yy)
    return c


def volume(s):
    return sum(x.Volume() for x in s.solids().vals())


def overlaps(solids):
    names, bad = list(solids), []
    boxes = {n: solids[n].val().BoundingBox() for n in names}
    for i, a in enumerate(names):
        for b in names[i + 1 :]:
            A, B = boxes[a], boxes[b]
            if A.xmax < B.xmin or B.xmax < A.xmin or A.ymax < B.ymin or B.ymax < A.ymin or A.zmax < B.zmin or B.zmax < A.zmin:
                continue
            v = volume(solids[a].intersect(solids[b]))
            if v > 0.5:
                bad.append(f"{a} 和 {b} 重疊 {v:.1f} mm3")
    return bad


def max_radius(s):
    return max(math.hypot(q.x, q.y) for q in s.val().tessellate(0.02)[0]) if s.solids().size() == 1 else max(
        math.hypot(q.x, q.y) for v in s.solids().vals() for q in v.tessellate(0.02)[0]
    )


def check(parts, comps, extra):
    bad = overlaps({**parts, **comps})
    # 骨架和裡面的東西都要能從開口整組抽出來
    for n, s in {**parts, **comps}.items():
        if n not in ("shell", "cap") and max_radius(s) > BORE_R - 0.4:
            bad.append(f"{n} 半徑 {max_radius(s):.2f}，抽不出來")
    for n, s in {**parts, **extra}.items():
        if max_radius(s) > p.BODY_BORE / 2 - 1.5:
            bad.append(f"{n} 離箭身內壁不到 1.5 mm")
    head = cyl(p.VENT_HEAD_D / 2 + 0.3, 0, p.VENT_HEAD_H)
    chopstick = cq.Workplane("YZ").circle(p.CHOP_D / 2).extrude(60, both=True).translate((0, 0, p.IF_PLATE + 2 + p.CHOP_D / 2))
    for n, s in {**extra, "竹筷": chopstick}.items():
        if n != "seal_test" and volume(head.intersect(s)) > 0.01:
            bad.append(f"{n} 碰到透氣閥")
    squeeze = 1 - (p.TUBE_ID - p.GROOVE_D) / 2 / p.ORING_CS
    fill = math.pi / 4 * p.ORING_CS**2 / ((p.TUBE_ID - p.GROOVE_D) / 2 * p.GROOVE_W)
    print(f"O 形環壓縮 {squeeze:.0%}、溝槽填滿 {fill:.0%}")
    if not (0.15 <= squeeze <= 0.30 and fill < 0.85):
        bad.append("O 形環壓縮量或溝槽大小不對")
    # 卡榫：插入方向對得上，轉 60 度後拔不出來
    t = p.IF_PLATE
    male = extra["if_stack_male"].rotate((0, 0, 0), (1, 0, 0), 180).translate((0, 0, 2 * t + 5.4))
    if volume(male.intersect(extra["if_stack_female"])) > 0.5:
        bad.append("卡榫插不進去")
    locked = male.rotate((0, 0, 0), (0, 0, 1), 60)
    if volume(locked.intersect(extra["if_stack_female"])) > 0.5:
        bad.append("卡榫轉不動")
    if volume(locked.translate((0, 0, 1.5)).intersect(extra["if_stack_female"])) < 20:
        bad.append("卡榫沒有扣住")
    return bad


def main():
    OUT.mkdir(exist_ok=True)
    parts, comps, extra = build(), components(), interfaces()
    failed, total = False, 0.0
    for name, s in {**parts, **extra}.items():
        n, g = s.solids().size(), volume(s) * p.DENSITY
        if name in parts:
            total += g
        print(f"{name:16s} {g:5.1f} g")
        if n != 1 or not s.val().isValid():
            print(f"  錯誤：{n} 塊，或形狀無效")
            failed = True
        cq.exporters.export(s, str(OUT / f"{name}.step"))
        cq.exporters.export(s, str(OUT / f"{name}.stl"), tolerance=0.05, angularTolerance=0.2)
    asm = cq.Assembly(name="avionics_capsule")
    for name, s in {**parts, **comps}.items():
        asm.add(s, name=name)
    asm.export(str(OUT / "assembly.step"))
    length = END_Z + p.SHOULDER_T
    displaced = volume(cyl(p.TUBE_OD / 2, 0, length)) / 1000
    chop = length + 2 * (p.IF_PLATE + 2 + p.CHOP_D / 2)
    print(f"兩端都用竹筷座時，兩根竹筷的中心距離 {chop:.1f} mm")
    print(f"艙長 {length:.1f} mm，核心列印件 {total:.0f} g（實心計算），排水約 {displaced:.0f} g")
    bad = check(parts, comps, extra)
    for b in bad:
        print("  錯誤：", b)
    print("檢查：", "有問題" if bad or failed else "通過")
    return 1 if bad or failed else 0


if __name__ == "__main__":
    sys.exit(main())
