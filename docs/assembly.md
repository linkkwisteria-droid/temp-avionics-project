# 組裝與接線教學

照順序做，**每一步都通過再往下**。這份教學還沒有人照著做過，發現寫錯請直接開 PR 修正。

先讀 [SAFETY.md](../SAFETY.md)。這份教學**不包含**開傘或點火電路。

## 需要的工具

烙鐵、焊錫、三用電表、剝線鉗、卡尺、USB-C 傳輸線（要能傳資料，不是只能充電）。

## 開始前

1. 依[採購清單](shopping-list.md)點貨，對照板上印字和[腳位表](../hardware/p1b-perfboard/README.md)。**順序不同就先不要焊。**
2. 印出要做的板子的接線圖。第 3 頁是翻到背面看到的樣子。
3. 先把程式燒進每塊主控，確認 USB 有輸出，再焊到板子上。壞掉的主控焊上去後很難拆。

每塊板子都用同一個流程：

1. 照接線表焊線，**每焊一條就量一次導通**。
2. 焊電阻、電容、二極體。二極體與電解電容有方向。
3. 量 3V3、5V、電池正極各自對 GND，**都不能短路**。
4. 一次加一個模組，通電測試後再加下一個。

## 1. 空中主板與上層板

圖面：[主板](../hardware/p1b-perfboard/exports/p1b-main-wiring.pdf)、[上層板](../hardware/p1b-perfboard/exports/p1b-upper-wiring.pdf)

| 步驟 | 做法 | 怎樣算通過 |
|---|---|---|
| 1 | 只裝 XIAO，燒 `simulated` 版 | USB 出現 `TLM,1,...`，狀態走到 LANDED |
| 2 | 改燒 `flight` 版，加 IMU | 沒有感測器錯誤；直立時加速度約 1 g |
| 3 | 加 BMP280 | 拿高約 1 m，高度跟著增加 |
| 4 | 加 microSD，插卡 | 出現 `# logging to /FLT0001.CSV` |
| 5 | 接上層板的六條線 | 面板 LED 慢閃 |
| 6 | 到戶外測 GPS | 幾分鐘內有定位 |
| 7 | 接電池。**先量極性再接** | 拔掉 USB 仍在運作，電壓讀數和電表相近 |

上層板 LED 快閃代表沒有在記錄。

## 2. 地面 LoRa 板

圖面：[接線圖](../hardware/p1b-perfboard/exports/p1b-ground-wiring.pdf)

燒 `ground` 韌體後，USB 會出現 `# lora disabled`。這是正常的：Q08 有結論前，LoRa 預設不啟動。

J5 用三條線接到控制板的 J7，**1 對 1、2 對 2、3 對 3**：5 V、GND、資料。

## 3. 地面控制板

圖面：[接線圖](../hardware/p1b-perfboard/exports/p1b-control-wiring.pdf)

| 接頭 | 接什麼 | 注意 |
|---|---|---|
| J1 | 搖桿：GND、3V3、X、Y | **不可接 5 V** |
| J2 | OLED：GND、VCC、SCL、SDA | 有些模組 GND 與 VCC 相反 |
| J3 | 按鈕 AUTO、HOLD、HOME、MARK、ACK、GND | 五顆按鈕的另一端都接 GND |
| J4 | LED LINK、TRACK、ALARM、GND | 長腳接訊號，板上已有電阻 |
| J5 | 雲台：5 V、GND、左右、上下 | 見下一節 |
| J6 | 外部 5 V、GND | 至少 2 A |
| J7 | 地面 LoRa 板 | |
| JP1 | 跳線帽 | **接電腦時要拔掉** |

測試順序：只接 USB → 接 OLED → 接按鈕與 LED → 接搖桿 → 最後才接舵機。

OLED 顯示 `NO DATA` 代表控制板正常，只是還沒收到遙測。

## 4. 雲台

1. **先不要裝上天線與舵盤**，只接舵機。
2. 接上 J6 的 5 V，再開控制板。
3. 按 HOME，舵機會轉到「正前方、水平」。
4. 這時才把舵盤和雲台鎖上，讓雲台朝正前方、水平。
5. 慢慢推搖桿到四個方向的底，**聽到舵機卡住的聲音就立刻斷電**，並縮小 `firmware/control/src/main.cpp` 的 `kPanConfig`、`kTiltConfig` 範圍。
6. 方向相反時，把設定裡的 `1.0f` 改成 `-1.0f`，或反過來。

SG90 與 MG90S 的脈寬範圍每顆都不同，一定要實測。

## 5. 錄影酬載

圖面：[接線圖](../hardware/p1b-perfboard/exports/p1b-camera-wiring.pdf)

1. 裝上相機板與天線，插 microSD。
2. 燒 `camera` 韌體。狀態燈**慢閃是正在錄影，快閃是有問題**。
3. 錄 1 分鐘後斷電，在電腦用 VLC 開啟 `VID0001_000.MJPEG`。
4. 最後接電池。**先量極性。**

電池必須和航電分開。

## 6. 手提箱

面板與支架都還沒加工過，先照 [ground-case](../mechanical/ground-case/README.md) 的步驟量尺寸。

## 做完之後

用[硬體測試表](hardware-tests.md)逐項測試，並把結果放進[測試紀錄](test-log/README.md)。
