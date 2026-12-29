# P1b 洞洞板（草稿）

六塊雙面洞洞板的原理圖、擺放與接線（空中四塊 rev 0.6，配合[密封航電艙](../../mechanical/avionics-capsule/README.md)；控制板 rev 0.3，酬載板 rev 0.5）。**主板的回收電源與任務板屬於點火相關電路，只准接 LED、燈泡或沒有負載的伺服馬達。全部尚未經實機驗證，通過 P1b 測試與審查前不可上箭。**

| 板子 | 內容 | 原理圖 | 接線圖 | 接線表 |
|---|---|---|---|---|
| 1 空中主板 | Heltec V3（背面）、microSD、回收電池充電、LED、蜂鳴器 | [PDF](exports/p1b-main-schematic.pdf) | [PDF](exports/p1b-main-wiring.pdf) | [CSV](exports/p1b-main-wiring.csv) |
| 2 通用任務板 | 偵測輸入、NMOS、伺服馬達、酬載電源與 UART。插在主板上，可更換。見[說明](../../docs/recovery-interface.md) | [PDF](exports/p1b-mission-schematic.pdf) | [PDF](exports/p1b-mission-wiring.pdf) | [CSV](exports/p1b-mission-wiring.csv) |
| 3 水平感測板 | IMU（晶片在正中央）。正八角形，對邊 37 mm | [PDF](exports/p1b-sensor-schematic.pdf) | [PDF](exports/p1b-sensor-wiring.pdf) | [CSV](exports/p1b-sensor-wiring.csv) |
| 4 水平 GPS 板 | BN-220（天線朝箭頭，在正中央）；背面是氣壓計與選配磁力計。正八角形，對邊 37 mm | [PDF](exports/p1b-gps-schematic.pdf) | [PDF](exports/p1b-gps-wiring.pdf) | [CSV](exports/p1b-gps-wiring.csv) |
| 5 地面控制板 | ESP32-S3-DevKitC-1U、搖桿、按鈕、OLED、舵機、蜂鳴器 | [PDF](exports/p1b-control-schematic.pdf) | [PDF](exports/p1b-control-wiring.pdf) | [CSV](exports/p1b-control-wiring.csv) |
| 6 錄影酬載板 | XIAO ESP32S3 Sense、從任務板供電、狀態燈 | [PDF](exports/p1b-camera-schematic.pdf) | [PDF](exports/p1b-camera-wiring.pdf) | [CSV](exports/p1b-camera-wiring.csv) |

**地面 LoRa 板不用做**：直接用一塊 Heltec V3，接三條線到控制板。

## 3D 檢視

用 KiCad 開 `.kicad_pcb`，按 `Alt+3`。

| 主板（正面，朝任務板） | 主板（背面，朝箭身） | 任務板 |
|---|---|---|
| ![主板正面](exports/p1b-main-3d.png) | ![主板背面](exports/p1b-main-3d-back.png) | ![任務板](exports/p1b-mission-3d.png) |

Heltec 在**背面**，它的 USB 朝板邊，沒有東西擋住。正面的 USB 頭是充電模組 U6 自帶的，**用不到**，充電一律插 Heltec 的 USB。

| 感測板 | GPS 板 | 錄影酬載板 |
|---|---|---|
| ![感測板](exports/p1b-sensor-3d.png) | ![GPS 板](exports/p1b-gps-3d.png) | ![錄影酬載板](exports/p1b-camera-3d.png) |

![控制板](exports/p1b-control-3d.png)

模型由 [3dmodels/make_models.py](3dmodels/make_models.py) 產生，只表示外形與高度，**不是原廠檔案**。白色圓圈是洞洞板上沒用到的孔。

## 怎麼看接線圖

- 主板與任務板是 **33.2 × 70 mm、13 × 24 孔**，用 5 × 7 cm 的板子裁窄。感測板與 GPS 板是對邊 37 mm 的正八角形。控制板 7 × 9 cm，酬載板 4 × 6 cm。
- **主板最外側兩欄（A、M）不可焊任何東西**，那裡要插進側軌。
-孔距都是 2.54 mm，雙面。孔位用「欄字母 + 列數字」表示，例如 `G3`。
- PDF 第 1 頁是兩面合併，第 2 頁只有正面，第 3 頁是**翻到背面時看到的樣子**（文字會左右相反）。
- 紅線走正面，藍線走背面。粗線是電源與地。線要用**有絕緣皮的細線**（例如 AWG30），因為線會經過沒用到的孔。
- 接線表同一列的孔都接在一起。`via` 表示線從這個孔穿到另一面。

## 模組與尺寸

| 代號 | 模組 | 尺寸 mm | 腳位順序（正面，左到右） | 尺寸來源 |
|---|---|---|---|---|
| U1（主板） | Heltec WiFi LoRa 32 V3 | 50.2 × 25.5 × 10.2 | 兩排各 18 支，排距 22.86。依板上印的 GPIO 編號 | [Heltec](https://heltec.org/project/wifi-lora-32-v3/) |
| U2 | LSM6DSO32（Adafruit 4692） | 25.4 × 17.8 | VIN、3Vo、GND、SCL、SDA、DO、CS、I1、I2 | [Adafruit](https://www.adafruit.com/product/4692) |
| U3（GPS 板背面） | GY-BMP280-3.3 | 約 15 × 11.5 | VCC、GND、SCL、SDA、CSB、SDO | **待驗證** |
| U4 | BN-220 | 22 × 20 × 6，5.3 g | GND、TX、RX、VCC | 賣家資料，**待驗證** |
| U5 | microSD 3.3 V 小模組 | 約 18 × 18 | 3V3、CS、MOSI、SCK、MISO、GND | **待驗證** |
| U6 | TP4056 含保護 | 約 28 × 17 | IN+、IN−；OUT+、B+、B−、OUT− | **待驗證** |
| U7 | 磁力計（選配，GPS 板背面） | 13.5 × 11 以內 | VCC、GND、SCL、SDA、DRDY | 各賣家不同，**待驗證** |
| U8 | Pololu U3V16F5 | 13.1 × 8.1 | VOUT、GND、VIN | [Pololu](https://www.pololu.com/product/4941)；順序**待驗證** |
| Q2 | AO3400A 加 SOT-23 轉接板 | – | G、S、D | [AOS](https://www.aosmd.com/res/datasheets/AO3400A.pdf)；轉接板順序**待驗證** |
| Q3 | AO3401A 加 SOT-23 轉接板 | – | G、S、D | [AOS](https://aosmd.com/sites/default/files/res/data_sheets/AO3401A.pdf)。**和 Q2 外觀一樣，不可裝反** |
| U1（控制板） | ESP32-S3-DevKitC-1U-N8R8 | 腳位兩排，每排 22 支 | 依板上印的 GPIO 編號 | [Espressif](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/index.html)；排距**收到後要量** |
| U1（酬載板） | XIAO ESP32S3 Sense | 21 × 17.8 | 和 XIAO ESP32S3 相同 | [Seeed](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/) |

要買什麼、去哪裡買，見[採購清單](../../docs/shopping-list.md)。

**收到模組後，先對照板上印字，再焊排針。** 不同賣家的腳位順序可能不同，尤其是 U3：商品照片的正面沒有印字，左右放反會把電源接錯。

### 為什麼不選其他常見零件

- **SX1278（Ra-01、Ra-02）**：433 MHz，和目前規劃的 920–925 MHz 不同。
- **MPU6500、QMI8658、GY-87、BMX055、BNO055**：加速度最大只到 ±16 g，低於 D05 的 ±32 g，可拿來練習。
- **NEO-6M**：不是 D06 列的 M8N 或 M10。
- **NEO-M8N 含 SMA 的板子**：長約 49 mm，水平放不進 50 mm 箭身。
- **IRLZ44N**：3.3 V 閘極沒有規格保證，也太大。

## 地面控制板的電源

- 平常由電腦 USB 供電給主控，**舵機電源另外從 J6 輸入 5 V、至少 2 A**。
- **JP1 跳線帽只在不接電腦時插上**，讓 J6 也供電給主控與 LoRa 板。
- 搖桿的 VCC 接 3V3。接 5 V 會超過主控輸入腳的上限。
- J7 接地面 Heltec：1 接 5V、2 接 GND、3 接 GPIO47。

## 上箭用的組裝方式

```
箭頭 ↑   GPS 板（水平，天線朝上；背面是氣壓計與選配磁力計）
         感測板（水平，IMU 在正中央）
         ═ 主電池與回收小電池（直放）
 Heltec→ │ 主板 ││ 任務板 │ ← 臥式接頭，插頭朝箭尾
箭尾 ↓   艙蓋：所有的線從這裡出去，開蓋就看到 USB 與 microSD
```

1. 模組**直接焊死**。只有任務板用排針排母，再用四支 11 mm M2 銅柱鎖住，因為只靠排針會震鬆。
2. 主板與任務板面對面，相距 11 mm。**Heltec 與電阻焊在主板背面**（圖上文字左右相反的零件），也就是朝艙壁的外側。
3. **Heltec 底面有電池座，要墊高 5 mm** 再焊排針。先把 J4 的線插上電池座，並鎖好箭尾端的 M2 螺絲，焊好後就碰不到了。
4. 兩板之間的零件不可高於 9.5 mm。任務板外側最高約 7.6 mm，**越靠板邊要越低**，邊緣約 4 mm。
5. **Heltec 電池座的極性，通電前用電表量。** 接錯會燒板子。
6. 主板 USB 與 microSD 開口朝箭尾，J3 朝箭頭。感測板的 J6 和主板 J3、GPS 板的 J9 和感測板 J7，都是 1 腳對 1 腳。
7. IMU 模組的中心要對準板子中心。元件面朝箭頭。
8. **C5、F1 要躺平**，不躺平會頂到艙壁。
9. J11 第 7 孔堵住、J12 第 7 腳剪掉，防止任務板插反。
10. U6 的電流設定電阻先換成 10k 再焊。
11. J14（伺服）與 J16（偵測）是焊線，線端自己加公母對接的接頭，拆蓋子時從那裡分開。
12. BN-220 用泡棉膠貼在 GPS 板正面。貼之前，背面模組穿過來的焊點要剪平並貼絕緣膠帶。
13. 測試通過後塗三防漆，避開氣壓計的孔、microSD 與接頭。

## 怎麼減少互相干擾

磁力計怕電流與磁鐵，GPS 怕被遮住與雜訊，LoRa 天線怕旁邊有金屬。做法是**拉開距離**：GPS 與磁力計在最上面，LoRa 天線貼在下半段的艙壁。艙變短，所以距離比舊版近。

| 兩者 | 模型上的距離 | 建議 | |
|---|---|---|---|
| GPS 天線 ↔ LoRa 天線（貼在艙內） | 約 7 cm | 10 cm | **不足**，要實測定位數量 |
| 磁力計 ↔ LoRa 天線 | 約 6 cm | 5 cm | 符合 |
| 磁力計 ↔ 蜂鳴器（有磁鐵） | 約 7 cm | 5 cm | 符合 |
| 磁力計 ↔ 主電池 | 約 2 cm | 5 cm | **不足** |
| 磁力計 ↔ GPS 模組 | 不到 1 cm | 3 cm | **不足**，但這是固定的影響，可以校正 |

- 電池、伺服馬達、電磁鐵的正負線**絞在一起走**，磁場會互相抵消。不要從磁力計旁邊經過。
- 固定不變的磁鐵與鐵件可以用校正消除，**隨時變動的電流不行**。要整組裝好、裝進箭身後再校正。
- 磁力計旁用黃銅柱與尼龍螺絲，不用鋼螺絲。
- 想再拉遠，可加長 GPS 板的銅柱，艙也要跟著加長。
- 沒辦法做到完全不干擾。**磁力計只做記錄，不用來判斷飛行或開傘**；不需要方位的任務就不要裝。

## 焊接順序

1. 先焊線與背面的電阻、電容，再焊模組。
2. 每接完一條線，用電表量是否導通，並確認 3V3 與 GND 沒有短路。
3. 先不裝模組，確認 J1 到 BAT+ 的極性。
4. 一次加一個模組，用 I2C 掃描確認位址。IMU 預期 `0x6A`，BMP280 是 `0x76` 或 `0x77`。

## 已知風險

- microSD 和任務板共用 SPI，LoRa 則是獨立的。部分記憶卡會占住 MISO，任務板要用 SPI 時一定要實測。
- 酬載和航電共用主電池。酬載短路時主控會不會重開機，要實測。
- 主板走線很密（約 200 段），新手容易接錯。每條線焊完就量導通。
- 天線旁邊有電池與充電板，LoRa 與 GPS 的效果要實測。
- 5 × 7 cm 板的孔數（18 × 24）與邊距依常見規格假設，收到後先量，再裁切與鑽孔。
- LoRa 在 Q08 有結論前不發射。

## 修改

用 KiCad 10 開 `.kicad_pro`。改完要跑 ERC 與 DRC（含原理圖一致性），都是 0 才重新匯出到 `exports/`。
