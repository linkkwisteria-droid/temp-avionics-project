# 開傘介面（草案）

> **只准接 LED 或燈泡。** 還沒有通過安全審查，腳位（Q03）與通道數（Q07）**待決**，沒有任何實機測試。
> 航電第一次飛行只當記錄器，開傘由已驗證的既有系統負責。先讀 [SAFETY.md](../SAFETY.md)。

## 有什麼

- **一個開傘輸出**：IRLZ44N 切換，e-match 用 JST XH 2P 插座。
- **三個舵機輸出**：3 腳排針（訊號、電源、地），給之後用舵機釋放降落傘。**目前沒有程式**。
- 原理圖：[PDF](../hardware/p1b-perfboard/exports/p1b-recovery-schematic.pdf)、接線：[PDF](../hardware/p1b-perfboard/exports/p1b-recovery-wiring.pdf)、[CSV](../hardware/p1b-perfboard/exports/p1b-recovery-wiring.csv)

![開傘介面板](../hardware/p1b-perfboard/exports/p1b-recovery-3d.png)

## 電路怎麼保護

```mermaid
flowchart LR
  B["點火電池"] --> S{"保險開關 SW2"}
  S -- "ARMED" --> E["e-match 插座 J11"]
  S -. "SAFE：電池切斷，插座短路" .-> E
  E --> Q["IRLZ44N"]
  Q --> G["GND"]
  M["主控 RECOVERY_FIRE"] -- "220 Ω" --> Q
  R["10k 下拉"] --- Q
```

| 做法 | 防止什麼 |
|---|---|
| 保險開關在電池與插座之間，SAFE 時切斷電池並短路插座 | 軟體或 MOSFET 壞掉時誤動作 |
| 閘極 10k 下拉 | 主控沒電、重開機、斷線時誤開 |
| 點火電池獨立 | 點火瞬間的壓降讓主控重開機 |
| 全板只有 e-match 用 JST，電池用焊的 | 插錯插座 |
| 紅色 LED D2 | 顯示 ARMED 而且插座兩端有接通。電流不到 1 mA |

**D2 亮著只代表線路通，不代表安全。** 要接任何東西前，先切到 SAFE 並確認 D2 熄滅。

### IRLZ44N 的限制

主控只輸出 3.3 V。[Infineon 規格書](https://www.infineon.com/dgdl/irlz44npbf.pdf?fileId=5546d462533600a40153567217c32725)只保證閘極 4 V 以上的導通電阻，**沒有保證 3.3 V**。典型曲線顯示足夠一般 e-match 使用，但**每一顆都要實測**：用燈泡或功率電阻當負載，量 MOSFET 兩端壓降。

腳位正面由左到右是 G、D、S。**IRFZ44N 不能代替**，它需要約 10 V 的閘極電壓。

### JST XH

[JST XH](https://www.jst-mfg.com/product/pdf/eng/eXH.pdf) 腳距 2.5 mm，配 AWG22 線時額定 3 A。e-match 的實際電流要由推進組提供，**待驗證**。

## 接線

點火電池、保險開關、Q2、插座與它們的 GND 用 **AWG22**，不可用洞洞板常用的 AWG30。R9 要焊在 Q2 旁邊。

## 腳位建議（待決 Q03、Q07）

| 訊號 | 標準版 XIAO | XIAO ESP32S3 Plus |
|---|---|---|
| RECOVERY_FIRE | D0（GPIO1），要拆主板 R1、R2、C1 | 同左，電池改由 GPIO10 量 |
| SERVO1、2、3 | 沒有腳位 | D19（GPIO11）、D18（GPIO12）、D17（GPIO13） |

ESP32-S3 [規格書](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf)寫明 GPIO1 與 GPIO11–13 上電時有約 60 µs 的**低電位**突波，不會打開 MOSFET。仍要用示波器確認。

**舵機電源**由 J12 另外供應 4.8–6 V。不可接 3V3，也不可和點火電池共用。需要更多路時，可以在主板的 I2C 加 PCA9685（16 路 PWM）；它和感測器共用匯流排，**不建議用來開傘**。

## 韌體怎麼判斷

預設編譯**沒有**開傘輸出。複製 `firmware/flight/include/recovery_local.example.h` 為 `recovery_local.h` 才會啟用。

全部符合才輸出**一次**：

1. 這次開機親眼經過 PAD → BOOST → COAST → DESCENT，沒有跳過。
2. 最高點超過設定的最低高度。
3. 自檢沒有失敗。
4. 滑行段不是因為逾時才結束。

輸出固定長度後關閉，並**鎖定到斷電**。`RESET` 不能解除。關閉由獨立計時器執行，主迴圈卡住也會關。

沒有任何無線路徑能影響輸出。

## 待決

| 問題 | 目前做法 | 誰決定 |
|---|---|---|
| 滑行段逾時（例如氣壓計壞掉）時要不要開傘 | 不輸出 | 安全審查人、回收組 |
| 飛行中重開機後要不要恢復 | 不恢復，不輸出 | 安全審查人 |
| 輸出時間、最低高度 | 1 秒、15 m，都是假設 | 推進組、回收組 |
| 一個或兩個通道（Q07） | 一個 | 安全審查人 |
| 判定下降的門檻 | 沒改；建議值見[設計決策](design-decisions.md) | 安全審查人 |
| 用 e-match 或舵機 | 兩種接口都留 | 回收組 |

發動機的開傘氣體到不了上方的降落傘，所以沒有輸出就等於沒有開傘。**一定要有獨立的備援。**

## 桌上測試（只用 LED 或燈泡）

1. 不接點火電池。燒錄有開傘設定的韌體，`RECOVERY_BENCH_TEST` 設成 1，使用 `simulated` 版。
2. J11 接 LED 串 330 Ω（或小燈泡），J10 接**有限流的電源供應器**，不接鋰電池。
3. SW2 切到 SAFE：跑完整趟模擬，LED 都不能亮。
4. SW2 切到 ARMED：LED 只在進入 DESCENT 時亮一次，約 1 秒。
   用 LED 當負載時，它會和 D2 串聯，電壓不夠，D2 可能不亮。要測試 D2 請改用小燈泡。
5. 用示波器看閘極：開機、重置、燒錄、拔 USB 時都不能跳高。
6. 拔掉主控板，輸出仍要關閉。
7. 測完把 `RECOVERY_BENCH_TEST` 改回 0，或刪除 `recovery_local.h`。

結果記到[測試紀錄](test-log/README.md)，並附在 PR 的審查清單。
