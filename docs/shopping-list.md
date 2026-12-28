# P1b 採購清單（暫定）

數量以**一套空中加一套地面**計算。完整零件與狀態見 [bom.csv](bom.csv)，電路見 [P1b 洞洞板](../hardware/p1b-perfboard/README.md)。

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
| [XIAO ESP32S3 + Wio-SX1262 套件（iCShop）](https://www.icshop.com.tw/products/368030801002) | 2 | 約 NT$550 一套，要確認是板對板接頭版 |
| LSM6DSO32 模組（Adafruit 4692）：[DigiKey](https://www.digikey.tw/en/products/detail/adafruit-industries-llc/4692/13250946) 或 [Adafruit](https://www.adafruit.com/product/4692) | 1 | US$12.50，未含運費；Adafruit 顯示缺貨 |

這一節的價格與庫存來自搜尋結果，沒有在店家頁面上確認。LSM6DSO32 較難買到，建議先處理。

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

## 4. 先不要買

- **LoRa 天線**：頻段要等 Q08。套件附的天線只適合測試。
- **列印線材與 M3 螺絲**：等結構組確認航電架。

## 5. 不要買錯

- **LSM6DSO 不是 LSM6DSO32**，少了「32」的最大只有 ±16 g。
- MPU6500、QMI8658、GY-87、BMX055、BNO055 也只有 ±16 g，只能練習，不能上箭。
- SX1278（Ra-01、Ra-02）是 433 MHz，和目前規劃的頻段不同。
- KY-012 蜂鳴器模組有三支腳，和板子的兩腳孔位不合。

## 到貨後

1. 先對照板上印字與[腳位表](../hardware/p1b-perfboard/README.md)，**特別是 BMP280**，順序不同就不要焊。
2. 量尺寸，更新 [params.py](../mechanical/p1b-enclosure/params.py)。
3. 秤重，填入 [weight-budget.csv](weight-budget.csv)。
