"""產生洞洞板零件的 3D 模型，給 KiCad 的 3D 檢視用。

執行：python hardware/p1b-perfboard/3dmodels/make_models.py
需要：pip install cadquery（用 Python 3.13）

模型只表示外形與高度，不是原廠檔案。原點是封裝的 1 號腳，板面是 z = 0。
KiCad 封裝的 y 往下，模型的 y 往上，所以這裡的 y 要變號。
"""

from pathlib import Path

import cadquery as cq

OUT = Path(__file__).parent
G = 2.54
SPACER = 2.5  # 模組直接焊在板上時，排針塑膠座的高度
C = {
    "black": (0.08, 0.08, 0.09), "pcb_black": (0.05, 0.06, 0.08), "blue": (0.05, 0.2, 0.5), "purple": (0.3, 0.08, 0.4),
    "silver": (0.75, 0.76, 0.78), "gold": (0.85, 0.65, 0.2), "white": (0.93, 0.93, 0.9), "beige": (0.8, 0.68, 0.48),
    "red": (0.85, 0.1, 0.1), "orange": (0.85, 0.45, 0.1), "ceramic": (0.85, 0.65, 0.5), "green": (0.1, 0.55, 0.2),
    "yellow": (0.9, 0.8, 0.1), "brown": (0.4, 0.2, 0.08),
}


def box(x0, y0, z0, x1, y1, z1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0, centered=False).translate((x0, y0, z0))


def cyl(x, y, r, z0, z1):
    return cq.Workplane("XY").circle(r).extrude(z1 - z0).translate((x, y, z0))


def save(name, *items):
    a = cq.Assembly(name=name)
    for i, (shape, color) in enumerate(items):
        a.add(shape, name=f"p{i}", color=cq.Color(*C[color]))
    a.export(str(OUT / f"{name}.step"))


def pins(xy, top, bottom=-3.0):
    s = None
    for x, y in xy:
        b = box(x - 0.32, y - 0.32, bottom, x + 0.32, y + 0.32, top)
        s = b if s is None else s.union(b)
    return s


def row(n, y=0.0):
    return [(i * G, y) for i in range(n)]


def strip(n):
    """一排排針的塑膠座。"""
    return box(-1.2, -1.2, 0, (n - 1) * G + 1.2, 1.2, SPACER)


def breakout(name, n, x0, y0, x1, y1, color, holes, hole_r, extra):
    """一排腳的模組板。座標已經是 y 往上。"""
    t = SPACER + 1.6
    pcb = box(x0, y0, SPACER, x1, y1, t)
    for x, y in holes:
        pcb = pcb.cut(cyl(x, y, hole_r, 0, 9))
    save(name, (strip(n), "black"), (pins(row(n), t + 0.8), "gold"), (pcb, color), *extra(t))


def xiao():
    left = [(0, -i * G) for i in range(7)]
    right = [(6 * G, -i * G) for i in range(7)]
    z1 = SPACER + 1.2  # XIAO 上表面
    z2 = z1 + 3.9  # 板對板接頭撐起的高度
    cx, cy = 7.62, -7.65
    save(
        "XIAO_Wio",
        (box(-1.2, -16.44, 0, 1.2, 1.2, SPACER).union(box(14.04, -16.44, 0, 16.44, 1.2, SPACER)), "black"),
        (pins(left + right, z1 + 0.8), "gold"),
        (box(cx - 8.9, cy - 10.57, SPACER, cx + 8.9, cy + 10.57, z1), "pcb_black"),
        (box(cx - 4.5, cy + 4.6, z1, cx + 4.5, cy + 11.9, z1 + 3.2), "silver"),  # USB-C
        (box(cx - 2, cy - 5, z1, cx + 5, cy + 2, z1 + 0.9), "black"),
        (box(cx - 1.6, cy - 10.3, z1, cx + 5.9, cy - 7.4, z2), "white"),  # 板對板接頭
        (box(cx - 8.94, cy - 10.77, z2, cx + 8.94, cy + 10.77, z2 + 1.2), "pcb_black"),
        (box(cx - 5.8, cy - 4.6, z2 + 1.2, cx + 5.8, cy + 7.0, z2 + 3.8), "silver"),  # Wio-SX1262
        (box(cx - 8.2, cy + 7.6, z2 + 1.2, cx - 5.4, cy + 10.2, z2 + 2.4), "gold"),  # IPEX
        (pins([(2 * G, -2 * G), (2 * G, -3 * G)], SPACER, -2.0), "red"),  # BAT 短線
    )


def devkit():
    """ESP32-S3-DevKitC-1U 插在兩排排母上。板長是估計值。"""
    left = [(0, -i * G) for i in range(22)]
    right = [(9 * G, -i * G) for i in range(22)]
    z = 8.5 + 2.5  # 排母加上排針塑膠座
    y1, y0 = 8.0, -56.0
    sockets = box(-1.27, -21 * G - 1.27, 0, 1.27, 1.27, 8.5).union(box(9 * G - 1.27, -21 * G - 1.27, 0, 9 * G + 1.27, 1.27, 8.5))
    save(
        "DevKitC_1U",
        (sockets, "black"),
        (pins(left + right, z + 1.6, -3.0), "gold"),
        (box(-1.27, y0, z, 9 * G + 1.27, y1, z + 1.6), "pcb_black"),
        (box(2.4, -11.2, z + 1.6, 20.4, 8.0, z + 4.8), "silver"),
        (box(1.6, y0 - 1, z + 1.6, 10.6, y0 + 6.3, z + 4.8).union(box(12.2, y0 - 1, z + 1.6, 21.2, y0 + 6.3, z + 4.8)), "silver"),
    )


def sense():
    """XIAO ESP32S3 Sense：上層是相機與 microSD 板，高度是估計值。"""
    left = [(0, -i * G) for i in range(7)]
    right = [(6 * G, -i * G) for i in range(7)]
    z1 = SPACER + 1.2
    z2 = z1 + 3.9
    cx, cy = 7.62, -7.65
    save(
        "XIAO_Sense",
        (box(-1.2, -16.44, 0, 1.2, 1.2, SPACER).union(box(14.04, -16.44, 0, 16.44, 1.2, SPACER)), "black"),
        (pins(left + right, z1 + 0.8), "gold"),
        (box(cx - 8.9, cy - 10.57, SPACER, cx + 8.9, cy + 10.57, z1), "pcb_black"),
        (box(cx - 4.5, cy + 4.6, z1, cx + 4.5, cy + 11.9, z1 + 3.2), "silver"),
        (box(cx - 1.6, cy - 10.3, z1, cx + 5.9, cy - 7.4, z2), "white"),
        (box(cx - 8.9, cy - 10.57, z2, cx + 8.9, cy + 4.0, z2 + 1.2), "pcb_black"),
        (box(cx - 4.3, cy - 8.0, z2 + 1.2, cx + 4.3, cy + 0.6, z2 + 5.2), "black"),
        (cyl(cx, cy - 3.7, 3.4, z2 + 5.2, z2 + 6.6), "silver"),
        (pins([(2 * G, -2 * G), (2 * G, -3 * G)], SPACER, -2.0), "red"),
    )


def gps():
    gx, z = 5.08 - 12.6, 5.0
    x1, y0, y1 = gx + 25.2, 4.1, 43.0
    cx = 5.08
    posts = [(gx + 2.6, y0 + 2.6), (x1 - 2.6, y0 + 2.6)]
    post = cyl(*posts[0], 2.2, 0, z).union(cyl(*posts[1], 2.2, 0, z))
    pcb = box(gx, y0, z, x1, y1, z + 1.6)
    for h in posts:
        pcb = pcb.cut(cyl(*h, 1.6, 0, 20))
    lead = None  # 5 腳接線從 GPS 板邊彎下來焊到洞洞板
    for x, _ in row(5):
        w = box(x - 0.32, -0.32, -3, x + 0.32, 0.32, z + 2).union(box(x - 0.32, -0.32, z + 1.6, x + 0.32, 6.5, z + 2.2))
        lead = w if lead is None else lead.union(w)
    sma = cq.Workplane("XZ").circle(3.1).extrude(-10).translate((cx, y1, z + 3.6))
    save(
        "NEO-M8N",
        (post, "gold"),
        (pcb, "blue"),
        (lead, "gold"),
        (box(cx - 12.5, y0 + 6.5, z + 1.6, cx + 12.5, y0 + 31.5, z + 5.6), "ceramic"),
        (box(cx - 10.5, y0 + 8.5, z + 5.6, cx + 10.5, y0 + 29.5, z + 5.7), "silver"),
        (box(cx - 3.2, y1 - 5, z + 1.6, cx + 3.2, y1, z + 7.0).union(sma), "gold"),
        (box(cx - 6, y0 + 8, z - 2.4, cx + 6, y0 + 24, z), "silver"),
    )


def recovery_parts():
    """開傘介面用的 MOSFET 與 JST XH 插座。外形是一般 TO-220 與 XH 的概略尺寸。"""
    body = box(-2.46, -1.3, 4.0, 7.54, 3.2, 13.0)
    tab = box(-2.46, 1.9, 13.0, 7.54, 3.2, 19.5).cut(
        cq.Workplane("XZ").circle(1.8).extrude(9).translate((G, 8, 16.5)))
    save("TO-220_G-D-S", (pins(row(3), 4.0), "silver"), (body, "black"), (tab, "silver"))
    shell = box(-2.45, -2.4, 0, 4.99, 3.4, 7).cut(box(-1.65, -1.6, 1.5, 4.19, 2.6, 8))
    # 直接焊的線：這兩處故意不用插座，避免和 e-match 的插座插錯。
    save("Wires_2P", *[(cyl(i * G, 0, 0.8, 0.0, 9.0), c) for i, c in enumerate(("red", "black"))])
    save("JST_XH_2P", (shell, "white"), (pins(row(2), 6), "silver"))


def main():
    xiao()
    gps()
    breakout(
        "LSM6DSO32_Module", 9, -2.54, -2.54, 22.86, 15.24, "blue",
        [(0, 12.7), (20.32, 12.7)], 1.25,
        lambda t: [(box(8.9, 6.5, t, 11.4, 9.5, t + 0.9), "black"),
                   (box(-1.6, 4.9, t, 2.8, 9.0, t + 2.9).union(box(17.5, 4.9, t, 21.9, 9.0, t + 2.9)), "white")],
    )
    breakout(
        "GY-BMP280", 6, -1.15, -1.3, 13.85, 10.2, "purple",
        [(1.4, 7.6), (11.3, 7.6)], 1.5,
        lambda t: [(box(5.1, 6.0, t, 7.6, 8.0, t + 0.95), "silver"), (box(2.2, 2.8, t, 10.5, 3.8, t + 0.5), "black")],
    )
    breakout(
        "microSD_3V3", 6, -2.65, -1.3, 15.35, 16.7, "blue",
        [(-1.2, 2.6), (13.9, 2.6)], 1.0,
        lambda t: [(box(-0.8, 4.2, t, 13.5, 16.7, t + 1.9), "silver"), (box(0.8, 10, t + 0.5, 11.8, 19.5, t + 1.3), "black")],
    )
    recovery_parts()
    for n in (3, 4, 5):
        save(f"Header_1x{n:02d}", (strip(n), "black"), (pins(row(n), 8.5), "gold"))
    devkit()
    sense()
    save("CP_D10_P5.08", (pins([(0, 0), (2 * G, 0)], 0.1), "silver"), (cyl(G, 0, 5, 0, 12.5), "black"))
    diode = cq.Workplane("YZ").circle(1.35).extrude(5.2).translate((1.21, 0, 1.4))
    band = cq.Workplane("YZ").circle(1.37).extrude(0.8).translate((1.9, 0, 1.4))
    save("D_DO-41_P7.62", (pins([(0, 0), (3 * G, 0)], 1.4).union(box(0, -0.3, 1.1, 3 * G, 0.3, 1.7)), "silver"),
         (diode, "black"), (band, "silver"))
    colors = ["red", "black", "yellow", "green", "blue", "white"]  # 板間線，腳 1 到 6
    save("Wires_1x06", *[(cyl(i * G, 0, 0.6, 0.0, 4.0).union(cyl(i * G, 0, 0.3, -2.5, 0.1)), c) for i, c in enumerate(colors)])
    shell = box(-2.45, -2.4, 0, 4.99, 3.35, 7).cut(box(-1.65, -1.6, 1.5, 4.19, 2.5, 8))
    save("Conn_1x02", (shell, "white"), (pins(row(2), 6), "gold"))
    lead = pins([(0, 0), (3 * G, 0)], 1.4).union(box(0, -0.25, 1.1, 3 * G, 0.25, 1.6))
    rbody = cq.Workplane("YZ").circle(1.2).extrude(6.3).translate((0.66, 0, 1.35))
    save("R_Axial_P7.62", (lead, "silver"), (rbody, "beige"))
    for name, n, col in (("C_P5.08", 2, "orange"), ("C_P2.54", 1, "blue")):
        cx = n * G / 2
        save(name, (pins([(0, 0), (n * G, 0)], 1.2), "silver"), (box(cx - 2.4, -1.1, 0.8, cx + 2.4, 1.1, 5.2).edges("|Y").fillet(1.8), col))
    led = cyl(G / 2, 0, 1.5, 2.0, 5.8).union(cyl(G / 2, 0, 1.9, 2.0, 3.0)).union(cq.Workplane("XY").sphere(1.5).translate((G / 2, 0, 5.8)))
    save("LED_P2.54", (pins(row(2), 2.2), "silver"), (led, "red"))
    to92 = cyl(G, 0, 2.4, 3.0, 7.6).cut(box(-5, -5, 0, 10, -1.3, 9))
    save("TO-92_P2.54", (pins(row(3), 3.2), "silver"), (to92, "black"))
    save("Buzzer_P7.62", (cyl(3.81, 0, 6, 0, 9.5).cut(cyl(3.81, 0, 1.2, 8, 10)), "black"), (pins([(0, 0), (3 * G, 0)], 0.1), "silver"))


if __name__ == "__main__":
    main()
