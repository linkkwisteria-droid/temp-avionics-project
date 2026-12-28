"""航電架尺寸，單位 mm。改這裡，再執行 enclosure.py 重新輸出。

標「實測」的數字目前是官方圖、賣家資料或照片估計，買到實物後要量過再列印。
座標：Z 沿箭身往箭頭，X 是板寬方向，Y 朝電路板正面。
"""

# 箭身
BODY_BORE = 50.0  # 箭身內徑（設計文件第 4 節）
END_OD = 49.4  # 端板外徑，依箭身實際內徑調整（實測）
FIT = 0.2  # 每側配合間隙，依印表機試印調整（實測）

# 端板
END_T = 1.6
CLAMP_X = (12.0, 19.5)  # 夾住滑軌的左右兩塊
CLAMP_LEN = 7.5
CLAMP_LIP = 2.5
CLEAR_M2, PILOT_M2 = 2.2, 1.6
# 從箭身側面鎖進來的螺絲座，是否採用由結構組決定
BODY_SCREW_ANGLES = (90, 180, 270)
BODY_SCREW_PILOT = 2.5  # M3 自攻孔
BOSS_W, BOSS_R, BOSS_LEN = 7.0, 19.5, 8.0

# 洞洞板 4 x 6 cm
PCB_W, PCB_L, PCB_T = 40.0, 60.0, 1.6
PCB_HOLE_INSET = 2.0  # 角落孔到板邊（實測）
PCB_FRONT_Y = 1.0  # 板子正面離箭身中心的高度
STANDOFF_H = 6.0  # 背面有電阻與焊點，要留空間
STANDOFF_D = 5.0

# 沿箭身方向的排列
TAIL_GAP = 9.0  # 尾端板到主板
BOARD_GAP = 8.0  # 兩片板之間，留給 6 條線
NOSE_GAP = 13.0  # GPS 的 SMA 座會凸出上層板（實測）

# 滑軌
PLATE_T = 1.6
RAIL_X = (16.0, 17.5)  # 加強肋的位置
RAIL_H = 2.0  # 太高會碰到板子背面的焊點
WINDOW_X = 13.0  # 鏤空範圍的一半寬度

# 電池，1S 500 mAh，買到後改成實物尺寸（實測）
BAT_W, BAT_L, BAT_T = 30.0, 36.0, 6.0
BAT_Z = 40.0  # 電池尾端位置

# 尾端板開口，(x, y)
USB_POS, USB_SIZE = (8.89, 6.0), (13.0, 8.0)  # 插頭要伸得進來（實測）
ANT_POS, ANT_D = (6.5, -13.3), 6.5  # SMA 穿牆座
SWITCH_POS, SWITCH_D = (-6.5, -13.3), 6.2  # 小型搖頭開關（實測）
SD_STOP_Z = 10.0  # 擋住記憶卡的凸塊高度（實測，要離卡片約 0.5 mm）

DENSITY = 1.27e-3  # PETG，g/mm3
MASS_BUDGET = 30.0  # g，docs/weight-budget.csv 的外殼與蓋子
