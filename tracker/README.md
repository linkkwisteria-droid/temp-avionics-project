# 自動追箭天線（P2）

**狀態：程式與模擬測試有草稿，還沒有做過實體雲台。**

| 部分 | 位置 |
|---|---|
| 角度計算（筆電） | [`ground-software/ground_station/tracking.py`](../ground-software/ground_station/tracking.py) |
| 舵機與模式（控制板） | [`firmware/control/`](../firmware/control/) |
| 天線轉接板 | [`mechanical/brackets/`](../mechanical/brackets/README.md) |
| 設計說明 | [地面站設計](../docs/design/ground.md) |

用雙軸舵機雲台與兩顆 MG90S。模擬測試的誤差小於**假設**的 30° 半波束寬；天線還沒選，實際波束寬待決。

**範圍**：用 GPS 與氣壓高度計算方位、仰角，帶動雙軸機構對準火箭。

**開始條件**
- 模擬部分：5 月起，可先用模擬軌跡開發，不必等首飛。
- 機構實作：8–11 月，要有學長姐帶。
- P1 未通過前，P2–P4 合計最多投入三成人力；P1 落後時暫停。

**通過條件**：模擬追蹤誤差小於天線半波束寬；失去訊號時停在預測位置，並可切回手動。

**不在範圍**：傳送任何指令給火箭。
