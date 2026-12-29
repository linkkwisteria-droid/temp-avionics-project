# 介面定義：腳位、遙測封包、接頭

版本：草案 v1（2026-12-29）

這份文件是韌體、電路、外殼與地面站之間的約定。**改腳位、封包或狀態機介面時，必須在同一個 PR 更新這份文件與測試。**

狀態標示：
- **已查證**：原廠文件寫明，附來源。仍要在實機上確認。
- **待驗證**：查不到原廠說明，或只有第三方資料。不可當成定案。
- **待決**：社內還沒決定。

## 1. XIAO ESP32S3 + Wio-SX1262 腳位

適用於**板對板（B2B）接頭版**的套件。硬體本身仍是「暫定」（D01）。

### 1.1 LoRa 使用的腳位（已查證）

| 功能 | GPIO | 對外腳位 | 說明 |
|---|---|---|---|
| SCK | 7 | D8 | 可與其他 SPI 裝置共用 |
| MISO | 8 | D9 | 同上 |
| MOSI | 9 | D10 | 同上 |
| NSS（片選） | 41 | 無 | |
| RST | 42 | 無 | 擴充板上有 10 kΩ 上拉 |
| BUSY | 40 | 無 | |
| DIO1 | 39 | 無 | 送完或收到時通知 MCU |
| RF_SW | 38 | 無 | 射頻開關 |

**怎麼查到的**：Seeed 的說明網頁沒有用文字列出對應，因此比對兩份原理圖的 30 腳接頭（兩邊都標為 J3）。擴充板的奇數腳 7、9、11、13、15 依序是 RST、NSS、BUSY、DIO1、RF_SW，對到 XIAO 接頭第 27 到 23 腳的 IO42、41、40、39、38。電源、接地、IO47、IO48、IO21 的位置也都吻合。結果與 Meshtastic 的設定檔一致。

### 1.2 對外腳位

| 腳位 | GPIO | 預設功能 | 能不能用 | 注意 |
|---|---|---|---|---|
| D0 | 1 | ADC | 可用 | |
| D1 | 2 | ADC | 可用 | |
| D2 | 3 | ADC | 可用，但要小心 | 開機設定腳位（選擇 JTAG 來源），**不宜接點火** |
| D3 | 4 | ADC | 可用 | |
| D4 | 5 | I2C SDA | 可用 | 建議留給感測器 |
| D5 | 6 | I2C SCL | 可用 | 建議留給感測器 |
| D6 | 43 | UART TX | 可用 | 晶片的 UART0 TX，開機訊息可能從這裡輸出，**不宜接點火** |
| D7 | 44 | UART RX | 可用 | |
| D8–D10 | 7、8、9 | SPI | 只能當共用 SPI | 已被 LoRa 使用 |
| – | 21 | 板上 LED | 板內使用 | 低電位亮；同時接到擴充板的按鈕 |
| – | 48 | 擴充板 LED | 板內使用 | 高電位亮（依原理圖） |

### 1.3 已知限制

- **LoRa 天線座在 Wio-SX1262 遠離 USB 的那一端**（[Seeed 圖](https://wiki.seeedstudio.com/wio_sx1262_with_xiao_esp32s3_kit/)），是模組上的 IPEX 座。XIAO 自己另有一個 WiFi 用的 IPEX 座，**不要插錯**。
- **可自由使用的對外腳位只有 8 支（D0–D7）**，不是 11 支：D8–D10 被 LoRa 的 SPI 占用，只能再接 SPI 裝置。
- **空中改用 XIAO ESP32S3 Plus（建議，待決 D01）。** 尺寸相同，[Seeed 寫明](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/)可接 Wio-SX1262。多出的 D16–D19 是 GPIO10、13、12、11，都是背面 1.27 mm 間距的焊點，比較難焊。D11–D15 是 GPIO38–42，**已被 LoRa 占用**。
- **Plus 也不能直接讀電池電壓。** 文件把 GPIO10 標成 ADC_BAT，但 [Seeed 論壇](https://forum.seeedstudio.com/t/xiao-esp32s3-plus-adc-bat-on-gpio10/291965)有使用者回報板上沒有分壓電路，所以主板自己接分壓。收到後要用電表確認（**待驗證**）。
- **標準版 XIAO 讀不到電池電壓。** Seeed 寫明沒有 GPIO 接到電池。要量電壓就得自己接分壓電路，多用 1 支 ADC 腳位。
- **不要把擴充板的 2.54 mm 排針孔和 XIAO 的 D0–D10 直接對焊。** 擴充板那兩排孔接的是 LoRa 訊號（例如 D0 的位置是 DIO1），和 XIAO 的腳位功能不同。實際疊法待驗證。

### 1.4 Q03：腳位需求（待決）

| 需求 | 文件初估 | 考慮共用後的獨立腳位 |
|---|---|---|
| GPS（UART） | 2 | 2 |
| 感測器（I2C） | 2 | 2 |
| 外部快閃（SPI） | 4 | 1（SCK、MISO、MOSI 與 LoRa 共用，只多一支片選） |
| 點火 | 2 | 2 |
| 導通檢測 | 2 | 2 |
| 蜂鳴器 | 1 | 1 |
| LED | 1 | 1 |
| 保險狀態 | 1 | 1 |
| 電池電壓 | 未列 | 1 |
| **合計** | **15** | **13，可用只有 8** |

P1b 改用 Plus 後，可用的從 8 支變成 12 支（建議，待決）。其他方案（內建快閃、減少通道、I2C 擴充、換板）的比較列在 [first-issues.md](first-issues.md) 的 I-01。**結論出來前，不分配點火腳位，也不畫含點火的正式主板。** 1.5 的麵包板與 1.6 的洞洞板都不含點火，因此不受影響。

### 1.5 P1a 麵包板腳位分配（暫定）

只用於麵包板，對應 [接線圖](../hardware/p1a-breadboard/exports/p1a-breadboard.pdf)。**空中韌體用的是 P1b 腳位**，和這裡不同：電池電壓改到 GPIO10，氣壓計是 BMP280。

| 腳位 | 訊號 | 接到 |
|---|---|---|
| D0 | VBAT_SENSE | 220 kΩ + 220 kΩ 分壓，讀值乘 2 才是電池電壓 |
| D1 | BUZZER | 經 NPN 電晶體驅動蜂鳴器，高電位發聲 |
| D2 | 留空 | 開機設定腳位 |
| D3 | LED | 高電位亮 |
| D4、D5 | SDA、SCL | IMU `0x6A`、氣壓計 `0x77` |
| D6 | GPS_RX | GPS 的 RXD |
| D7 | GPS_TX | GPS 的 TXD，預設 9600 baud |
| D8–D10 | 不外接 | LoRa 的 SPI |

暫定零件與原廠規格：

| 零件 | 供電範圍 | 依據 |
|---|---|---|
| LSM6DSO32 | 1.71–3.6 V | [ST 規格書](https://www.st.com/resource/en/datasheet/lsm6dso32.pdf) |
| BMP390 | 1.65–3.6 V，量測 300–1250 hPa | [Bosch 規格書](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bmp390-ds002.pdf) |
| MAX-M10S | 1.76–3.6 V | [u-blox 規格書](https://content.u-blox.com/sites/default/files/MAX-M10S_DataSheet_UBX-20035208.pdf) |

以上是晶片規格。買回來的模組若自帶穩壓或電位轉換，要再看模組說明。

### 1.6 P1b 洞洞板腳位分配（暫定）

對應 [P1b 洞洞板](../hardware/p1b-perfboard/README.md)，主控是 XIAO ESP32S3 **Plus**。定義在 `firmware/lib/lora_link/src/board_pins.h`。**還沒有在實機上驗證。**

| 腳位 | 訊號 | 和 P1a 的差別 |
|---|---|---|
| D0（GPIO1） | IO1 | 原本是 VBAT_SENSE，改給回收板，見 1.8 |
| D2 | SD_CS | 原本留空。加 10 kΩ 上拉；這是開機設定腳位，要實測能否正常開機 |
| D8、D9、D10 | SCK、MISO、MOSI | 原本不外接。LoRa 與 microSD 共用，兩者的片選同時只能有一個為低 |
| D16（GPIO10） | VBAT_SENSE | 新。220 kΩ + 220 kΩ 分壓，讀值乘 2 |
| D19、D18、D17（GPIO11、12、13） | IO2、IO3、IO4 | 新。給回收板 |
| 5V | VUSB | 插 USB 時才有電，供回收電池充電 |
| D1、D3–D7 | 同 1.5 | 無 |

**板間焊線**（單芯線焊死，腳號相同的直接對接）

| 腳 | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|
| 主板 J3 ↔ 感測板 J6 | 3V3 | GND | SDA | SCL | GPS_RX | GPS_TX |
| 感測板 J7 ↔ GPS 板 J9 | 3V3 | GND | GPS_RX | GPS_TX | – | – |

**I2C 裝置**：IMU `0x6A`（感測板）、氣壓計 `0x76` 或 `0x77`（感測板）、磁力計（感測板，選配，尚無程式，位址依型號）。

**IMU 方向**：水平放在感測板中央，晶片面朝箭頭，所以**箭身軸是 IMU 的 Z 軸**，靜止直立約 +1 g。

**電池接頭**：J1 主電池、J2 回收電池，都是 1 腳正極、2 腳負極。J2 的負極**不是** GND，要經過 U6 的保護電路，不可和 GND 短接。

### 1.7 地面設備與錄影酬載腳位（暫定）

**地面 LoRa 板**：和空中端相同的 XIAO + Wio-SX1262，只多用 D6（GPIO43）把資料送給控制板，115200 baud，單向。

**地面控制板**：ESP32-S3-DevKitC-1U-N8R8，定義在 `firmware/control/src/control_pins.h`。

| 功能 | GPIO | 說明 |
|---|---|---|
| 搖桿 X、Y | 4、5 | 類比輸入。搖桿電源接 3V3，**不可接 5 V** |
| 雲台左右、上下舵機 | 6、7 | 50 Hz PWM |
| 按鈕 AUTO、HOLD、HOME、MARK、ACK | 15、16、17、18、10 | 另一端接 GND，按下是低電位 |
| OLED SDA、SCL | 8、9 | I2C 位址 `0x3C` |
| 蜂鳴器 | 11 | 高電位發聲 |
| LED LINK、TRACK、ALARM | 12、13、14 | 高電位亮 |
| 遙測輸入 | 1 | 接地面 LoRa 板的 D6 |

避開 0、3、45、46（開機設定）、19、20（USB）、35–37（PSRAM）、43、44（除錯序列埠）。

**錄影酬載**：XIAO ESP32S3 Sense，定義在 `firmware/camera/src/camera_pins.h`。

| 功能 | 腳位 | 說明 |
|---|---|---|
| 電池電壓 | D0（GPIO1） | 220k + 220k 分壓 |
| 狀態燈 | D1（GPIO2） | 慢閃是正在錄影，快閃是有問題 |
| microSD | CS 21、SCK 7、MISO 8、MOSI 9 | 在 Sense 板上，不外接。Seeed 各頁的 CS 寫法不同，**待驗證** |

### 1.8 回收介面（建議，待決 Q03、Q07）

**點火相關，還沒有通過審查。** 說明見[回收介面](recovery-interface.md)。

| 主板 J11 腳 | 訊號 | 腳位 | 通用回收板的用途 | 預設韌體 |
|---|---|---|---|---|
| 1、8 | GND | – | | |
| 2 | 3V3 | – | 只供邏輯 | |
| 3 | IO1 | GPIO1 | 偵測開關，閉合是低電位 | 輸入、內建上拉，只記錄 |
| 4 | IO2 | GPIO11 | NMOS，高電位導通 | 不設定 |
| 5 | IO3 | GPIO12 | 伺服馬達，50 Hz PWM | 不設定 |
| 6 | IO4 | GPIO13 | 備用 | 不設定 |
| 7 | 防呆 | – | 不接 | |

電源在主板 J5：1、2 腳 VREC_ARM（3.0–4.2 V，經過保險開關），3、4 腳 GND。送回 IO 的訊號不可超過 3.3 V。

### 1.9 來源（2026-12-28 查閱）

1. [XIAO ESP32S3 說明頁](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/)：D0–D10 對應、開機設定腳位、電池量測限制
2. [XIAO ESP32S3 v1.4 原理圖](https://files.seeedstudio.com/wiki/SeeedStudio-XIAO-ESP32S3/new-res/202003751_XIAO%20ESP32S3_v1.4_SCH_260226.pdf.pdf)
3. [Wio-SX1262 for XIAO 原理圖](https://files.seeedstudio.com/products/SenseCAP/Wio_SX1262/Schematic_Diagram_Wio-SX1262_for_XIAO.pdf)
4. [Wio-SX1262 模組規格書](https://files.seeedstudio.com/products/SenseCAP/Wio_SX1262/Wio-SX1262_Module_Datasheet.pdf)：DIO2 切換收發、DIO3 供電 TCXO（1.7–3.3 V）
5. [Meshtastic 設定檔](https://github.com/meshtastic/firmware/blob/master/variants/esp32s3/seeed_xiao_s3/variant.h)：第三方，只用來交叉比對

### 1.10 待驗證清單

| 項目 | 目前採用 | 為什麼還不確定 |
|---|---|---|
| TCXO 電壓 | 1.8 V | 規格書只給範圍，數值來自 Meshtastic |
| RF_SW 的控制方式 | 接收時高電位 | 規格書沒有說明，做法來自 Meshtastic |
| 開機瞬間各腳位的電位 | 未量測 | 決定點火腳位前必須用示波器或邏輯分析儀量 |
| IMU 位址 `0x6A` | DO 空接 | 取決於模組上的電阻，用 I2C 掃描確認 |
| 氣壓計模組的腳位順序 | VCC、GND、SCL、SDA、CSB、SDO | 商品照片正面沒有印字，收到實物後核對 |
| microSD 與 LoRa 共用 SPI | 以片選切換 | 部分記憶卡取消選取後仍占用 MISO，須實測 |
| 蜂鳴器電流 | 假設小於 30 mA | 型號未定，買到後量測 |
| 套件是 v1.4 還是其他版本 | 假設相同 | 收到實物後核對 |

## 2. LoRa 設定（暫定）

| 項目 | 值 |
|---|---|
| 頻率 | **預設 0 = 不發射。** 規劃 920–925 MHz，待 Q08 查證 |
| 功率 | 範例為 -9 dBm，上限待 Q08 查證 |
| 頻寬 / SF / CR | 125 kHz / SF7 / 4/5 |
| 前導碼 | 8 symbols |

**注意**：NCC 現行規範（LP0002 5.8）要求數位調變的 6 dB 頻寬至少 500 kHz，或使用跳頻。上面的 125 kHz 固定頻率不符合這組條件，只能用很小的功率。是否改設定還沒決定，見 [lora-regulations.md](lora-regulations.md)。

頻率與功率寫在自己的 `radio_local.h`，不進 repo。做法見 [firmware/README.md](../firmware/README.md)。

**傳送時間**（30 bytes，依 LoRa 公式計算，尚未實測）：

| SF | 每包時間 | 地面 1 Hz 占用 | 飛行 5 Hz 占用 |
|---|---|---|---|
| 7 | 71.9 ms | 7% | 36% |
| 8 | 123.4 ms | 12% | 62% |
| 9 | 226.3 ms | 23% | 超過 100%，不可行 |

**傳送間隔**：PAD 以前與 LANDED 每 1 秒，BOOST、COAST、DESCENT 每 0.2 秒。UNO12 小火箭的推進段只有約 0.8 秒，每秒一包會整段漏掉。5 Hz 的占用時間能不能用，仍要等 Q08。

## 3. 遙測封包 v1（草案）

固定 30 bytes，多 byte 數字都是低位在前（little-endian）。程式在 `firmware/lib/avionics_core/src/telemetry_packet.*`。和 v0 相比，在 battery_mv 後面加入 GPS，並多兩個旗標。版本不同的封包會被丟棄，所以**空中與地面要一起更新**。

| 位置 | 長度 | 型別 | 欄位 | 單位與說明 |
|---|---|---|---|---|
| 0 | 1 | uint8 | magic | 固定 `0x4E` |
| 1 | 1 | uint8 | version | 目前 1 |
| 2 | 2 | uint16 | sequence | 每包加 1，65535 後回到 0 |
| 4 | 4 | uint32 | time_ms | 開機後毫秒，約 49.7 天歸零 |
| 8 | 1 | uint8 | state | 見第 5 節 |
| 9 | 2 | uint16 | flags | 見下表 |
| 11 | 2 | int16 | altitude | 0.1 m，相對發射架 |
| 13 | 2 | int16 | velocity | 0.1 m/s，向上為正 |
| 15 | 2 | int16 | accel | 0.01 g，沿箭身；靜止直立約 +1 g |
| 17 | 2 | uint16 | battery_mv | mV |
| 19 | 4 | int32 | latitude | 度 × 10⁷ |
| 23 | 4 | int32 | longitude | 度 × 10⁷ |
| 27 | 1 | uint8 | satellites | 使用中的衛星數 |
| 28 | 2 | uint16 | crc | 前 28 bytes 的 CRC-16/CCITT-FALSE |

超出範圍的數字會停在最大或最小值（高度上限約 3276 m），不會溢位。

| flags bit | 名稱 | 意義 |
|---|---|---|
| 0 | SIMULATED | **模擬資料，不是真實飛行** |
| 1 | ALTITUDE_INVALID | 高度無效 |
| 2 | ACCEL_INVALID | 加速度無效 |
| 3 | BATTERY_INVALID | 電壓無效或沒有量測 |
| 4 | SELF_TEST_FAILED | 自檢沒過 |
| 5 | STATE_TIMEOUT | 曾有狀態因逾時而轉換 |
| 6 | GPS_INVALID | 沒有定位，經緯度不可使用 |
| 7 | LOG_FAILED | microSD 沒有在記錄 |

## 4. 文字與影像格式

全部是 115200 baud、UTF-8、一行一筆。`#` 開頭的是給人看的訊息，程式會略過但仍存進原始檔。

### 4.1 遙測

地面 LoRa 板每收到一包就印一行到 USB，也送給控制板，控制板再原樣轉給電腦。空中韌體從 USB 印相同格式，但沒有 RSSI 與 SNR。沒有定位時經緯度留空。

```
TLM,版本,序號,time_ms,狀態,高度m,速度m/s,加速度g,電池mV,flags,緯度,經度,衛星數,RSSI dBm,SNR dB
TLM,1,4660,12345,COAST,41.3,8.1,-0.05,3987,1,23.0000000,120.2000000,9,-87.5,9.3
TLM,1,4660,12345,COAST,41.3,8.1,-0.05,3987,65,,,0,,
```

### 4.2 控制板 ↔ 電腦

這些指令**只控制地面設備**。沒有任何指令會送往火箭。

| 方向 | 格式 | 說明 |
|---|---|---|
| 控制板 → 電腦 | `GMB,模式,pan,tilt,stale` | 每 0.2 秒。stale 是 1 代表電腦的角度太舊 |
| 控制板 → 電腦 | `BTN,MARK,次數`、`BTN,ACK` | 面板按鈕 |
| 電腦 → 控制板 | `AIM,pan,tilt` | 度。pan 0 是正對發射架、向右為正；tilt 0 是水平 |
| 電腦 → 控制板 | `MODE,AUTO`、`MODE,HOLD`、`MODE,HOME` | 雲台模式 |
| 電腦 → 控制板 | `ACK` | 蜂鳴器消音 |

錄影酬載從 USB 每 5 秒印一次 `CAM,REC` 或 `CAM,NO_CARD`，後面是每秒張數與電池 mV。

### 4.3 圖傳

酬載連上控制板的熱點，用 UDP 5600 傳送 JPEG。**酬載的 WiFi 預設關閉**，見設計決策的變更建議。

每包最多 1208 bytes：前 8 bytes 是標頭，後面最多 1200 bytes 是影像。

| 位置 | 長度 | 欄位 |
|---|---|---|
| 0 | 1 | magic `0x56` |
| 1 | 1 | 這是第幾塊，從 0 開始 |
| 2 | 1 | 這張影像共有幾塊 |
| 3 | 1 | 保留，固定 0 |
| 4 | 2 | 影像編號，每張加 1 |
| 6 | 2 | 最後一塊的長度，用來算出整張大小 |

少收任何一塊就丟掉整張。控制板拼好後從 USB 交給電腦：`A5 5A`、長度（uint32）、CRC-16（uint16），再接 JPEG。

### 4.4 熱點網頁（唯讀）

控制板的熱點給現場的人看資料：`/` 網頁、`/api/live` 最新數值、`/data.csv` 下載最近約 1800 筆。沒有任何可以改設定的網址。

### 4.5 microSD 紀錄

檔名 `FLTnnnn.CSV`，50 Hz，每秒寫實一次，不覆蓋舊檔。

```
time_ms,state,ax_g,ay_g,az_g,gx_dps,gy_dps,gz_dps,pressure_pa,temp_c,altitude_m,velocity_mps,lat_e7,lon_e7,gps_alt_m,sats,battery_mv,detect
```

`detect` 是回收板偵測開關：1 閉合、0 斷開。沒插回收板時是 0。箭身加速度在 `az_g`。

## 5. 狀態機（草案）

程式在 `firmware/lib/avionics_core/src/state_machine.*`。**它只判斷階段，沒有任何點火或開傘輸出。**

| 編號 | 狀態 | 往下一個狀態的條件 | 逾時 |
|---|---|---|---|
| 0 | BOOT | 立即進入 SELF_TEST | – |
| 1 | SELF_TEST | 自檢持續通過 | 進 CONFIG，並標記自檢失敗 |
| 2 | CONFIG | 人員要求進入待發射，且自檢通過 | 無，必須由人決定 |
| 3 | PAD | 加速度持續大於門檻 | 無，可能等很久 |
| 4 | BOOST | 加速度持續小於門檻 | 進 COAST |
| 5 | COAST | 氣壓高度比最高點低一定距離並持續 | 進 DESCENT |
| 6 | DESCENT | 高度持續不變 | 進 LANDED |
| 7 | LANDED | 終點 | – |

輸入為 `StateInputs`，門檻為 `StateMachineConfig`。`flight_config.h` 裡的數字**全部是開發用假設值**。UNO12 小火箭的模擬與建議值在[設計決策](design-decisions.md)的變更建議，還沒有採用。

**已知限制**
- 重開機後一律從 BOOT 開始，還不能恢復飛行中的狀態。設計決策要求安全恢復，尚未完成。
- 最高點只看氣壓高度，還沒有 IMU 輔助（D04）。開傘氣壓擾動也還沒測試。
- 需要下降 5 m 才判定。UNO12 小火箭的模擬最高點約 48 m，判定晚約 1.4 秒，那時已經掉了約 7 m。
- 感測器長時間失效時靠逾時前進，時間不準。

## 6. 接頭定義（待決）

D15 規劃外殼有一個對外接頭，包含電源、UART、I2C，狀態為**暫定**。下表只列必要訊號，接頭型號、腳序與電壓都**待決**。

| 訊號 | 用途 | 狀態 |
|---|---|---|
| 電源、GND | 供電或外部供電 | 電壓與最大電流待決 |
| UART TX、RX | 除錯或任務模組 | 與 GPS 搶腳位，待 Q03 |
| SDA、SCL | 外接感測器 | 與板內感測器共用，線長限制待驗證 |

點火接頭**不得**與這個接頭共用。點火電路介面須另案設計並經安全審查。
