# 採購清單（暫定）

第 1–3 節是空中航電與地面 LoRa 板，第 4–6 節是地面控制站、雲台與錄影酬載。數量以**一套空中加一套地面**計算。完整零件與狀態見 [bom.csv](bom.csv)，電路見 [P1b 洞洞板](../hardware/p1b-perfboard/README.md)。

價格是 2026-12-29 看到的，下單前要再確認價格、庫存與規格。零件仍是「暫定」，買之前先問過組長。

## 1. 模組與洞洞板（蝦皮賣場）

| 零件 | 要選的規格 | 數量 | 單價 NT$ |
|---|---|---|---|
| [GPS BN-220](https://shopee.tw/search?keyword=BN-220%20GPS) | 22 × 20 × 6 mm，u-blox M8，含天線與四芯線 | 1 | 待查 |
| [BMP280 氣壓計](https://shopee.tw/product/405745673/12763534688) | GY-BMP280-3.3 | 2（1 備用） | 15 |
| [迷你 microSD 模組](https://shopee.tw/product/40164091/46919132726) | 3.3 V、不焊排針 | 2（1 備用） | 6 |
| [雙面洞洞板](https://shopee.tw/product/405745673/11211450268) | **4 × 6 cm**，雙面噴錫，只有錄影酬載板要用 | 2（1 備用） | 看賣場 |
| [雙面洞洞板](https://shopee.tw/search?keyword=%E9%9B%99%E9%9D%A2%E6%B4%9E%E6%B4%9E%E6%9D%BF%205x7) | **5 × 7 cm、18 × 24 孔**，裁成主板、任務板與兩片八角板 | 6（2 備用） | 待查 |

BMP280 與 4 × 6 cm 洞洞板是同一家店，店名註明低於 80 元不出貨，可以一起買。

## 2. 主控與 IMU

| 零件 | 數量 | 價格與狀況 |
|---|---|---|
| [Heltec WiFi LoRa 32 **V3**](https://shopee.tw/search?keyword=Heltec%20WiFi%20LoRa%2032%20V3)，**863–928 MHz 版**，[原廠頁](https://heltec.org/project/wifi-lora-32-v3/) | 2（空中、地面各 1） | 價格待查。含螢幕、LoRa、充電。**不要買 V2、V4 或 433 MHz 版** |
| LSM6DSO32 模組（Adafruit 4692）：[DigiKey](https://www.digikey.tw/en/products/detail/adafruit-industries-llc/4692/13250946) 或 [Adafruit](https://www.adafruit.com/product/4692) | 1 | US$12.50，未含運費；Adafruit 顯示缺貨 |

DigiKey 與 Adafruit 的價格與庫存來自搜尋結果，沒有在店家頁面上確認。LSM6DSO32 較難買到，建議先處理。

> **注意**：Heltec 出廠可能燒有會發射 LoRa 的範例程式。**先接好天線**，再用 USB 燒我們的韌體。Q08 有結論前不要發射。

## 3. 小零件（搜尋連結，賣場未挑選）

| 零件 | 數量 | 用在哪裡 |
|---|---|---|
| [3 V 有源蜂鳴器，12 × 9.5 mm](https://shopee.tw/search?keyword=3V%20%E6%9C%89%E6%BA%90%E8%9C%82%E9%B3%B4%E5%99%A8%2012x9.5) | 2 | BZ1；電流要小於 30 mA |
| [2N3904 電晶體，TO-92](https://shopee.tw/search?keyword=2N3904%20TO-92) | 2 | Q1 |
| [1/4 W 電阻包](https://shopee.tw/search?keyword=1/4W%20%E9%9B%BB%E9%98%BB%E5%8C%85) | 1 包 | 主板 10k ×3、1k ×2；酬載板 220k ×2、330 Ω ×1；任務板見第 7 節 |
| [100 nF 陶瓷電容](https://shopee.tw/search?keyword=100nF%20%E9%99%B6%E7%93%B7%E9%9B%BB%E5%AE%B9%20104) | 2 | C1、C3 |
| [10 uF 直插積層陶瓷電容](https://shopee.tw/search?keyword=10uF%20%E7%9B%B4%E6%8F%92%20%E7%A9%8D%E5%B1%A4%E9%99%B6%E7%93%B7%E9%9B%BB%E5%AE%B9) | 2 | C2 |
| [3 mm LED](https://shopee.tw/search?keyword=3mm%20LED) | 1 包 | D1，另外拿來代替 e-match 做測試 |
| [3.7 V 鋰電池，500–1000 mAh](https://shopee.tw/search?keyword=3.7V%20500mAh%20%E9%8B%B0%E9%9B%BB%E6%B1%A0%20%E4%BF%9D%E8%AD%B7%E6%9D%BF) | 1 | 要有保護板，不超過 30 × 36 × 10 mm。**有錄影時建議約 1000 mAh**，容量待決，見[設計決策](design-decisions.md) |
| [小型搖頭開關](https://shopee.tw/search?keyword=%E5%B0%8F%E5%9E%8B%20%E6%90%96%E9%A0%AD%E9%96%8B%E9%97%9C) | 2 | SW1 主電源、SW2 保險開關。保險開關的最終型號要經安全審查 |
| [microSD 卡，32 GB 以下](https://shopee.tw/search?keyword=microSD%2032GB%20%E9%AB%98%E8%80%90%E7%94%A8) | 1 | 存飛行紀錄 |
| [AWG30 絕緣細線](https://shopee.tw/search?keyword=AWG30%20OK%E7%B7%9A) | 1 捲 | 洞洞板接線 |
| [2.54 mm 排針與排母](https://shopee.tw/search?keyword=2.54mm%20%E6%8E%92%E9%87%9D%20%E6%8E%92%E6%AF%8D) | 1 包 | 任務板接頭：排母 1×8 兩個、1×4 一個；另外用來架高模組 |
| [M2 螺絲與銅柱](https://shopee.tw/search?keyword=M2%20%E8%9E%BA%E7%B5%B2%20%E9%8A%85%E6%9F%B1) | 1 包 | 要有 5 mm、11 mm、14 mm 銅柱各 4 支；沒有剛好的長度就用短一點的加墊片 |

為什麼用 Heltec 而不是購物車裡的其他主控，見[介面定義 1.4](interfaces.md)。

## 4. 地面控制站

| 零件 | 數量 | 單價 NT$ | 說明 |
|---|---|---|---|
| ESP32-S3-DevKitC-1U-N8R8：[DigiKey](https://www.digikey.tw/en/products/detail/espressif-systems/ESP32-S3-DEVKITC-1U-N8R8/16162636)、[蝦皮搜尋](https://shopee.tw/search?keyword=ESP32-S3-DevKitC-1U%20N8R8) | 1 | 待查 | **「1U」是外接天線版。** 不是原廠板時，要核對排針間距 |
| [0.96 吋 OLED，SSD1306 I2C](https://shopee.tw/search?keyword=0.96%20OLED%20SSD1306%20I2C%204P) | 1 | 52 | 腳位順序 GND、VCC、SCL、SDA |
| [雙軸類比搖桿模組](https://shopee.tw/search?keyword=%E9%9B%99%E8%BB%B8%20%E6%90%96%E6%A1%BF%E6%A8%A1%E7%B5%84%20PS2) | 1 | 待查 | 接 3V3 |
| [12 mm 自復位按鈕](https://shopee.tw/search?keyword=12mm%20%E8%87%AA%E5%BE%A9%E4%BD%8D%20%E6%8C%89%E9%88%95%E9%96%8B%E9%97%9C) | 5 | 待查 | 常開 |
| 小按鈕 3 顆、16 mm 以上大按鈕 1 顆 | 1 組 | 待查 | 接地面 Heltec：左、右、確認與 GO / NO-GO。都要自復位、常開 |
| 綠、紅 LED 與 330 Ω 電阻 | 各 1 | 待查 | GO / NO-GO 指示燈 |
| [5 mm LED](https://shopee.tw/search?keyword=5mm%20LED%20%E7%B4%85%20%E7%B6%A0%20%E9%BB%83) | 3 | 待查 | 綠、藍或黃、紅各一 |
| [7 × 9 cm 雙面洞洞板](https://shopee.tw/search?keyword=%E9%9B%99%E9%9D%A2%E6%B4%9E%E6%B4%9E%E6%9D%BF%207x9) | 2（1 備用） | 待查 | |
| [1N5819 蕭特基二極體](https://shopee.tw/search?keyword=1N5819%20DO-41) | 1 包 | 待查 | D1、D2 |
| [470 µF 10 V 以上電解電容](https://shopee.tw/search?keyword=470uF%2016V%20%E9%9B%BB%E8%A7%A3%E9%9B%BB%E5%AE%B9) | 1 | 待查 | 直徑 10 mm 以下、腳距 5 mm |
| [5 V 2 A 以上薄型行動電源](https://shopee.tw/search?keyword=%E8%96%84%E5%9E%8B%20%E8%A1%8C%E5%8B%95%E9%9B%BB%E6%BA%90%205000mAh) | 1 | 待查 | 約 98 × 70 × 16 mm 以內 |
| [GX12 四芯接頭](https://shopee.tw/search?keyword=GX12-4%20%E8%88%AA%E7%A9%BA%E6%8F%92%E9%A0%AD) | 1 對 | 待查 | 接雲台 |
| [防水手提箱](https://shopee.tw/search?keyword=Pelican%201170) | 1 | 待查 | 內部至少 268 × 153 × 80 mm。圖面以 Pelican 1170 畫 |
| 3 mm 壓克力面板 | 1 | 待詢價 | 用 [panel.dxf](../mechanical/ground-case/exports/panel.dxf) 雷射切割，**量過零件再加工** |

## 5. 追箭雲台

| 零件 | 數量 | 單價 NT$ | 說明 |
|---|---|---|---|
| [SG90/MG90S 雙軸雲台](https://shopee.tw/product/20917936/401747386)（傑森創工） | 1 | 60 | 選**不含舵機** |
| [MG90S 舵機，180°](https://shopee.tw/search?keyword=MG90S%20%E8%88%B5%E6%A9%9F%20180%E5%BA%A6) | 2 | 待查 | 金屬齒輪。**不要買 360° 連續旋轉版** |

不建議用 SG90（約 NT$35–46）：塑膠齒輪帶著天線轉動容易壞。2.4 GHz 平板天線還沒選出型號，**待決**；沒有它時，雲台仍可做模擬追蹤與校正。

## 6. 錄影酬載

| 零件 | 數量 | 單價 NT$ | 說明 |
|---|---|---|---|
| [XIAO ESP32S3 **Sense**](https://shopee.tw/search?keyword=%E7%91%AA%E5%8F%AF%E5%B8%8C%E7%B6%AD%20XIAO%20ESP32S3%20Sense)（瑪可希維） | 1 | 462 | 含相機與 microSD 座 |
| microSD 卡，32 GB 以下 | 1 | 看賣場 | 選高耐用型 |
| JST XH 4P 公座與線：直立 1、**臥式 1** | 1 組 | 待查 | 直立在酬載板，臥式在任務板。**不用另外買電池** |
| 4 × 6 cm 洞洞板 | – | – | 已算在第 1 節 |

標「待查」的是還沒看到價格，不是缺貨。蝦皮在查價途中要求人工驗證，所以沒有查完。

## 7. 任務板與充電（待安全審查，只做 LED 測試）

| 零件 | 數量 | 單價 NT$ | 說明 |
|---|---|---|---|
| [AO3400A，SOT-23](https://shopee.tw/search?keyword=AO3400A%20SOT-23) | 5 | 待查 | NMOS，很小，多買幾顆練焊 |
| [AO3401A，SOT-23](https://shopee.tw/search?keyword=AO3401A%20SOT-23) | 5 | 待查 | PMOS，酬載電源。**和 AO3400A 外觀一樣，分開放** |
| [0.5 A 自復保險絲，直插](https://shopee.tw/search?keyword=%E8%87%AA%E5%BE%A9%E4%BF%9D%E9%9A%AA%E7%B5%B2%200.5A) | 2 | 待查 | F1 |
| [SOT-23 轉 DIP 轉接板](https://shopee.tw/search?keyword=SOT-23%20%E8%BD%89%E6%8E%A5%E6%9D%BF%20DIP) | 3 | 待查 | 3 腳、2.54 mm。G、S、D 順序用電表確認 |
| [TP4056 充電保護模組](https://shopee.tw/search?keyword=TP4056%20%E5%85%85%E9%9B%BB%20%E4%BF%9D%E8%AD%B7%20%E6%A8%A1%E7%B5%84) | 1 | 待查 | 要有 B+、B−、OUT+、OUT− 四個焊點，約 28 × 17 mm |
| [10k 貼片電阻，0603](https://shopee.tw/search?keyword=0603%20%E8%B2%BC%E7%89%87%E9%9B%BB%E9%98%BB%2010K) | 幾顆 | 待查 | 換掉 TP4056 的電流設定電阻。尺寸看實物 |
| [3.7 V 小鋰電池，120 mAh 以上](https://shopee.tw/search?keyword=3.7V%20150mAh%20%E9%8B%B0%E9%9B%BB%E6%B1%A0%20%E4%BF%9D%E8%AD%B7%E6%9D%BF) | 1 | 待查 | 最大 20 × 24 × 6 mm，要有保護板。放電能力要夠伺服馬達使用 |
| [JST XH 2.5 mm 3P 公座與母頭線](https://shopee.tw/search?keyword=JST%20XH2.54%203P%20%E5%85%AC%E5%BA%A7%20%E7%AB%AF%E5%AD%90%E7%B7%9A) | 2 組 | 待查 | 回收輸出，任務板用**臥式（彎腳）**公座。賣場常寫成 XH2.54 |
| [5 V 升壓 U3V16F5](https://www.pololu.com/product/4941) | 1 | 待查 | 伺服馬達要 5 V 時才買 |
| 1N5819；220 Ω、1k、10k、100k 電阻；100 nF；220 µF 10 V 電容（直徑 6.3 mm）；2N3904；紅色 LED | 2；1、3、5、1；1；2；1；1 | – | 含主板 D2、D4 與酬載板 C2 |
| [磁力計模組，五腳](https://shopee.tw/search?keyword=QMC5883L%20%E7%A3%81%E5%8A%9B%E8%A8%88%20%E6%A8%A1%E7%B5%84) | 選配 | 待查 | 最大 13.5 × 11 mm。還沒有程式，可以先不買 |

不要買 e-match。

## 8. 密封航電艙

| 零件 | 數量 | 說明 |
|---|---|---|
| PETG 線材 | 約 200 g | 含試片與介面件 |
| O 形環 JIS B 2401 **G35**（內徑 34.4、線徑 3.1 mm） | 4 | 兩條裝上，兩條備用 |
| M3 熱壓銅螺母，外徑約 4.2 mm、長 5 mm | 12 | 買到後量外徑，改孔徑再印 |
| M3 × 8 沉頭螺絲，不鏽鋼 | 12 | 艙蓋 3 顆、介面件每個 4 顆 |
| M2 自攻螺絲、小束帶 | 各 1 包 | 內部骨架 |
| M12 × 1.5 **高流量**防水透氣閥 | 2 | 看規格的流量，要 4000 mL/min（70 mbar）以上。同樣是 M12，一般型只有約 450。參考 GORE PMF100585 |
| M12 × 1.5 絲攻 | 1 | 艙蓋攻牙 |
| 環氧樹脂、矽脂 | 各 1 | 灌線孔、塗艙體；潤滑 O 形環 |

價格都還沒查。**先買做試片要用的**：線材、O 形環、銅螺母、螺絲、環氧樹脂與矽脂。

## 9. 先不要買

- **LoRa 天線**：頻段要等 Q08。套件附的天線只適合測試。
- **空中的 LoRa 軟板天線、防水接頭與防水開關**：型號待決。密封艙不用 SMA 延長線。

## 10. 不要買錯

- **LSM6DSO 不是 LSM6DSO32**，少了「32」的最大只有 ±16 g。
- MPU6500、QMI8658、GY-87、BMX055、BNO055 也只有 ±16 g，只能練習，不能上箭。
- SX1278（Ra-01、Ra-02）是 433 MHz，和目前規劃的頻段不同。
- KY-012 蜂鳴器模組有三支腳，和板子的兩腳孔位不合。

## 到貨後

1. 先對照板上印字與[腳位表](../hardware/p1b-perfboard/README.md)，**特別是 BMP280**，順序不同就不要焊。
2. 量尺寸，更新 [params.py](../mechanical/avionics-capsule/params.py)。
3. 秤重，填入 [weight-budget.csv](weight-budget.csv)。
