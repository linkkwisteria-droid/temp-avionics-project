# 外殼

放 CAD 原始檔與輸出檔（STEP、STL）。

| 位置 | 內容 | 狀態 |
|---|---|---|
| [avionics-capsule/](avionics-capsule/README.md) | **密封航電艙**，兩端有標準螺絲孔，可換竹筷座、串接卡榫等介面件 | 草稿，尚未列印 |
| [p1b-enclosure/](p1b-enclosure/README.md) | P1b 航電架：左右側軌夾住主板與任務板、頭端兩片水平八角板，用箭身當外筒 | **已被密封艙取代，不要列印** |
| [ground-case/](ground-case/README.md) | 地面站手提箱排列與面板 | 草稿，尚未加工 |
| [brackets/](brackets/README.md) | 雲台天線轉接板、錄影酬載支架 | 草稿，尚未列印 |

**已知條件**
- 箭身是紙管，內徑 50 mm，內壁粗糙，鑽洞後內側有突起。
- 目標是水深 3 m、15 分鐘不進水（D13 只要求防潑水，改版建議見[設計決策](../docs/design-decisions.md)）；氣壓計要有 ePTFE 透氣膜。完全密封會量不到高度。
- 固定孔位與一個對外接頭（D15，暫定）。
- GPS 與 LoRa 天線附近不可用碳纖維或金屬。
- 蓋起來後要能看到 LED、聽到蜂鳴器（D16）。

**還缺的資料**：航電艙可用長度（Q06）、線材出口位置（Q04）。

每次改版都要秤重並更新 [weight-budget.csv](../docs/weight-budget.csv)。加上密封艙估計約 227 g，已超過 120 g 目標。
