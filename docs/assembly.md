# 組裝與接線教學

照順序做，**每一步都通過再往下**。這份教學還沒有人照著做過，發現寫錯請直接開 PR 修正。

先讀 [SAFETY.md](../SAFETY.md)。任務板的測試另見[任務板介面](recovery-interface.md)。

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

## 1. 空中航電

圖面：[主板](../hardware/p1b-perfboard/exports/p1b-main-wiring.pdf)、[感測板](../hardware/p1b-perfboard/exports/p1b-sensor-wiring.pdf)、[GPS 板](../hardware/p1b-perfboard/exports/p1b-gps-wiring.pdf)、[任務板](../hardware/p1b-perfboard/exports/p1b-mission-wiring.pdf)

這是最終版，**模組直接焊死，不用排母**。只有任務板可以拔。焊死後很難拆，所以順序是「先測、再焊」。

**八角板怎麼做**：把洞洞板裁成對邊 44 mm 的正八角形，每邊約 18.2 mm。先鋸成 44 × 44 mm 的正方形，再把四個角各切掉一塊直角邊約 12.9 mm 的三角形。[感測板](../hardware/p1b-perfboard/exports/p1b-sensor-wiring.pdf)與 [GPS 板](../hardware/p1b-perfboard/exports/p1b-gps-wiring.pdf)的接線圖是實際大小的 3 倍，縮印成 33.3% 就能當紙型，印完先量對邊是不是 44 mm。先鑽四個 M2 孔，再鋸外形，最後用銼刀修邊。戴護目鏡與口罩，玻璃纖維粉塵不要吸入。

| 步驟 | 做法 | 怎樣算通過 |
|---|---|---|
| 1 | 用 USB 燒 `simulated` 版到 Heltec（還沒焊） | USB 出現 `TLM,1,...`，狀態走到 LANDED，螢幕有畫面 |
| 2 | 主板焊好線與電阻，J4 的線先插上 Heltec 電池座，再把 **Heltec 墊高 5 mm 焊在背面** | 3V3、5V 對 GND 都沒有短路 |
| 3 | 焊 microSD，插卡 | 焊好後 3V3 對 GND 沒有短路 |
| 4 | 感測板焊 IMU 與 BMP280，**用夾線暫時**接到主板，改燒 `flight` 版 | 直立時 `az_g` 約 +1 g，負的代表板子裝反；拿高約 1 m，高度跟著增加 |
| 5 | 看 USB 輸出 | 出現 `# logging to /FLT0001.CSV` |
| 6 | 焊 GPS 板，用夾線接到感測板 | 戶外幾分鐘內有定位 |
| 7 | U6 換好 10k 電阻，焊上，接電源供應器測試 | 充電電流約 0.12 A，輸出極性正確 |
| 8 | 接兩顆電池。**先量極性再接，Heltec 電池座那端也要量** | 拔掉 USB 仍在運作，電壓讀數和電表相近 |
| 9 | 整組一起測 30 分鐘都正常 | **這時才把夾線換成單芯線焊死** |

LED 快閃代表沒有在記錄。

> **密封艙版的組裝步驟還沒寫。** 新的[密封航電艙](../mechanical/avionics-capsule/README.md)需要較窄的電路板，在重畫完成前，先不要焊正式的板子。下面是舊航電架的步驟。

**組裝順序**（舊航電架見 [p1b-enclosure](../mechanical/p1b-enclosure/README.md)）：主板與任務板夾住左右側軌鎖好 → 裝小電池托盤 → 主電池墊泡棉、用束帶固定在主板前方 → 裝尾端板與頭端板 → 用 6 mm 銅柱裝感測板 → 用 15 mm 銅柱裝 GPS 板。

**LoRa 天線線**：IPEX 座在 Heltec 的 USB 端附近，壓上後線往箭尾接到尾端板的 SMA 座。不要用力拉，IPEX 插拔次數有限。用一小點膠或膠帶固定，轉彎半徑不要小於 5 mm。天線從箭尾端朝下裝。

## 2. 地面 LoRa 板

**不用焊電路板。** 用另一塊 Heltec V3，燒 `ground` 韌體。螢幕會亮，USB 會出現 `# lora disabled`。這是正常的：Q08 有結論前，LoRa 預設不啟動。

用三條線接到控制板的 J7：1 接 **5V**、2 接 **GND**、3 接 **GPIO47**。只有這塊 Heltec 接 USB 到筆電，也能單獨當簡易地面站。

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
| J7 | 地面 Heltec：5V、GND、GPIO47 | |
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
4. 拔掉 USB，把 J1 接到任務板的 J17。**1 腳對 1 腳，先量極性。**
5. 航電接 USB，輸入 `PAYLOAD ON`。相機應該開機，螢幕顯示相機狀態；`PAYLOAD OFF` 會關掉。

酬載沒有自己的電池。**酬載插著 USB 時，J1 一定要拔掉**，否則會倒灌到主電池。

## 6. 手提箱

面板與支架都還沒加工過，先照 [ground-case](../mechanical/ground-case/README.md) 的步驟量尺寸。

## 做完之後

用[硬體測試表](hardware-tests.md)逐項測試，並把結果放進[測試紀錄](test-log/README.md)。
