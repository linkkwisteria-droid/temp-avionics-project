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
        (box(cx - 5.3, cy - 10.5, z2 + 1.2, cx + 7.1, cy + 0.7, z2 + 3.8), "silver"),  # Wio-SX1262
        (box(cx + 3.7, cy - 10.0, z2 + 3.8, cx + 6.5, cy - 7.2, z2 + 4.4), "gold"),  # LoRa 的 IPEX 座，在遠離 USB 的一端
        (pins([(2 * G, -2 * G), (2 * G, -3 * G)], SPACER, -2.0), "red"),  # BAT 短線
    )


def heltec():
    """Heltec WiFi LoRa 32 V3。尺寸取自規格書第 14 頁；底面有電池座，所以墊高 5 mm。"""
    z0, z1 = 5.0, 6.6
    cx = 4.5 * G
    y1, y0 = 2.75, -47.45
    rows = [(x, -i * G) for x in (0, 9 * G) for i in range(18)]
    save(
        "Heltec_V3",
        (box(-1.2, -44.4, 0, 1.2, 1.2, z0).union(box(9 * G - 1.2, -44.4, 0, 9 * G + 1.2, 1.2, z0)), "black"),
        (pins(rows, z1 + 0.8), "gold"),
        (box(cx - 12.75, -45.1, z0, cx + 12.75, y1, z1).union(box(cx - 6, y0, z0, cx + 6, -45.0, z1)), "pcb_black"),
        (box(cx - 4.5, y1 - 7.0, z1, cx + 4.5, y1 + 0.7, z1 + 3.2), "silver"),  # USB-C
        (box(cx - 3.0, y1 - 6.0, 1.4, cx + 3.0, y1 - 2.7, z0), "white"),  # 底面的電池座
        (box(cx - 9.3, -45.1, z1, cx + 9.3, -11.9, z1 + 4.9), "white"),
        (box(cx - 9.0, -42.2, z1 + 4.9, cx + 9.0, -14.9, z1 + 5.0), "black"),  # 螢幕
        (cyl(cx + 6.5, -10.0, 1.3, z1, z1 + 1.3), "gold"),  # LoRa 的 IPEX 座，在 USB 端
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


def stack_parts():
    """水平板、任務板與板間接頭。"""
    # BN-220 用雙面膠貼在板子中央，四條線焊到 1 到 4 腳
    save("BN-220", (box(-4.92, 3.35, 0.5, 15.08, 25.35, 3.0), "pcb_black"), (box(-3.92, 5.35, 3.0, 14.08, 23.35, 7.0), "ceramic"),
         *[(cyl(i * G, 0, 0.5, 0, 2.0).union(box(i * G - 0.4, 0, 1.2, i * G + 0.4, 3.4, 2.0)), c)
           for i, c in enumerate(["black", "green", "white", "red"])])
    save("TP4056", (box(-2.3, -26.6, 3.0, 15.0, 1.2, 4.6), "blue"), (box(1.9, -5.5, 4.6, 10.8, 2.2, 7.8), "silver"),
         (box(4, -16, 4.6, 8.5, -12, 6.2), "black"),
         (pins([(0, 0), (5 * G, 0), (0, -10 * G), (2 * G, -10 * G), (3 * G, -10 * G), (5 * G, -10 * G)], 5.2), "gold"))
    save("U3V16F5", (strip(3), "black"), (pins(row(3), 4.5), "gold"), (box(-1.5, -11.8, SPACER, 6.6, 1.3, 4.1), "green"),
         (box(0.5, -8, 4.1, 4.5, -4, 5.6), "black"))
    save("SOT23_Adapter", (strip(3), "black"), (pins(row(3), 4.9), "gold"), (box(-1.3, -1.3, SPACER, 6.4, 4.0, 4.1), "green"),
         (box(1.1, 1.3, 4.1, 4.0, 2.7, 5.2), "black"))
    save("JST_XH_3P", (box(-2.45, -2.4, 0, 7.53, 3.35, 7).cut(box(-1.65, -1.6, 1.5, 6.73, 2.5, 8)), "white"), (pins(row(3), 6), "gold"))
    save("JST_XH_4P", (box(-2.45, -2.4, 0, 10.07, 3.35, 7).cut(box(-1.65, -1.6, 1.5, 9.27, 2.5, 8)), "white"), (pins(row(4), 6), "gold"))
    save("CP_D6.3_P2.54", (pins(row(2), 0.1), "silver"), (cyl(G / 2, 0, 3.15, 0, 11), "black"))
    # 臥式接頭，插頭從板子邊緣插入。高度取自 KiCad 的 JST 模型
    for n in (3, 4):
        w = 2.5 * n - 0.05
        shell = box(-2.45, -2.3, 0, w, 9.2, 6.1).cut(box(-1.65, 2.0, 0.8, w - 0.8, 10, 5.3))
        save(f"JST_XH_{n}P_Side", (shell, "white"), (pins(row(n), 2.5), "gold"))
    flat = cq.Workplane("XZ").circle(3.15).extrude(-11).translate((G / 2, 1.7, 3.15))
    save("CP_D6.3_Flat", (pins(row(2), 1.5), "silver"), (flat, "black"))
    save("Polyfuse_Flat_P5.08", (pins([(0, 0), (2 * G, 0)], 1.2), "silver"), (box(-1.4, 1.0, 0.2, 6.5, 11.9, 3.3), "yellow"))
    save("Wires_3P", *[(cyl(i * G, 0, 0.8, 0.0, 5.0), c) for i, c in enumerate(("orange", "red", "brown"))])
    for n in (4, 8):
        # 排母 8.5 mm 加排針塑膠座 2.5 mm，兩塊板相距 11 mm
        save(f"Socket_1x{n:02d}", (box(-1.27, -1.27, 0, (n - 1) * G + 1.27, 1.27, 8.5), "black"), (pins(row(n), 0.1), "gold"))
        save(f"Pins_Down_1x{n:02d}", (strip(n), "black"), (pins(row(n), 8.5, -1.6), "gold"))
    for n in (4, 6):
        wires = None
        for x, _ in row(n):
            w = cyl(x, 0, 0.3, -2.0, 5.0)
            wires = w if wires is None else wires.union(w)
        save(f"Joint_1x{n:02d}", (wires, "silver"))


def main():
    xiao()
    stack_parts()
    breakout(
        "LSM6DSO32_Module", 9, -2.54, -2.54, 22.86, 15.24, "blue",
        [(0, 12.7), (20.32, 12.7)], 1.25,
        lambda t: [(box(8.9, 6.5, t, 11.4, 9.5, t + 0.9), "black"),
                   (box(-1.6, 4.9, t, 2.8, 9.0, t + 2.9).union(box(17.5, 4.9, t, 21.9, 9.0, t + 2.9)), "white")],
    )
    breakout(
        "Magnetometer", 5, -1.65, -1.1, 11.81, 9.9, "blue",
        [(0.5, 8.0), (9.7, 8.0)], 1.2,
        lambda t: [(box(3.6, 4.5, t, 6.6, 7.5, t + 0.9), "black")],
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
    save("Wires_2P", *[(cyl(i * G, 0, 0.8, 0.0, 9.0), c) for i, c in enumerate(("red", "black"))])
    for n in (3, 4):
        save(f"Header_1x{n:02d}", (strip(n), "black"), (pins(row(n), 8.5), "gold"))
    devkit()
    heltec()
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
