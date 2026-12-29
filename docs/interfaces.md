# 介面定義：腳位、遙測封包、接頭

版本：草案 v1（2026-12-29）

這份文件是韌體、電路、外殼與地面站之間的約定。**改腳位、封包或狀態機介面時，必須在同一個 PR 更新這份文件與測試。**

狀態標示：
- **已查證**：原廠文件寫明，附來源。仍要在實機上確認。
- **待驗證**：查不到原廠說明，或只有第三方資料。不可當成定案。
- **待決**：社內還沒決定。

## 1. Heltec WiFi LoRa 32 V3 腳位

空中主板與地面 LoRa 板都用這一款（**建議，待決 D01**）。定義在 `firmware/lib/lora_link/src/board_pins.h`。**還沒有在實機上驗證。**

### 1.1 板上已經接好的（依原廠文件）

| 功能 | GPIO | 說明 |
|---|---|---|
| LoRa SPI：NSS、SCK、MOSI、MISO | 8、9、10、11 | LoRa 專用，不和其他裝置共用 |
| LoRa RST、BUSY、DIO1 | 12、13、14 | |
| 螢幕 SDA、SCL、RST | 17、18、21 | SSD1306，128 × 64 |
| 螢幕電源 Vext | 36 | **低電位**才供電 |
| 板上白色 LED | 35 | 高電位亮 |
| 電池電壓 | 1 | 390k + 100k 分壓，讀值乘 4.9 |
| 電池量測開關 | 37 | V3、V3.1 低電位開；V3.2 高電位開。韌體開機時先讀一次來分辨（**待驗證**） |
| USB 序列埠 | 43、44 | 接 CP2102 |

### 1.2 空中主板自己接的（暫定）

| GPIO | 訊號 | 說明 |
|---|---|---|
| 41、42 | SDA、SCL | 感測器 I2C |
| 47、48 | GPS_RX、GPS_TX | UART1。47 是主控送出 |
| 2 | SD_CS | microSD 片選，10 kΩ 上拉 |
| 38、39、40 | SCK、MISO、MOSI | microSD，和任務板共用 |
| 46 | BUZZER | 開機設定腳，開機時要低電位。蜂鳴器電路的下拉剛好符合 |
| 4、5、6、7、26、33、34、19、20 | 任務介面 | 見 1.8 |

**只剩 GPIO3 與 GPIO45**，兩支都是開機設定腳，不建議使用。

### 1.3 已知限制

- **底面有電池座，高 3.6 mm**，所以排針要把整塊板墊高 5 mm 再焊。
- **5V 腳只有插 USB 時有電。** 3V3 腳能供應的電流有限，不可接馬達、電磁鐵或相機。
- LoRa 天線座（IPEX）在 USB 端附近。WiFi 用板上的小天線。
- LoRa 預設不發射（第 2 節）。
- 充電電流**待驗證**，要用電表量。

### 1.4 Q03：腳位夠不夠（待決）

換成 Heltec 後，GPS、感測器、microSD、蜂鳴器、電池量測，加上任務板的 4 支 IO、UART、I2C、SPI 都接得下，**不需要擴充晶片**。但幾乎用滿，之後要再加功能，只能從任務介面拿腳位。

其他考慮過的板子：LilyGO T3-S3 太寬；LilyGO T7-S3、Waveshare S3-Pico 沒有 LoRa；DevKitC 太大；Heltec V4 有大功率放大器，又多占腳位。**結論出來前，不畫含點火的正式主板。**

### 1.5 P1a 麵包板腳位分配（暫定）

只用於麵包板，對應 [接線圖](../hardware/p1a-breadboard/exports/p1a-breadboard.pdf)，主控是 **XIAO ESP32S3**。**現在的空中韌體是給 Heltec 用的，不能直接燒到這張圖的 XIAO。** 若確定改用 Heltec，這張圖要重畫。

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

### 1.6 P1b 板間接線（暫定）

對應 [P1b 洞洞板](../hardware/p1b-perfboard/README.md)。用單芯線焊死，腳號相同的直接對接。

| 腳 | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|
| 主板 J3 ↔ 感測板 J6 | 3V3 | GND | SDA | SCL | GPS_RX | GPS_TX |
| 感測板 J7 ↔ GPS 板 J9 | 3V3 | GND | SDA | SCL | GPS_RX | GPS_TX |

**I2C 裝置**：IMU `0x6A`（在感測板）、氣壓計 `0x76` 或 `0x77`（在 GPS 板背面）、磁力計（在 GPS 板背面，選配，尚無程式，位址依型號）。

**IMU 方向**：水平放在感測板中央，晶片面朝箭頭，所以**箭身軸是 IMU 的 Z 軸**，靜止直立約 +1 g。

**電池接頭**：J1 主電池、J2 回收電池，都是 1 腳正極、2 腳負極。J4 接到 Heltec 底面的電池座，**先用電表確認 Heltec 那端的極性**。J2 的負極**不是** GND，要經過 U6 的保護電路，不可和 GND 短接。

### 1.7 地面設備與錄影酬載腳位（暫定）

**地面 LoRa 板**：一塊 Heltec V3，不需要另外焊電路板。接三條線到控制板 J7：5V、GND、GPIO47（資料，115200 baud，單向）。板上螢幕會顯示高度、最高點、電池、衛星與訊號強度。

按鈕與燈直接接在這塊板子上，**無線指令只能從這些實體按鈕送出**（草案，待安全審查）：

| 功能 | GPIO | 說明 |
|---|---|---|
| 左、右、確認 | 4、5、6 | 另一端接 GND |
| GO / NO-GO 大按鈕 | 7 | 另一端接 GND。CONFIG 時按住 2 秒是 GO，PAD 時按一下是 NO-GO |
| GO 綠燈 | 41 | 高電位亮，串 330 Ω。**火箭回報在 PAD，而且有驗證碼確認**才亮，不會被同頻率的另一支火箭騙到 |
| NO-GO 紅燈 | 42 | 同上。火箭回報還沒進 PAD，或沒有訊號 |

**地面控制板**：ESP32-S3-DevKitC-1U-N8R8，定義在 `firmware/control/src/control_pins.h`。

| 功能 | GPIO | 說明 |
|---|---|---|
| 搖桿 X、Y | 4、5 | 類比輸入。搖桿電源接 3V3，**不可接 5 V** |
| 雲台左右、上下舵機 | 6、7 | 50 Hz PWM |
| 按鈕 AUTO、HOLD、HOME、MARK、ACK | 15、16、17、18、10 | 另一端接 GND，按下是低電位 |
| OLED SDA、SCL | 8、9 | I2C 位址 `0x3C` |
| 蜂鳴器 | 11 | 高電位發聲 |
| LED LINK、TRACK、ALARM | 12、13、14 | 高電位亮 |
| 遙測輸入 | 1 | 接地面 Heltec 的 GPIO47 |

避開 0、3、45、46（開機設定）、19、20（USB）、35–37（PSRAM）、43、44（除錯序列埠）。

**錄影酬載**：XIAO ESP32S3 Sense，定義在 `firmware/camera/src/camera_pins.h`。

| 功能 | 腳位 | 說明 |
|---|---|---|
| 供電電壓 | D0（GPIO1） | 220k + 220k 分壓 |
| 航電 UART | TX D6（GPIO43）、RX D7（GPIO44） | 115200 baud，格式見 4.2 |
| 狀態燈 | D1（GPIO2） | 慢閃是正在錄影，快閃是有問題 |
| microSD | CS 21、SCK 7、MISO 8、MOSI 9 | 在 Sense 板上，不外接。Seeed 各頁的 CS 寫法不同，**待驗證** |

### 1.8 任務板介面（建議，待決 Q03、Q07）

**含點火相關電路，還沒有通過審查。** 說明見[任務板介面](recovery-interface.md)。換任務時只換任務板，**這張表固定不變**。訊號都不可超過 3.3 V。

| 接頭 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| 主板 J11 ↔ 任務板 J12 | GND | 3V3 | IO1 | IO2 | IO3 | IO4 | 防呆 | GND |
| GPIO | | | 4 | 5 | 6 | 7 | | |
| 主板 J6 ↔ 任務板 J18 | PAY_TX | PAY_RX | M_SDA | M_SCL | SCK | MISO | MOSI | M_CS |
| GPIO | 33 | 34 | 19 | 20 | 38 | 39 | 40 | 26 |
| 主板 J5 ↔ 任務板 J13 | VREC_ARM | GND | GND | VBAT_SW | | | | |

**位置（rev 0.6，暫定）**：任務板是 33.2 × 70 mm、13 × 24 孔。三個接頭都在 L 欄：J18 在 L5–L12、J13 在 L13–L16、J12 在 L17–L24，1 腳都朝箭尾。主板的 J6、J5、J11 在相同位置。四個 M2 孔在離中心 (±12.7, ±32.5) mm。舊的 4 × 6 cm 任務板插不上。

| 腳位 | 固定用途 | 預設韌體 |
|---|---|---|
| IO1 | 偵測輸入，也可讀類比電壓 | 輸入、內建上拉，只記錄 |
| IO2 | NMOS，高電位導通 | 不設定 |
| IO3 | 伺服馬達，50 Hz PWM | 不設定 |
| IO4 | **酬載電源，待發射起就是高電位。不可用來開傘** | 輸出，開機時低電位 |
| PAY_TX、PAY_RX | 酬載專用 UART | 115200 baud |
| M_SDA、M_SCL、M_CS | 任務用 I2C 與 SPI 片選 | 沒有使用；M_CS 保持高電位 |

任務板的 SPI 和 microSD 共用，裝置要能在片選為高時放開 MISO。

**酬載接頭**（任務板 J17、酬載板 J1，JST XH 4P）：1 VPAY、2 GND、3 航電 → 酬載、4 酬載 → 航電。VPAY 是主電池電壓，3.0–4.2 V。

### 1.9 來源（2026-12-29 查閱）

- [Heltec V3 產品頁](https://heltec.org/project/wifi-lora-32-v3/)、[V3.2 規格書](https://resource.heltec.cn/download/WiFi_LoRa_32_V3/HTIT-WB32LA_V3.2.pdf)、[硬體更新紀錄](https://docs.heltec.org/en/node/esp32/wifi_lora_32/hardware_update_log.html)

以下是 1.5 麵包板與錄影酬載用的 XIAO：

1. [XIAO ESP32S3 說明頁](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/)：D0–D10 對應、開機設定腳位、電池量測限制
2. [XIAO ESP32S3 v1.4 原理圖](https://files.seeedstudio.com/wiki/SeeedStudio-XIAO-ESP32S3/new-res/202003751_XIAO%20ESP32S3_v1.4_SCH_260226.pdf.pdf)
3. [Wio-SX1262 for XIAO 原理圖](https://files.seeedstudio.com/products/SenseCAP/Wio_SX1262/Schematic_Diagram_Wio-SX1262_for_XIAO.pdf)
4. [Wio-SX1262 模組規格書](https://files.seeedstudio.com/products/SenseCAP/Wio_SX1262/Wio-SX1262_Module_Datasheet.pdf)：DIO2 切換收發、DIO3 供電 TCXO（1.7–3.3 V）
5. [Meshtastic 設定檔](https://github.com/meshtastic/firmware/blob/master/variants/esp32s3/seeed_xiao_s3/variant.h)：第三方，只用來交叉比對

### 1.10 待驗證清單

| 項目 | 目前採用 | 為什麼還不確定 |
|---|---|---|
| TCXO 電壓 | 1.8 V | 規格書只給範圍，數值來自 Meshtastic |
| 電池量測開關的極性 | 開機時自動分辨 | 不同版本相反，原廠只在更新紀錄提到 |
| Heltec 電池座的極性、充電電流 | 未量測 | 接反會燒板子，一定要先量 |
| BN-220、磁力計的接線順序 | 見原理圖 | 各賣家不同 |
| 開機瞬間各腳位的電位 | 未量測 | 決定點火腳位前必須用示波器或邏輯分析儀量 |
| IMU 位址 `0x6A` | DO 空接 | 取決於模組上的電阻，用 I2C 掃描確認 |
| 氣壓計模組的腳位順序 | VCC、GND、SCL、SDA、CSB、SDO | 商品照片正面沒有印字，收到實物後核對 |
| microSD 與任務板共用 SPI | 以片選切換 | 部分記憶卡取消選取後仍占用 MISO。目前任務板沒有用 SPI |
| 蜂鳴器電流 | 假設小於 30 mA | 型號未定，買到後量測 |
| Heltec 是 V3、V3.1 還是 V3.2 | 三種都支援 | 收到實物後看板上印字 |

## 2. LoRa 設定（暫定）

| 項目 | 值 |
|---|---|
| 頻率 | **預設 0 = 不發射。** 規劃 920–925 MHz，待 Q08 查證 |
| 功率 | 範例為 -9 dBm，上限待 Q08 查證 |
| 頻寬 / SF / CR | 預設 125 kHz / SF7 / 4/5。`LORA_BANDWIDTH_HZ` 可改成 500 kHz，**兩邊要一樣** |
| 前導碼 | 8 symbols |

**注意**：NCC 現行規範（LP0002 5.8）要求數位調變的 6 dB 頻寬至少 500 kHz，或使用跳頻。上面的 125 kHz 固定頻率不符合這組條件，只能用很小的功率。韌體已支援 500 kHz，並在編譯時擋下 125 kHz 加大功率、超出 920–925 MHz 的設定。SX1262 設成 500 kHz 時 6 dB 頻寬是否真的達到 500 kHz **待驗證**。見 [lora-regulations.md](lora-regulations.md)。

頻率與功率寫在自己的 `radio_local.h`，不進 repo。做法見 [firmware/README.md](../firmware/README.md)。

**傳送時間**（30 bytes、125 kHz，依 LoRa 公式計算，尚未實測）：

| SF | 每包時間 | 地面 1 Hz 占用 | 飛行 5 Hz 占用 |
|---|---|---|---|
| 7 | 71.9 ms | 7% | 36% |
| 8 | 123.4 ms | 12% | 62% |
| 9 | 226.3 ms | 23% | 超過 100%，不可行 |

改用 500 kHz、SF7 時每包約 18.0 ms，飛行 5 Hz 占用約 9%。代價是靈敏度理論上差約 6 dB。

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

### 3.1 無線指令與火箭狀態（草案，待安全審查）

程式在 `command_link.*`。**預設關閉**：`radio_local.h` 沒有設定 `LORA_COMMAND_KEY` 時，火箭不接收，地面也不送。

| 指令 | 編號 | 數值 | 何時有效 |
|---|---|---|---|
| GO | 1 | 0 | CONFIG，且感測器正常、記憶卡有在記錄、箭身直立不動（0.7–1.3 g） |
| NO-GO | 2 | 0 | PAD。**已量到大於起飛門檻的加速度就拒絕** |
| 蜂鳴器 | 3 | 0、1 | CONFIG |
| 飛行時開相機 | 4 | 0、1 | CONFIG |
| 相機測試 | 5 | 0、1 | CONFIG，不會存起來 |
| 錄影品質 | 6 | 8–40 | CONFIG |
| 地面時遙測間隔（秒） | 7 | 1–5 | CONFIG |
| 火箭 WiFi | 8 | 0、1 | CONFIG、LANDED，不會存起來。**開著時 GO 回覆 3（還沒準備好）** |

**沒有**開傘、解除保險或直接打開輸出的指令，也不可以加入。火箭在 CONFIG、PAD、LANDED 接收，起飛到落地之間停止接收。

| 指令封包（18 bytes） | 火箭狀態封包（21 bytes） |
|---|---|
| 0：magic `0x43` | 0：magic `0x53` |
| 1：版本 1 | 1：版本 1 |
| 2–5：session | 2–5：session（開機次數） |
| 6–7：指令編號，從 1 開始 | 6–7：最後執行的指令編號 |
| 8：指令 | 8：結果（0 成功、1 狀態不對、2 數值不對、3 還沒準備好） |
| 9：數值 | 9：飛行狀態 |
| 10–17：驗證碼 | 10：bit 0 蜂鳴器、1 相機、2 相機測試、3 WiFi |
| | 11：錄影品質；12：遙測間隔；13–20：驗證碼 |

- 驗證碼是前面全部內容的 SipHash-2-4，密碼 16 bytes。封包**沒有加密**，別人看得到內容，但改不了。
- session 每次開機不同，編號只能增加，所以錄下來的舊指令不能重播。同一編號再收到只會重新回覆，不會執行兩次。
- 火箭每 5 秒送一次狀態，執行指令後立刻送一次。地面 8 秒沒有收到回覆就放棄，**不會自動補送**。
- 傳送時間依公式計算：指令約 51 ms、狀態約 57 ms（SF7、125 kHz）；500 kHz 時約 13 與 14 ms。未實測。

### 3.2 火箭 WiFi（下載紀錄）

程式在 `firmware/flight/src/wifi_files.*`。沒有 `wifi_secrets.h` 時永遠關閉。火箭自己是熱點，位址 `http://192.168.4.1/`，最多 2 個裝置。

| 網址 | 方法 | 內容 |
|---|---|---|
| `/` | GET | 檔案清單網頁 |
| `/api/files` | GET | JSON：`card`、`logging`、`card_mb`、`files[]`（`name`、`size`、`current`） |
| `/download?name=FLT0001.CSV` | GET | 完整檔案，一次只能下載一個 |
| `/delete?name=FLT0001.CSV` | POST | 要有標頭 `X-Avionics: delete`。正在記錄或下載中回傳 409 |

- 只接受 `FLT` 加四位數字加 `.CSV` 的檔名。**沒有任何設定、待發射或輸出的網址，也不可以加入。**
- 離開 CONFIG、LANDED，或 10 分鐘沒人用，就自動關閉。
- 連線靠熱點密碼（WPA2）保護，網頁本身是 HTTP，沒有另外登入。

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

這些指令**只控制地面設備**。電腦與控制板都不能送指令給火箭，只有地面 Heltec 的實體按鈕可以（3.1）。

| 方向 | 格式 | 說明 |
|---|---|---|
| 控制板 → 電腦 | `GMB,模式,pan,tilt,stale` | 每 0.2 秒。stale 是 1 代表電腦的角度太舊 |
| 控制板 → 電腦 | `BTN,MARK,次數`、`BTN,ACK` | 面板按鈕 |
| 電腦 → 控制板 | `AIM,pan,tilt` | 度。pan 0 是正對發射架、向右為正；tilt 0 是水平 |
| 電腦 → 控制板 | `MODE,AUTO`、`MODE,HOLD`、`MODE,HOME` | 雲台模式 |
| 電腦 → 控制板 | `ACK` | 蜂鳴器消音 |

**航電 ↔ 錄影酬載**（火箭內的有線 UART，酬載也會從 USB 印出 `CAM`）

| 方向 | 格式 | 說明 |
|---|---|---|
| 航電 → 酬載 | `AV,狀態編號,航電ms` | 讓影片能和飛行紀錄對時 |
| 航電 → 酬載 | `SET,QUALITY,數字` | JPEG 品質 8–40，數字越小畫質越好 |
| 酬載 → 航電 | `CAM,REC` 或 `CAM,NO_CARD`，後接每秒張數與供電 mV | 每 5 秒。**只用來顯示，不影響飛行判斷** |

**航電的 USB 指令**（桌上測試用。無線指令見 3.1）：`PAD`、`RESET`、`PAYLOAD ON`、`PAYLOAD OFF`（測試酬載電源）、`QUALITY 數字`。

酬載的影片時間檔欄位是 `frame,time_ms,bytes,flight_state,flight_ms`。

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

`detect` 是任務板偵測開關：1 閉合、0 斷開。沒插任務板時是 0。箭身加速度在 `az_g`。

## 5. 狀態機（草案）

程式在 `firmware/lib/avionics_core/src/state_machine.*`。**它只判斷階段，沒有任何點火或開傘輸出。**

| 編號 | 狀態 | 往下一個狀態的條件 | 逾時 |
|---|---|---|---|
| 0 | BOOT | 立即進入 SELF_TEST | – |
| 1 | SELF_TEST | 自檢持續通過 | 進 CONFIG，並標記自檢失敗 |
| 2 | CONFIG | 人員按 GO（或 USB 輸入 `PAD`），且自檢通過。**在這之前大加速度不算起飛** | 無，必須由人決定 |
| 3 | PAD | 加速度持續大於門檻。NO-GO 會退回 CONFIG，但加速度已超過門檻時拒絕 | 無，可能等很久 |
| 4 | BOOST | 加速度持續小於門檻 | 進 COAST |
| 5 | COAST | 氣壓高度比最高點低一定距離並持續 | 進 DESCENT |
| 6 | DESCENT | 高度持續不變 | 進 LANDED |
| 7 | LANDED | 終點 | – |

輸入為 `StateInputs`，門檻為 `StateMachineConfig`。`flight_config.h` 裡的數字**全部是開發用假設值**。UNO12 小火箭的模擬與建議值在[設計決策](design-decisions.md)的變更建議，還沒有採用。

**已知限制**
- **沒有收到 GO 就發射，火箭不會判定起飛，也不會開傘。** 飛行資料仍會記錄。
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
