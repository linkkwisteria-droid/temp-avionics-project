# NCKU ISP 通用火箭航電

成大太空推進研究社（NCKU ISP）航電組的開源專案。目標是做出一套能用在不同火箭與籌載上的航電：量測飛行資料、記錄在機上、用 LoRa 傳回地面，並判斷飛行階段。

## 目前狀態

**階段 P0（準備中）。還沒有任何硬體測試，不可用於飛行。**

| 項目 | 狀態 |
|---|---|
| 遙測封包、CRC、狀態機 | 草案，有單元測試 |
| 空中韌體 | 只送模擬資料，還沒接感測器 |
| 地面韌體 | 收 LoRa、從 USB 印出，還沒在實機測試 |
| 電腦端程式 | 可顯示、存檔、重播 |
| 開傘介面 | **沒有**。須先決定腳位並通過安全審查 |
| 電路 | 有 P1a 麵包板接線圖（暫定），還沒接過實物 |
| 外殼 | 還沒開始 |

LoRa **預設不發射**，因為台灣的頻段與功率規定還沒查證（Q08）。

## 新手從哪開始

1. 讀 [SAFETY.md](SAFETY.md)。
2. 讀 [CONTRIBUTING.md](CONTRIBUTING.md)，學會怎麼交出第一個修改。
3. 照 [docs/onboarding/](docs/onboarding/README.md) 上四堂課。
4. 從 [docs/first-issues.md](docs/first-issues.md) 找標有 `good-first-issue` 的工作。

### 不需要硬體，先玩玩看

安裝 [Python](https://www.python.org/downloads/) 3.10 以上，在專案資料夾開終端機：

```
cd ground-software
python -m ground_station --replay ../simulation/data/nominal_replay.txt --speed 5
```

會看到一段模擬飛行從 PAD 走到 LANDED，資料存在 `ground-software/logs/`。

## 資料夾

| 位置 | 內容 |
|---|---|
| [docs/](docs/) | 計畫、決策、介面、材料、測試紀錄、訓練課 |
| [firmware/](firmware/README.md) | 空中與地面韌體、共用程式、單元測試 |
| [ground-software/](ground-software/README.md) | 電腦端程式（Python） |
| [simulation/](simulation/README.md) | 模擬飛行資料 |
| [hardware/](hardware/README.md)、[mechanical/](mechanical/README.md) | 電路與外殼 |
| [tracker/](tracker/README.md)、[camera/](camera/README.md)、[video-link/](video-link/README.md) | 之後的階段，目前只有範圍說明 |

## 重要文件

- [年度計畫](docs/annual-plan.md)：做什麼、何時做、怎樣算通過
- [設計決策](docs/design-decisions.md)：決定了什麼、還有什麼沒決定
- [介面定義](docs/interfaces.md)：腳位、封包、狀態機

## 授權

社團還沒決定授權條款（見 first-issues 的 I-12）。
