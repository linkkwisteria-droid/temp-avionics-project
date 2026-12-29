# P1b 洞洞板（草稿）

七塊雙面洞洞板的原理圖、擺放與接線。空中四塊是 rev 0.4，其他是 rev 0.3。**主板的回收電源與回收板屬於點火相關電路，只准接 LED、燈泡或沒有負載的伺服馬達。全部尚未經實機驗證，通過 P1b 測試與審查前不可上箭。**

| 板子 | 內容 | 原理圖 | 接線圖 | 接線表 |
|---|---|---|---|---|
| 1 空中主板 | 主控與 LoRa（背面）、microSD、兩顆電池與充電、LED、蜂鳴器 | [PDF](exports/p1b-main-schematic.pdf) | [PDF](exports/p1b-main-wiring.pdf) | [CSV](exports/p1b-main-wiring.csv) |
| 2 通用回收板 | 偵測輸入、NMOS、伺服馬達。插在主板上，可更換。見[說明](../../docs/recovery-interface.md) | [PDF](exports/p1b-recovery-schematic.pdf) | [PDF](exports/p1b-recovery-wiring.pdf) | [CSV](exports/p1b-recovery-wiring.csv) |
| 3 水平感測板 | IMU（晶片在正中央）、氣壓計、選配磁力計。直徑 48 mm | [PDF](exports/p1b-sensor-schematic.pdf) | [PDF](exports/p1b-sensor-wiring.pdf) | [CSV](exports/p1b-sensor-wiring.csv) |
| 4 水平 GPS 板 | BN-220，天線朝箭頭。直徑 48 mm | [PDF](exports/p1b-gps-schematic.pdf) | [PDF](exports/p1b-gps-wiring.pdf) | [CSV](exports/p1b-gps-wiring.csv) |
| 5 地面 LoRa 板 | 主控與 LoRa、LED、蜂鳴器，由 J5 把資料送給控制板 | [PDF](exports/p1b-ground-schematic.pdf) | [PDF](exports/p1b-ground-wiring.pdf) | [CSV](exports/p1b-ground-wiring.csv) |
| 6 地面控制板 | ESP32-S3-DevKitC-1U、搖桿、按鈕、OLED、舵機、蜂鳴器 | [PDF](exports/p1b-control-schematic.pdf) | [PDF](exports/p1b-control-wiring.pdf) | [CSV](exports/p1b-control-wiring.csv) |
| 7 錄影酬載板 | XIAO ESP32S3 Sense、電池輸入、狀態燈 | [PDF](exports/p1b-camera-schematic.pdf) | [PDF](exports/p1b-camera-wiring.pdf) | [CSV](exports/p1b-camera-wiring.csv) |

## 3D 檢視

用 KiCad 開 `.kicad_pcb`，按 `Alt+3`。

| 主板（正面，朝回收板） | 主板（背面，朝箭身） | 回收板 |
|---|---|---|
| ![主板正面](exports/p1b-main-3d.png) | ![主板背面](exports/p1b-main-3d-back.png) | ![回收板](exports/p1b-recovery-3d.png) |

主控（XIAO）在**背面**，它的 USB 朝板邊，沒有東西擋住。正面蜂鳴器旁邊的 USB 頭是充電模組 U6 自帶的，**用不到**，充電一律插 XIAO 的 USB。

| 感測板 | GPS 板 | 地面 LoRa 板 |
|---|---|---|
| ![感測板](exports/p1b-sensor-3d.png) | ![GPS 板](exports/p1b-gps-3d.png) | ![地面 LoRa 板](exports/p1b-ground-3d.png) |

| 地面控制板 | 錄影酬載板 |
|---|---|
| ![控制板](exports/p1b-control-3d.png) | ![錄影酬載板](exports/p1b-camera-3d.png) |

模型由 [3dmodels/make_models.py](3dmodels/make_models.py) 產生，只表示外形與高度，**不是原廠檔案**。白色圓圈是洞洞板上沒用到的孔。

## 怎麼看接線圖

- 控制板是 **7 × 9 cm**，感測板與 GPS 板是裁成直徑 48 mm 的圓板，其他都是 4 × 6 cm、14 × 20 孔。孔距都是 2.54 mm，雙面。孔位用「欄字母 + 列數字」表示，例如 `G3`。
- PDF 第 1 頁是兩面合併，第 2 頁只有正面，第 3 頁是**翻到背面時看到的樣子**（文字會左右相反）。
- 紅線走正面，藍線走背面。粗線是電源與地。線要用**有絕緣皮的細線**（例如 AWG30），因為線會經過沒用到的孔。
- 接線表同一列的孔都接在一起。`via` 表示線從這個孔穿到另一面。

## 模組與尺寸

| 代號 | 模組 | 尺寸 mm | 腳位順序（正面，左到右） | 尺寸來源 |
|---|---|---|---|---|
| U1 | XIAO ESP32S3 Plus + Wio-SX1262（B2B 版） | 21 × 17.8 | 左 D0–D6，右 5V、GND、3V3、D10–D7（USB 朝上）；D16–D19 與 BAT 在背面 | [Seeed](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/) |
| U2 | LSM6DSO32（Adafruit 4692） | 25.4 × 17.8 | VIN、3Vo、GND、SCL、SDA、DO、CS、I1、I2 | [Adafruit](https://www.adafruit.com/product/4692) |
| U3 | GY-BMP280-3.3 | 約 15 × 11.5 | VCC、GND、SCL、SDA、CSB、SDO | **待驗證** |
| U4 | BN-220 | 22 × 20 × 6，5.3 g | GND、TX、RX、VCC | 賣家資料，**待驗證** |
| U5 | microSD 3.3 V 小模組 | 約 18 × 18 | 3V3、CS、MOSI、SCK、MISO、GND | **待驗證** |
| U6 | TP4056 含保護 | 約 28 × 17 | IN+、IN−；OUT+、B+、B−、OUT− | **待驗證** |
| U7 | 磁力計（選配） | 13.5 × 13.5 以內 | VCC、GND、SCL、SDA、DRDY | 各賣家不同，**待驗證** |
| U8 | Pololu U3V16F5 | 13.1 × 8.1 | VOUT、GND、VIN | [Pololu](https://www.pololu.com/product/4941)；順序**待驗證** |
| Q2 | AO3400A 加 SOT-23 轉接板 | – | G、S、D | [AOS](https://www.aosmd.com/res/datasheets/AO3400A.pdf)；轉接板順序**待驗證** |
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
- J7 接 LoRa 板的 J5：1 是 5 V、2 是 GND、3 是資料。

## 上箭用的組裝方式

```
箭頭 ↑   GPS 板（水平，天線朝上）
         感測板（水平，IMU 在正中央，旁邊是氣壓計）
         ┌ 主電池 ┐
  XIAO → │ 主板 ││ 回收板 │ ← 小電池
箭尾 ↓   開關、USB、LoRa 天線座（正中央，天線朝下）
```

1. 模組**直接焊死**。只有回收板用排針排母，再用四角螺絲鎖住，因為只靠排針會震鬆。
2. 主板與回收板面對面，相距 11 mm，整疊置中。**XIAO 與電阻焊在主板背面**（圖上文字左右相反的零件），也就是朝箭身的外側。
3. 兩板之間的零件不可高於 9.5 mm。電池線與開關線從兩板之間拉出。
4. XIAO 背面的 BAT+、BAT− 與 D16–D19 用短線接到旁邊的孔。**接錯會燒板子，通電前用電表量。**
5. 主板 USB 朝箭尾，J3 朝箭頭。感測板的 J6 和主板 J3 都是 1 腳對 1 腳。
6. IMU 模組的中心要對準圓板中心。元件面朝箭頭。
7. LoRa 天線座在 Wio-SX1262 **遠離 USB 的那一端**，所以同軸線要往回折、從模組上方走到箭尾。
8. J11 第 7 孔堵住、J12 第 7 腳剪掉，防止回收板插反。
9. U6 的電流設定電阻先換成 10k 再焊。
10. 測試通過後塗三防漆，避開氣壓計的孔、microSD 與接頭。

## 焊接順序

1. 先焊線與背面的電阻、電容，再焊模組。
2. 每接完一條線，用電表量是否導通，並確認 3V3 與 GND 沒有短路。
3. 先不裝模組，確認 J1 到 BAT+ 的極性。
4. 一次加一個模組，用 I2C 掃描確認位址。IMU 預期 `0x6A`，BMP280 是 `0x76` 或 `0x77`。

## 已知風險

- LoRa 與 microSD 共用 SPI。有些 microSD 卡在取消選取後仍占用 MISO，會讓 LoRa 讀到錯誤資料，要實測。
- D2 是開機設定腳位，這裡用來當 microSD 的片選，並加 10 kΩ 上拉。韌體已支援 microSD，但還沒在實機上驗證。
- 主板走線很密（約 200 段），新手容易接錯。每條線焊完就量導通。
- 天線旁邊有電池與充電板，LoRa 與 GPS 的效果要實測。
- 4 × 6 cm 板的四個角落孔位置是估計值，量過再鑽孔或列印外殼。
- LoRa 在 Q08 有結論前不發射。

## 修改

用 KiCad 10 開 `.kicad_pro`。改完要跑 ERC 與 DRC（含原理圖一致性），都是 0 才重新匯出到 `exports/`。
