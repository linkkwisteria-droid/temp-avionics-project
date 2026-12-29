"""航電架尺寸，單位 mm。改這裡，再執行 enclosure.py 重新輸出。

標「實測」的數字目前是官方圖、賣家資料或照片估計，買到實物後要量過再列印。
座標：Z 沿箭身往箭頭，X 是主板的寬度方向，Y 從主板指向回收板。箭身中心是 X = Y = 0。
"""

# 箭身
BODY_BORE = 50.0  # 箭身內徑（設計文件第 4 節）
END_OD = 49.4  # 端板外徑，依箭身實際內徑調整（實測）
FIT = 0.2  # 每側配合間隙，依印表機試印調整（實測）

# 主板與回收板：4 x 6 cm 雙面洞洞板，面對面疊在一起，整疊置中
PCB_W, PCB_L, PCB_T = 40.0, 60.0, 1.6
PCB_HOLE_INSET = 2.0  # 角落孔到板邊（實測）
STACK_GAP = 11.0  # 兩板相距 = 排母 8.5 + 排針塑膠座 2.5（實測）
TAIL_GAP = 16.0  # 尾端板到主板，放開關與天線座，還要留同軸線轉彎的空間
NOSE_GAP = 9.0  # 主板到頭端板，留給 6 條焊線轉彎

# 側軌
RAIL_X = 23.3  # 側軌外緣
BOSS_X = 15.9  # 角落螺絲座的內緣
BOSS_L = 5.0  # 角落螺絲座蓋住電路板的長度，太長會碰到 J11
CLEAR_M2, PILOT_M2 = 2.2, 1.6
AXIAL_X = 21.0  # 端板鎖進側軌的螺絲

# 端板
END_T = 1.6
BODY_SCREW_ANGLES = (90, 210, 330)  # 從箭身側面鎖進來，是否採用由結構組決定
BODY_SCREW_PILOT = 2.5  # M3 自攻孔
BOSS_W, BOSS_R, BOSS_LEN = 7.0, 19.5, 8.0

# 水平圓板
DISC_D, DISC_T = 48.0, 1.6
DISC_HOLE = 14.5  # 四個 M2 孔在 (±14.5, ±14.5)
SENSOR_STANDOFF, GPS_STANDOFF = 6.0, 15.0  # M2 銅柱長度
WIRE_NOTCH = (21.8, 5.0, 2.5)  # 回收線往箭頭走的缺口（x, y, 半徑）

# 電池（寬、長、厚），買到後改成實物尺寸（實測）
MAIN_BAT = (30.0, 36.0, 6.0)
REC_BAT = (20.0, 24.0, 6.0)
MAIN_BAT_Z = 24.4  # 離主板尾端邊緣的距離，要避開 XIAO
REC_BAT_Z = 0.5
TRAY_T = 1.2
MAIN_TRAY_H, REC_TRAY_H = 4.0, 3.0  # 托盤離板面的高度，要蓋過電阻與焊點

# 尾端板開口，(x, y)
USB_POS, USB_SIZE = (1.27, -12.4), (13.0, 8.0)  # 插頭要伸得進來（實測）
ANT_POS, ANT_D = (0.0, 2.0), 6.5  # SMA 穿牆座，靠近中心線，天線朝箭尾
SWITCH_D = 6.2  # 小型搖頭開關（實測）
MAIN_SWITCH_POS, ARM_SWITCH_POS = (-9.0, 12.0), (9.0, 12.0)
SD_POS, SD_SIZE = (10.1, -0.8), (6.0, 3.6)  # 擋住記憶卡的柱子
SD_STOP_Z = 19.6  # 柱子高度（實測，要離卡片約 0.5 mm）

DENSITY = 1.27e-3  # PETG，g/mm3
MASS_BUDGET = 30.0  # g，docs/weight-budget.csv 的外殼與蓋子
