# 電路

| 位置 | 內容 | 狀態 |
|---|---|---|
| [p1a-breadboard/](p1a-breadboard/) | P1a 麵包板接線圖（KiCad 10） | 暫定，尚未接過實物 |
| [p1b-perfboard/](p1b-perfboard/README.md) | P1b 六塊洞洞板的原理圖與雙面接線（KiCad 10） | 草稿，尚未接過實物 |

P1a 圖上的主控仍是 XIAO。現在的空中韌體是給 Heltec 用的，**不能直接燒到這張圖的電路**，見[介面定義 1.5](../docs/interfaces.md)。

沒有安裝 KiCad 時，直接看 [PDF](p1a-breadboard/exports/p1a-breadboard.pdf)。

## P1a 麵包板接線圖

包含主控與 LoRa、IMU、氣壓計、GPS、電池電壓量測、LED、蜂鳴器。**沒有任何點火或開傘電路。**

模組用方塊表示，腳名是訊號名稱，**不代表實物的排列順序**。接線時以板子上的絲印為準。

### 第一次接線

1. 不接電池，先不接任何模組。用 USB 接 XIAO，確認電腦抓得到。
2. 拔掉 USB，接上 3V3、GND 與**一個**模組。
3. 用電表確認 3V3 與 GND 沒有短路，再接回 USB。
4. 掃描 I2C 位址，正常後斷電，再加下一個模組。預期 IMU 為 `0x6A`、氣壓計為 `0x77`；不同就看模組的位址跳線。
5. 最後才接電池。先用電表確認電池正負極，再對照 XIAO 背面的 BAT 標示。**接反可能燒毀板子。**
6. LoRa 發射前先接天線，並確認 Q08 已有結論。

### 修改接線圖

1. 改 `.kicad_sch`，執行 ERC，必須是 0 錯誤。
2. 重新匯出 PDF 與 SVG 到 `exports/`。
3. 腳位有變時，同一個 PR 更新 [interfaces.md](../docs/interfaces.md)。

## 主板

P1b 主板只拉出腳位與電源，開傘電路在可更換的[任務板草案](../docs/recovery-interface.md)上，未通過審查前只准接 LED、燈泡或沒有負載的伺服馬達。它不是這裡說的正式主板。空中四塊板 rev 0.6 配合[密封航電艙](../mechanical/avionics-capsule/README.md)的尺寸。

**開始正式主板（含開傘）設計的條件**
- Q03（腳位不足）有結論，且正式腳位表定案。
- Q07（開傘通道數）有結論。

依年度計畫，P1a 用麵包板，P1b 用洞洞板，P1d 才做訂製 PCB。

**已定原則**：回收介面在下層、IMU 鎖在主板（D11）；雙層板用排針導電、M2 銅柱固定（D12）；P1b 的做法不同，見[變更建議](../docs/design-decisions.md)；保險開關實體切斷點火電路（D10）。

點火相關電路一律依 [SAFETY.md](../SAFETY.md) 審查。

**繳交內容**：原始設計檔、PDF 原理圖、BOM 更新、實際秤重（填入 [weight-budget.csv](../docs/weight-budget.csv)）。
