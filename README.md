# NCKU ISP 通用火箭航電（示範專案）

成大太空推進研究社（NCKU ISP）的火箭航電草稿：量測飛行、把資料記錄在機上、用 LoRa 傳回地面，並判斷火箭飛到哪個階段。

> **這是暫時的示範專案，不會直接照著實作。** 內容都是草案，**沒有做過任何硬體測試，不可用於飛行**。教學文件放在其他專案。

## 系統

```mermaid
flowchart LR
  subgraph AIR["火箭"]
    S["感測器<br>IMU、氣壓計、GPS"] --> M["主板<br>Heltec WiFi LoRa 32 V3"]
    M --> F["microSD<br>完整資料"]
    M --- T["任務板<br>依任務更換"]
    T --- R["回收系統"]
    T --- C["錄影酬載"]
  end
  subgraph GND["地面"]
    H["地面 Heltec V3<br>螢幕、GO / NO-GO 與設定按鈕"] --> K["控制板<br>雲台、面板"]
    K <--> P["筆電<br>顯示、存檔、追箭計算"]
  end
  M -- "LoRa 遙測" --> H
  H -- "LoRa：GO / NO-GO、設定" --> M
```

- **飛行階段**：`BOOT → SELF_TEST → CONFIG → PAD → BOOST → COAST → DESCENT → LANDED`。按 GO 才會從 `CONFIG` 進入 `PAD`，開始偵測起飛。
- **設定用 LoRa；WiFi 平常關閉**，只在地面打開來下載紀錄與管理記憶卡。
- **目標順序**：可靠耐用（包括掉進海裡）→ 便宜好做 → 模組化 → 效能。
- **預設韌體沒有點火或開傘輸出，LoRa 也預設不發射。** 沒有任何指令能直接點火或開傘。

## 文件

| 文件 | 內容 |
|---|---|
| [SAFETY.md](SAFETY.md) | 安全規定、審查清單、回收輸出的保護。**先讀這份** |
| [使用手冊](docs/user-manual.md) | 操作、設定、發射當天檢查表、下載紀錄、故障排除 |
| [製造手冊](docs/build-manual.md) | 採購、電路板、組裝、外殼、硬體測試 |
| [設計決策與待討論](docs/design-decisions.md) | 決定了什麼、還有什麼要討論、LoRa 法規 |
| [介面定義與設計說明](docs/interfaces.md) | 腳位、封包、狀態機、為什麼這樣設計 |
| [怎麼貢獻](CONTRIBUTING.md) | 分支、PR 與審查規則 |

零件表是 [bom.csv](docs/bom.csv)，重量表是 [weight-budget.csv](docs/weight-budget.csv)。

## 資料夾結構

```
temp-avionics-project/
├── firmware/              四塊板子的韌體、共用程式庫與單元測試
├── ground-software/       電腦端：地面站介面、追箭計算、飛行後分析
├── simulation/            產生模擬飛行，沒有硬體也能測試
├── hardware/              電路圖與洞洞板接線（KiCad）
│   ├── p1a-breadboard/    麵包板接線圖
│   └── p1b-perfboard/     六塊洞洞板：主板、感測、GPS、任務、控制、錄影
│       ├── 3dmodels/      零件的 3D 模型，只表示外形
│       ├── ncku_isp.pretty/  零件的腳位圖（footprint）
│       └── exports/       輸出的 PDF、CSV 與 3D 圖，不用裝 KiCad 就能看
├── mechanical/            外殼與支架，用 Python（CadQuery）產生
│   ├── avionics-capsule/  密封航電艙
│   ├── ground-case/       地面站手提箱與面板
│   └── brackets/          雲台天線座、相機支架
├── docs/                  手冊、設計文件、零件表與圖片
└── .github/               自動測試（CI）、issue 與 PR 範本
```

- 程式的細節在各資料夾的 README：[韌體](firmware/README.md)、[地面站程式](ground-software/README.md)、[飛行模擬](simulation/README.md)。
- `hardware/` 的看圖與焊接方法在[製造手冊第 2 節](docs/build-manual.md#2-電路板)，`mechanical/` 的列印與修改方法在[第 5 節](docs/build-manual.md#5-外殼與支架)。
- **`exports/` 裡都是產生出來的檔案，不要直接改。** 要改 KiCad 檔或 `.py`，再重新輸出。`mechanical/` 的 `.step`、`.stl` 可以直接開啟或列印。

## 目前進度（2026-12-29）

| 已用軟體測試 | 還需要人用硬體測試 |
|---|---|
| 四種韌體都能編譯；C++ 單元測試 83 項 | 燒錄、感測器、LoRa 收發與距離、WiFi 下載 |
| 模擬測試 5 項、地面站測試 37 項 | 追箭雲台、錄影與圖傳 |
| 電路圖與接線檢查（ERC、DRC）0 錯誤 | 接線、續航、斷電重啟 |
| 外殼與手提箱干涉檢查 | 列印、防水、強度、重量（估計約 227 g，超過 120 g 目標） |

## 示範時程（2027）

只是範例，用來說明這類專案可以怎麼分階段。時間與預算都是估計。

| 階段 | 內容 | 時間 | 怎樣算通過 |
|---|---|---|---|
| P1a | 麵包板 | 2–3 月 | 連續運作 2 小時不重開機；兩套互傳成功 |
| P1b | 洞洞板、外殼 v1 | 4–5 月 | 續航、搖晃、氣壓變化、斷電重啟測試通過 |
| P1c | 首飛，只當記錄器 | 6–8 月 | 資料完整回收，狀態判斷與事後分析一致 |
| P1d | 訂製 PCB、減重 | 7–9 月 | 通過 P1b 的全部測試 |
| P2–P4 | 追箭天線、錄影、圖傳 | 4–12 月 | 完成地面測試；P1 沒通過前最多投入三成人力 |

預算約 NT$24,000–53,000，含三成預備金，不含發動機、箭體、場地、保險與交通。**不做**第二節空中點火、推進劑與發動機製作。

## 不需要硬體，先試試看

安裝 [Python](https://www.python.org/downloads/) 3.10 以上：

```
cd ground-software
python -m ground_station --replay ../simulation/data/nominal_replay.txt --speed 5
```

會看到一段模擬飛行從 PAD 走到 LANDED，資料存在 `ground-software/logs/`。

授權條款還沒決定，見[待討論](docs/design-decisions.md)。
