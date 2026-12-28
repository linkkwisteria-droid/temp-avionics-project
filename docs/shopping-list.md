# 採購清單（暫定）

第 1–3 節是空中航電與地面 LoRa 板，第 4–6 節是地面控制站、雲台與錄影酬載。數量以**一套空中加一套地面**計算。完整零件與狀態見 [bom.csv](bom.csv)，電路見 [P1b 洞洞板](../hardware/p1b-perfboard/README.md)。

價格是 2026-12-29 看到的，下單前要再確認價格、庫存與規格。零件仍是「暫定」，買之前先問過組長。

## 1. 模組與洞洞板（蝦皮賣場）

| 零件 | 要選的規格 | 數量 | 單價 NT$ |
|---|---|---|---|
| [GPS NEO-M8N](https://shopee.tw/product/405745673/22359742356) | 8M 板載天線帶排針 | 1 | 252 |
| [BMP280 氣壓計](https://shopee.tw/product/405745673/12763534688) | GY-BMP280-3.3 | 2（1 備用） | 15 |
| [迷你 microSD 模組](https://shopee.tw/product/40164091/46919132726) | 3.3 V、不焊排針 | 2（1 備用） | 6 |
| [雙面洞洞板](https://shopee.tw/product/405745673/11211450268) | **4 × 6 cm** | 6（3 備用） | 看賣場 |

GPS、BMP280、洞洞板是同一家店，店名註明低於 80 元不出貨，可以一起買。

## 2. 主控與 IMU

| 零件 | 數量 | 價格與狀況 |
|---|---|---|
| XIAO ESP32S3 + Wio-SX1262，蝦皮分開買：[XIAO](https://shopee.tw/search?keyword=%E7%91%AA%E5%8F%AF%E5%B8%8C%E7%B6%AD%20XIAO%20ESP32S3)、[Wio-SX1262](https://shopee.tw/search?keyword=%E7%91%AA%E5%8F%AF%E5%B8%8C%E7%B6%AD%20Wio-SX1262%20XIAO)（瑪可希維，台中） | 各 2 | NT$249 + NT$199，2026-12-29 在蝦皮看到。要選**板對板接頭版** |
| [XIAO ESP32S3 + Wio-SX1262 套件（iCShop）](https://www.icshop.com.tw/products/368030801002) | 2 | 約 NT$550 一套，要確認是板對板接頭版 |
| LSM6DSO32 模組（Adafruit 4692）：[DigiKey](https://www.digikey.tw/en/products/detail/adafruit-industries-llc/4692/13250946) 或 [Adafruit](https://www.adafruit.com/product/4692) | 1 | US$12.50，未含運費；Adafruit 顯示缺貨 |

iCShop、DigiKey 與 Adafruit 的價格與庫存來自搜尋結果，沒有在店家頁面上確認。LSM6DSO32 較難買到，建議先處理。

> **注意**：套件出廠燒的是 Meshtastic 韌體。先用 USB 燒我們的韌體再使用。Q08 有結論前不要發射。

## 3. 小零件（搜尋連結，賣場未挑選）

| 零件 | 數量 | 用在哪裡 |
|---|---|---|
| [3 V 有源蜂鳴器，12 × 9.5 mm](https://shopee.tw/search?keyword=3V%20%E6%9C%89%E6%BA%90%E8%9C%82%E9%B3%B4%E5%99%A8%2012x9.5) | 2 | BZ1；電流要小於 30 mA |
| [2N3904 電晶體，TO-92](https://shopee.tw/search?keyword=2N3904%20TO-92) | 2 | Q1 |
| [1/4 W 電阻包](https://shopee.tw/search?keyword=1/4W%20%E9%9B%BB%E9%98%BB%E5%8C%85) | 1 包 | 220k ×2、10k ×3、1k ×2、330 Ω ×2 |
| [100 nF 陶瓷電容](https://shopee.tw/search?keyword=100nF%20%E9%99%B6%E7%93%B7%E9%9B%BB%E5%AE%B9%20104) | 2 | C1、C3 |
| [10 uF 直插積層陶瓷電容](https://shopee.tw/search?keyword=10uF%20%E7%9B%B4%E6%8F%92%20%E7%A9%8D%E5%B1%A4%E9%99%B6%E7%93%B7%E9%9B%BB%E5%AE%B9) | 2 | C2，每塊主控板一顆 |
| [3 mm LED](https://shopee.tw/search?keyword=3mm%20LED) | 1 包 | D1，另外拿來代替 e-match 做測試 |
| [3.7 V 500 mAh 鋰電池](https://shopee.tw/search?keyword=3.7V%20500mAh%20%E9%8B%B0%E9%9B%BB%E6%B1%A0%20%E4%BF%9D%E8%AD%B7%E6%9D%BF) | 1 | 要有保護板，不超過 30 × 36 × 6 mm |
| [小型搖頭開關](https://shopee.tw/search?keyword=%E5%B0%8F%E5%9E%8B%20%E6%90%96%E9%A0%AD%E9%96%8B%E9%97%9C) | 1 | 主開關 |
| [microSD 卡，32 GB 以下](https://shopee.tw/search?keyword=microSD%2032GB%20%E9%AB%98%E8%80%90%E7%94%A8) | 1 | 要實測能否與 LoRa 共用 SPI |
| [AWG30 絕緣細線](https://shopee.tw/search?keyword=AWG30%20OK%E7%B7%9A) | 1 捲 | 洞洞板接線 |
| [2.54 mm 排針與排母](https://shopee.tw/search?keyword=2.54mm%20%E6%8E%92%E9%87%9D%20%E6%8E%92%E6%AF%8D) | 1 包 | 排母只用在桌上測試 |
| [M2 螺絲與銅柱](https://shopee.tw/search?keyword=M2%20%E8%9E%BA%E7%B5%B2%20%E9%8A%85%E6%9F%B1) | 1 包 | 固定板子與 IMU |

> **主控建議換成 XIAO ESP32S3 Plus（待決，D01）。** 尺寸相同、可接同一片 Wio-SX1262，多出的腳位能給開傘介面與舵機用。[Seeed](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/) 標價 US$7.90。[蝦皮搜尋](https://shopee.tw/search?keyword=XIAO%20ESP32S3%20Plus)，**價格待查**。地面那塊用標準版就夠。

購物車裡的其他主控**不建議**用在空中：C3、C6 腳位更少；ESP32-S3 SuperMini 接上 LoRa 後不夠用；ESP-32S 開發板要經過降壓晶片，不能直接接 1S 電池。

## 4. 地面控制站

| 零件 | 數量 | 單價 NT$ | 說明 |
|---|---|---|---|
| ESP32-S3-DevKitC-1U-N8R8：[DigiKey](https://www.digikey.tw/en/products/detail/espressif-systems/ESP32-S3-DEVKITC-1U-N8R8/16162636)、[蝦皮搜尋](https://shopee.tw/search?keyword=ESP32-S3-DevKitC-1U%20N8R8) | 1 | 待查 | **「1U」是外接天線版。** 不是原廠板時，要核對排針間距 |
| [0.96 吋 OLED，SSD1306 I2C](https://shopee.tw/search?keyword=0.96%20OLED%20SSD1306%20I2C%204P) | 1 | 52 | 腳位順序 GND、VCC、SCL、SDA |
| [雙軸類比搖桿模組](https://shopee.tw/search?keyword=%E9%9B%99%E8%BB%B8%20%E6%90%96%E6%A1%BF%E6%A8%A1%E7%B5%84%20PS2) | 1 | 待查 | 接 3V3 |
| [12 mm 自復位按鈕](https://shopee.tw/search?keyword=12mm%20%E8%87%AA%E5%BE%A9%E4%BD%8D%20%E6%8C%89%E9%88%95%E9%96%8B%E9%97%9C) | 5 | 待查 | 常開 |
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
| 3.7 V 鋰電池，有保護板 | 1 | 看賣場 | 容量等實測電流後再決定；**不可和航電共用** |
| 小型開關、4 × 6 cm 洞洞板 | 各 1 | 看賣場 | |

標「待查」的是還沒看到價格，不是缺貨。蝦皮在查價途中要求人工驗證，所以沒有查完。

## 7. 開傘介面板（待安全審查，只做 LED 測試）

| 零件 | 數量 | 單價 NT$ | 說明 |
|---|---|---|---|
| [IRLZ44N，TO-220](https://shopee.tw/search?keyword=IRLZ44N%20TO-220) | 2 | 6–25 | **不是 IRFZ44N**。TeYuanTong 10 個 NT$60，傑森創工單顆 NT$25 |
| [JST XH 2.5 mm 2P 公座與母頭線](https://shopee.tw/search?keyword=JST%20XH2.54%202P%20%E5%85%AC%E5%BA%A7%20%E7%AB%AF%E5%AD%90%E7%B7%9A) | 2 組 | 待查 | 賣場常寫成 XH2.54 |
| [三腳 SPDT 搖頭開關](https://shopee.tw/search?keyword=SPDT%20%E6%90%96%E9%A0%AD%E9%96%8B%E9%97%9C%203%E8%85%B3%20ON-ON) | 1 | 待查 | 保險開關，選 ON-ON；最終型號要經安全審查 |
| 220 Ω、2.2k、10k 電阻，470 µF 10 V 以上電容，3 mm 紅色 LED | 1、1、4、1、1 | — | |
| PCA9685 16 路 PWM 模組（選配） | 1 | 100 | 需要三路以上舵機時才買 |

不要買 e-match。

## 8. 先不要買

- **LoRa 天線**：頻段要等 Q08。套件附的天線只適合測試。
- **列印線材與 M3 螺絲**：等結構組確認航電架。

## 9. 不要買錯

- **LSM6DSO 不是 LSM6DSO32**，少了「32」的最大只有 ±16 g。
- MPU6500、QMI8658、GY-87、BMX055、BNO055 也只有 ±16 g，只能練習，不能上箭。
- SX1278（Ra-01、Ra-02）是 433 MHz，和目前規劃的頻段不同。
- KY-012 蜂鳴器模組有三支腳，和板子的兩腳孔位不合。

## 到貨後

1. 先對照板上印字與[腳位表](../hardware/p1b-perfboard/README.md)，**特別是 BMP280**，順序不同就不要焊。
2. 量尺寸，更新 [params.py](../mechanical/p1b-enclosure/params.py)。
3. 秤重，填入 [weight-budget.csv](weight-budget.csv)。
