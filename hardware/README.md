# 電路

放原理圖與 PCB。目前沒有檔案。

**開始主板設計的條件**
- Q03（腳位不足）有結論，且 [interfaces.md](../docs/interfaces.md) 的腳位表定案。
- Q07（開傘通道數）有結論。

依年度計畫，P1a 用麵包板，P1b 用洞洞板，P1d 才做訂製 PCB。

**已定原則**：回收介面在下層、IMU 鎖在主板（D11）；雙層板用排針導電、M2 銅柱固定（D12）；保險開關實體切斷點火電路（D10）。

點火相關電路一律依 [SAFETY.md](../SAFETY.md) 審查。

**繳交內容**：原始設計檔、PDF 原理圖、BOM 更新、實際秤重（填入 [weight-budget.csv](../docs/weight-budget.csv)）。
