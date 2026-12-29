"""密封航電艙的尺寸，單位 mm。改這裡，再執行 capsule.py 重新輸出。

標「實測」的數字是官方圖、賣家資料或假設，買到實物後要量過再列印。
座標：Z 沿箭身往箭頭，Z = 0 是艙的開口（箭尾端）。中心是 X = Y = 0。
"""

BODY_BORE = 50.0  # 紙管內徑（實測）

# 艙體：PETG、0.4 mm 噴嘴。壁厚 2 mm = 5 圈牆，每圈線寬設 0.4
TUBE_OD, TUBE_ID = 45.0, 41.0
END_WALL = 2.4  # 箭頭端封死
SLED_R = 19.9  # 內部骨架最大半徑，要比內孔小，才能順利抽出來

# 開口端加厚一圈，用來鎖三顆 M3 沉頭螺絲
COLLAR_OD, COLLAR_L = 46.4, 10.0
MOUTH_ID = 41.8  # 開口處稍大，O 形環才不會被螺絲孔割傷
SCREW_Z = 4.5
SCREW_ANGLES = (0, 90, 180)  # 故意不對稱，蓋子只有一個方向裝得上

# O 形環：JIS B 2401 G35（內徑 34.4、線徑 3.1），兩條（實測）
GROOVE_D, GROOVE_W, ORING_CS = 36.0, 4.2, 3.1
GROOVE_Z = (12.0, 20.0)  # 溝槽靠開口的一側
PLUG_D = 40.6  # 蓋子插進艙裡的直徑
CAP_L = 28.0
SHOULDER_T = 3.0

# M3 熱壓銅螺母（實測）
INSERT_D, INSERT_L = 4.0, 5.6

# 標準介面：艙的兩端都一樣，4 個 M3 在直徑 28 mm 的圓上
IF_R, IF_ANGLES = 14.0, (45, 135, 225, 315)

# 蓋子上的兩個線孔，在同一側，共用一個灌環氧樹脂的凹槽
CABLE_R, CABLE_ANGLES = 12.0, (253, 287)
CABLE_D, POT_D, POT_Z = 6.0, 8.5, 3.5

# M12 x 1.5 高流量防水透氣閥。尺寸取自 GORE PolyVent High Airflow 規格書，換別牌要改
# 流量太小時，艙內氣壓跟不上外面，高度會落後，所以不要換成更小的閥
VENT_TAP_D = 10.5  # 印好後用 M12 x 1.5 絲攻
VENT_CHAMFER_D = 14.3  # 閥的 O 形環壓在這個倒角上
VENT_HEAD_D, VENT_HEAD_H, VENT_THREAD_L = 17.0, 5.6, 10.0

# 內部，Z 由開口往箭頭
PAD = 2.0  # 蓋子和骨架之間的軟墊
PCB_L, PCB_T = 70.0, 1.6
MAIN_W, MISSION_W = 33.2, 33.0  # 主板與任務板的寬度
MAIN_Y = 3.7  # 主板朝任務板那一面
STACK_GAP = 11.0
RAIL_X, RAIL_Y = 15.5, (0.0, 9.0)
BULKHEAD_T = 2.6
BAT_L = 38.0
MAIN_BAT = (30.0, 36.0, 10.0)  # 寬、長、厚（實測）。放得下約 1000 mAh
REC_BAT = (20.0, 24.0, 6.0)
DISC_FLAT = 37.0  # 兩片水平八角板的對邊
DISC_HOLES = (12.0, 11.2)  # M2 銅柱孔 (±x, ±y)
SENSOR_STANDOFF, GPS_STANDOFF = 5.0, 14.0
GPS_H = 7.5

# 介面件
IF_PLATE = 4.0
CHOP_D = 6.0  # 竹筷直徑，選最粗的地方量（實測）
FIT = 0.3  # 會互相滑動的零件，每側間隙。先印試片再調

DENSITY = 1.27e-3  # PETG，g/mm3
