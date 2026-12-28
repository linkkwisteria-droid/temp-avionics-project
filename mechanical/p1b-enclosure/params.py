"""外殼尺寸，單位 mm。改這裡，再執行 enclosure.py 重新輸出。

標「實測」的數字目前是官方圖、賣家資料或照片估計，買到實物後要量過再列印。
座標：Z 沿箭身往箭頭，X 是板寬方向，Y 朝電路板正面。
"""

# 箭身
BODY_BORE = 50.0  # 箭身內徑（設計文件第 4 節）
BAND_OD = 49.4  # 兩端加厚環的外徑，也負責讓外殼置中
TUBE_OD = 48.0
TUBE_WALL = 1.2  # 太厚會超重，太薄容易壓扁
BAND_LEN = 10.0
FIT = 0.2  # 每側配合間隙，依印表機試印調整（實測）

# 蓋子
FLANGE_T = 2.5
SPIGOT_LEN = 8.0  # 插進外筒的長度
SPIGOT_WALL = 3.5
GASKET_T = 1.0  # 平面墊片（D13）
SCREW_CLEAR = 2.2  # M2 沉頭螺絲
SCREW_PILOT = 1.6  # M2 自攻孔
SCREW_HEAD = 3.9
SCREW_ANGLES = (90, 215, 325)  # 避開滑軌與 USB 開口

# 洞洞板 4 x 6 cm
PCB_W, PCB_L, PCB_T = 40.0, 60.0, 1.6
PCB_HOLE_INSET = 2.0  # 角落孔到板邊（實測）
PCB_FRONT_Y = 1.0  # 板子正面離箭身中心的高度
STANDOFF_H = 6.0  # 背面有電阻與焊點，要留空間
STANDOFF_D = 5.0

# 沿箭身方向的排列
TAIL_GAP = 9.0  # 尾蓋到主板
BOARD_GAP = 8.0  # 兩片板之間，留給 6 條線
NOSE_GAP = 13.0  # GPS 的 SMA 座會凸出上層板（實測）

# 滑軌
PLATE_T = 2.0
RAIL_X = (16.0, 17.5)  # 兩側加強肋，也擋住電池
RAIL_H = 3.0

# 電池，1S 500 mAh，買到後改成實物尺寸（實測）
BAT_W, BAT_L, BAT_T = 30.0, 36.0, 6.0
BAT_Z = 40.0  # 電池尾端位置

# 尾蓋開口，(x, y)
USB_POS, USB_SIZE = (8.89, 6.0), (13.0, 8.0)  # 插頭要伸得進來（實測）
ANT_POS, ANT_D = (6.5, -13.3), 6.5  # SMA 穿牆座
SWITCH_POS, SWITCH_D = (-6.5, -13.3), 6.2  # 小型搖頭開關（實測）
SD_STOP_Z = 10.0  # 擋住記憶卡的凸塊高度（實測，要離卡片約 0.5 mm）

# 外筒開孔
VENT_D = 1.5  # 氣壓計透氣孔，內側貼 ePTFE 膜
LED_D = 3.2

DENSITY = 1.27e-3  # PETG，g/mm3
