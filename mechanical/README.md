# 外殼

放 CAD 原始檔與輸出檔（STEP、STL）。

| 位置 | 內容 | 狀態 |
|---|---|---|
| [p1b-enclosure/](p1b-enclosure/README.md) | P1b 航電架：左右側軌夾住主板與任務板、頭端兩片水平八角板，用箭身當外筒 | 草稿，尚未列印 |
| [ground-case/](ground-case/README.md) | 地面站手提箱排列與面板 | 草稿，尚未加工 |
| [brackets/](brackets/README.md) | 雲台天線轉接板、錄影酬載支架 | 草稿，尚未列印 |

**已知條件**
- 箭身內徑 50 mm，內部板子直徑 40 mm，外殼每側約剩 5 mm。
- 目標是防潑水，使用平面墊片；氣壓計要有 ePTFE 透氣膜（D13）。完全密封會量不到高度。
- 固定孔位與一個對外接頭（D15，暫定）。
- GPS 與 LoRa 天線附近不可用碳纖維或金屬。
- 蓋起來後要能看到 LED、聽到蜂鳴器（D16）。

**還缺的資料**：航電艙可用長度（Q06）、線材出口位置（Q04）。

每次改版都要秤重並更新 [weight-budget.csv](../docs/weight-budget.csv)。估計總重 111 g，目標 120 g，餘裕很小。
