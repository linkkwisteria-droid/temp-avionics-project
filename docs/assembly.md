# 組裝與接線教學

照順序做，**每一步都通過再往下**。這份教學還沒有人照著做過，發現寫錯請直接開 PR 修正。

先讀 [SAFETY.md](../SAFETY.md)。回收板的測試另見[回收介面](recovery-interface.md)。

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

圖面：[主板](../hardware/p1b-perfboard/exports/p1b-main-wiring.pdf)、[感測板](../hardware/p1b-perfboard/exports/p1b-sensor-wiring.pdf)、[GPS 板](../hardware/p1b-perfboard/exports/p1b-gps-wiring.pdf)、[回收板](../hardware/p1b-perfboard/exports/p1b-recovery-wiring.pdf)

這是最終版，**模組直接焊死，不用排母**。只有回收板可以拔。焊死後很難拆，所以順序是「先測、再焊」。

**圓板怎麼做**：把洞洞板裁成直徑 48 mm 的圓。[感測板](../hardware/p1b-perfboard/exports/p1b-sensor-wiring.pdf)與 [GPS 板](../hardware/p1b-perfboard/exports/p1b-gps-wiring.pdf)的接線圖是實際大小的 3 倍，縮印成 33.3% 就能當紙型，印完先量直徑是不是 48 mm。先鑽四個 M2 孔，再裁外形，最後用銼刀慢慢修到能放進箭身。戴護目鏡與口罩，玻璃纖維粉塵不要吸入。

| 步驟 | 做法 | 怎樣算通過 |
|---|---|---|
| 1 | 用 USB 燒 `simulated` 版到 XIAO（還沒焊） | USB 出現 `TLM,1,...`，狀態走到 LANDED |
| 2 | 主板焊好線與電阻，**XIAO 焊在背面** | 3V3、5V 對 GND 都沒有短路 |
| 3 | 焊 microSD，插卡 | 焊好後 3V3 對 GND 沒有短路 |
| 4 | 感測板焊 IMU 與 BMP280，**用夾線暫時**接到主板，改燒 `flight` 版 | 直立時 `az_g` 約 +1 g，負的代表板子裝反；拿高約 1 m，高度跟著增加 |
| 5 | 看 USB 輸出 | 出現 `# logging to /FLT0001.CSV` |
| 6 | 焊 GPS 板，用夾線接到感測板 | 戶外幾分鐘內有定位 |
| 7 | U6 換好 10k 電阻，焊上，接電源供應器測試 | 充電電流約 0.12 A，輸出極性正確 |
| 8 | 接兩顆電池。**先量極性再接** | 拔掉 USB 仍在運作，電壓讀數和電表相近 |
| 9 | 整組一起測 30 分鐘都正常 | **這時才把夾線換成單芯線焊死** |

LED 快閃代表沒有在記錄。

**組裝順序**（航電架見 [p1b-enclosure](../mechanical/p1b-enclosure/README.md)）：主板與回收板夾住左右側軌鎖好 → 裝電池托盤 → 裝尾端板與頭端板 → 用 6 mm 銅柱裝感測板 → 用 15 mm 銅柱裝 GPS 板。

**LoRa 天線線**：把 IPEX 插頭轉到線朝箭尾的方向再壓上，線平貼在模組上方，往下接到尾端板中央的 SMA 座。用一小點膠或膠帶固定，轉彎半徑不要小於 5 mm。天線從箭尾端朝下裝。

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
