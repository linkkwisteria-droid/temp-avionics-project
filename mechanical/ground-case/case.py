"""手提箱排列與面板：建立模型、檢查干涉、輸出加工檔。

需要 cadquery。執行：python mechanical/ground-case/case.py
有任何干涉就會列出來並以錯誤結束，不會輸出檔案。
"""

from __future__ import annotations

import itertools
import math
import sys
from pathlib import Path

import cadquery as cq

import params as p

OUT = Path(__file__).parent / "exports"


def tapered(z0: float, height: float) -> cq.Workplane:
    """開口在 z0，往上或往下（height 為負）逐漸縮小的箱內空間。"""
    shrink = abs(height) * math.tan(math.radians(p.DRAFT_DEG))
    wires = []
    for offset, z in ((0.0, z0), (shrink, z0 + height)):
        slab = (cq.Workplane("XY", origin=(p.IN_X / 2, p.IN_Y / 2, z))
                .rect(p.IN_X - 2 * offset, p.IN_Y - 2 * offset).extrude(1.0)
                .edges("|Z").fillet(p.CORNER_R - offset))
        wires.append(slab.faces("<Z").wires().val())
    return cq.Workplane(cq.Solid.makeLoft(wires, True))


def prism(x: float, y: float, z0: float, z1: float, shape, grow: float = 0.0) -> cq.Workplane:
    """shape 是直徑（圓）或 (寬, 高)（矩形）。"""
    base = cq.Workplane("XY", origin=(x, y, z0))
    if isinstance(shape, tuple):
        base = base.rect(shape[0] + 2 * grow, shape[1] + 2 * grow)
    else:
        base = base.circle(shape / 2 + grow)
    return base.extrude(z1 - z0)


def panel() -> cq.Workplane:
    q = p.PANEL
    body = (cq.Workplane("XY", origin=(q["x"] + q["w"] / 2, q["y"] + q["h"] / 2, p.PANEL_TOP - q["t"]))
            .rect(q["w"], q["h"]).extrude(q["t"]).edges("|Z").fillet(q["r"]))
    z0, z1 = p.PANEL_TOP - q["t"] - 1, p.PANEL_TOP + 1
    for x, y, hole, *_ in p.CONTROLS.values():
        body = body.cut(prism(x, y, z0, z1, hole))
    for x, y in p.POSTS:
        body = body.cut(prism(x, y, z0, z1, p.SCREW_CLEAR))
    return body


def post() -> cq.Workplane:
    return (cq.Workplane("XY").circle(p.POST_D / 2).extrude(p.PANEL_TOP - p.PANEL["t"])
            .faces(">Z").workplane().hole(p.SCREW_PILOT, 12.0))


def contents(grow: float = 0.0) -> dict[str, list[cq.Workplane]]:
    """每個零件的外形。grow > 0 時各方向放大，用來檢查間隙。"""
    items = {}
    for name, (x, y, z, w, d, h, _) in p.BOXES.items():
        items[name] = [cq.Workplane("XY").box(w + 2 * grow, d + 2 * grow, h + 2 * grow, centered=False)
                       .translate((x - grow, y - grow, z - grow))]
    for name, (x, y, z, length, diameter, _) in p.RODS.items():
        items[name] = [cq.Workplane("YZ", origin=(x - grow, y, z)).circle(diameter / 2 + grow)
                       .extrude(length + 2 * grow)]
    under, over = p.PANEL_TOP - p.PANEL["t"], p.PANEL_TOP
    for name, (x, y, _, below, depth, above, height) in p.CONTROLS.items():
        items[name] = [prism(x, y, under - depth - grow, under, below, grow)]
        if above is not None:
            items[name].append(prism(x, y, over, over + height + grow, above, grow))
    return items


def volume(shape: cq.Workplane) -> float:
    return sum(v.Volume() for v in shape.vals() if hasattr(v, "Volume"))


def check() -> list[str]:
    problems = []
    cavity = tapered(p.BOTTOM_DEPTH, -p.BOTTOM_DEPTH).union(tapered(p.BOTTOM_DEPTH, p.LID_DEPTH))
    solid_panel = panel()
    # 每個零件往外長一半的間隙：放大後還不相碰，實際距離就至少有 CLEARANCE。
    exact, grown = contents(), contents(p.CLEARANCE / 2)
    for i, (x, y) in enumerate(p.POSTS, 1):
        exact[f"支柱 {i}"] = [post().translate((x, y, 0))]
        grown[f"支柱 {i}"] = [prism(x, y, 0, p.PANEL_TOP - p.PANEL["t"], p.POST_D, p.CLEARANCE / 2)]
    for name, shapes in [*exact.items(), ("面板", [solid_panel])]:
        outside = sum(volume(s.cut(cavity)) for s in shapes)
        if outside > 0.5:
            problems.append(f"{name} 超出箱子 {outside:.0f} mm3")
    for (a, sa), (b, sb) in itertools.combinations(grown.items(), 2):
        shared = sum(volume(s.intersect(t)) for s in sa for t in sb)
        if shared > 0.5:
            problems.append(f"{a} 和 {b} 距離不足 {p.CLEARANCE} mm（重疊 {shared:.0f} mm3）")
    for name, shapes in exact.items():
        if any(volume(s.intersect(solid_panel)) > 0.5 for s in shapes):
            problems.append(f"{name} 和面板相碰")
    return problems


def assembly() -> cq.Assembly:
    wall = 5.0
    shell = (cq.Workplane("XY", origin=(p.IN_X / 2, p.IN_Y / 2, -wall))
             .rect(p.IN_X + 2 * wall, p.IN_Y + 2 * wall).extrude(p.BOTTOM_DEPTH + wall)
             .edges("|Z").fillet(p.CORNER_R + wall).cut(tapered(p.BOTTOM_DEPTH, -p.BOTTOM_DEPTH)))
    a = cq.Assembly(name="ground-case")
    a.add(shell, name="case-bottom", color=cq.Color(0.25, 0.25, 0.27, 0.35))
    a.add(panel(), name="panel", color=cq.Color(0.1, 0.1, 0.12, 0.6))
    shades = [(0.2, 0.55, 0.3), (0.2, 0.4, 0.7), (0.6, 0.6, 0.65)]
    for i, (name, shapes) in enumerate(contents().items()):
        color = cq.Color(*((0.9, 0.6, 0.2) if name in p.CONTROLS else shades[i % 3]))
        for j, shape in enumerate(shapes):
            a.add(shape, name=f"item-{i}-{j}", color=color)
    for i, (x, y) in enumerate(p.POSTS):
        a.add(post().translate((x, y, 0)), name=f"post-{i}", color=cq.Color(0.8, 0.8, 0.8))
    return a


def main() -> int:
    problems = check()
    if problems:
        print("\n".join(problems))
        return 1
    OUT.mkdir(exist_ok=True)
    flat = panel()
    cq.exporters.export(flat.faces(">Z").workplane().section(), str(OUT / "panel.dxf"))
    cq.exporters.export(flat, str(OUT / "panel.step"))
    cq.exporters.export(post(), str(OUT / "post.stl"))
    assembly().save(str(OUT / "ground-case.step"))
    print(f"沒有干涉，零件間隙都在 {p.CLEARANCE} mm 以上 -> {OUT}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
