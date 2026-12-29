"""小支架：雲台上的天線底板與可更換的天線座、錄影酬載支架。

需要 cadquery。執行：python mechanical/brackets/brackets.py
尺寸標「估計」的要等零件到貨後量過再列印。
"""

from __future__ import annotations

import math
import sys
from pathlib import Path

import cadquery as cq

OUT = Path(__file__).parent / "exports"

# ---- 天線轉接板 ----
# 雲台上方平台的孔距沒有原廠圖（估計），所以做成長孔，前後可以差 3 mm。
GIMBAL_HOLES = 28.0
GIMBAL_SLOT = (3.2 + 3.0, 3.2)
ANTENNA = (50.0, 47.0)  # 平板天線外形（估計），用束帶綁住，不必知道它的孔位
PLATE_T = 3.0

# ---- 可更換的天線座 ----
# 標準介面：底板上 4 個 M3 孔，邊長 40 mm 的正方形。換天線只換上面的天線座。
# 天線朝向是底板的正面（垂直底板往外）。
ANT_IF = 40.0
SMA_HOLE = 6.5  # SMA 穿牆接頭（估計）
SMA_RISE = 14.0  # 天線座墊高，後面留給接頭與同軸線轉彎（估計）
BOOM_D = 16.0  # 八木天線的桿子外徑，買到後改這裡（估計）

# ---- 錄影酬載支架 ----
BODY_TUBE_ID = 50.0  # 箭身內徑（docs/design-decisions.md 第 4 節）
BOARD = (40.0, 60.0)  # 洞洞板
BOARD_HOLE_INSET = 2.0  # 角落孔到板邊（估計）
BASE_T, POST_H, BOARD_T = 2.0, 5.0, 1.6
PARTS_H = 16.0  # 板子正面零件高度，含相機與排針（估計）
EAR = 10.0  # 兩端各多出這麼長，用 M3 鎖到隔板


def slot(x: float, y: float, w: float, h: float, t: float) -> cq.Workplane:
    return cq.Workplane("XY").center(x, y).slot2D(w, h).extrude(t)


def antenna_plate() -> cq.Workplane:
    w, h = ANTENNA[0] + 10, ANTENNA[1] + 4
    plate = cq.Workplane("XY").rect(w, h).extrude(PLATE_T).edges("|Z").fillet(4)
    d = GIMBAL_HOLES / 2
    for x in (-d, d):
        for y in (-d, d):
            plate = plate.cut(slot(x, y, *GIMBAL_SLOT, PLATE_T))
    # 左右兩側的束帶孔，束帶繞過天線的正面。
    for x in (-w / 2 + 2.8, w / 2 - 2.8):
        for y in (-12, 12):
            plate = plate.cut(cq.Workplane("XY").center(x, y).rect(2.2, 5).extrude(PLATE_T))
    for x, y in antenna_holes():
        plate = plate.cut(cq.Workplane("XY").center(x, y).circle(1.6).extrude(PLATE_T))
    # 中間開孔讓天線接頭與同軸線往後穿。
    return plate.cut(cq.Workplane("XY").circle(8).extrude(PLATE_T))


def antenna_holes() -> list[tuple[float, float]]:
    d = ANT_IF / 2
    return [(x, y) for x in (-d, d) for y in (-d, d)]


def antenna_blank(t: float = PLATE_T) -> cq.Workplane:
    """空白天線座：只有標準孔，拿來改成自己的天線。"""
    s = cq.Workplane("XY").rect(ANT_IF + 10, ANT_IF + 10).extrude(t).edges("|Z").fillet(4)
    for x, y in antenna_holes():
        s = s.cut(cq.Workplane("XY").center(x, y).circle(1.6).extrude(t))
    return s


def antenna_sma() -> cq.Workplane:
    """有 SMA 接頭的天線：墊高的平台，中間一個穿牆接頭孔。平台朝下列印。"""
    s = antenna_blank().cut(cq.Workplane("XY").circle(SMA_HOLE / 2).extrude(PLATE_T))
    for x, y in antenna_holes():
        post = cq.Workplane("XY").center(x, y).circle(4).circle(1.6).extrude(PLATE_T + SMA_RISE)
        s = s.union(post)
    return s


def antenna_boom() -> cq.Workplane:
    """八木天線：桿子插進套筒，用兩顆 M3 從側面頂住。"""
    h, r = 28.0, BOOM_D / 2 + 0.3
    s = antenna_blank(4.0).union(cq.Workplane("XY").circle(r + 4).extrude(h))
    s = s.cut(cq.Workplane("XY").circle(r).extrude(h))
    for z in (12, 22):  # 直徑 2.5 mm，M3 螺絲直接攻進塑膠
        s = s.cut(cq.Workplane("YZ").center(0, z).circle(1.25).extrude(r + 10))
    return s


def camera_mount() -> cq.Workplane:
    w, length = BOARD[0], BOARD[1] + 2 * EAR
    base = cq.Workplane("XY").rect(w, length).extrude(BASE_T).edges("|Z").fillet(3)
    # 中間挖空減重，留下橫桿讓電池束帶可以穿過。
    for y in (-16, 16):
        base = base.cut(cq.Workplane("XY").center(0, y).rect(w - 14, 22).extrude(BASE_T))
    hx, hy = BOARD[0] / 2 - BOARD_HOLE_INSET, BOARD[1] / 2 - BOARD_HOLE_INSET
    for x in (-hx, hx):
        for y in (-hy, hy):
            # 柱子比孔大很多會超出板邊，所以往內偏一點。
            px = math.copysign(abs(x) - 1.0, x)
            base = base.union(cq.Workplane("XY").center(px, y).rect(6, 6).extrude(BASE_T + POST_H))
            base = base.cut(cq.Workplane("XY").center(x, y).circle(0.8).extrude(BASE_T + POST_H))
    for x in (-12, 12):
        for y in (-(length / 2 - 4), length / 2 - 4):
            base = base.cut(cq.Workplane("XY").center(x, y).circle(1.6).extrude(BASE_T))
    return base


def camera_clearance() -> float:
    """把底板往箭身一側靠，算出零件最高處離箭身內壁還有多少。"""
    r, half = BODY_TUBE_ID / 2, BOARD[0] / 2
    bottom = -math.sqrt(r**2 - half**2)  # 底板兩個邊角剛好碰到內壁
    top = bottom + BASE_T + POST_H + BOARD_T + PARTS_H
    lens_half = 6.0  # 最高的零件在中間，寬度約 12 mm
    return math.sqrt(r**2 - lens_half**2) - top


def main() -> int:
    gap = camera_clearance()
    if gap < 1.0:
        print(f"錄影酬載放不進 {BODY_TUBE_ID} mm 箭身，差 {1.0 - gap:.1f} mm")
        return 1
    OUT.mkdir(exist_ok=True)
    shapes = {
        "antenna_plate": antenna_plate(),
        "antenna_blank": antenna_blank(),
        "antenna_sma": antenna_sma(),
        "antenna_boom": antenna_boom(),
        "camera_mount": camera_mount(),
    }
    for name, shape in shapes.items():
        solid = shape.val()
        assert solid.isValid() and len(shape.solids().vals()) == 1, name
        for ext in ("step", "stl"):
            cq.exporters.export(shape, str(OUT / f"{name}.{ext}"))
        print(f"{name}: 實心 PETG 約 {shape.val().Volume() / 1000 * 1.27:.1f} g")
    print(f"錄影酬載最高處離箭身內壁 {gap:.1f} mm")
    return 0


if __name__ == "__main__":
    sys.exit(main())
