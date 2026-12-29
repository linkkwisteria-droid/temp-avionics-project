# 怎麼貢獻

## 流程

1. 從 `main` 開新分支，名稱用「類型/簡短英文」，例如 `feat/read-baro`。
2. 一次只做一件事，小 commit，訊息用英文：`feat`、`fix`、`docs`、`test`、`chore` 開頭，例如 `feat: read BMP390 pressure`。
3. 開 PR、填完範本，等 CI 與審查。**不直接推到 `main`**，不用 `--force`。

## 審查規則

- 一般 PR：至少一人核准，且 CI 通過。不要合併自己沒人看過的 PR。
- **點火相關 PR**：依 [SAFETY.md](SAFETY.md)，標 `safety-review`、兩人核准，作者不得合併。
- 改封包、腳位或狀態機介面：同一個 PR 要更新 [docs/interfaces.md](docs/interfaces.md) 與測試。
- 新的規格數字附原廠來源，查不到就標「待驗證」。

## 絕對不要 commit

- WiFi 密碼、金鑰、token
- `radio_local.h`、`wifi_secrets.h`、`ground_wifi.h`、`camera_wifi.h`、`recovery_local.h`（已被 `.gitignore` 排除）
- 其他人的個人資料。自己的信箱會公開在 commit 上，可用 GitHub 的 noreply 信箱

**不小心上傳了密碼**：馬上更換密碼並告訴負責人。刪檔案沒有用，歷史紀錄裡還看得到。

## 使用 AI 工具

可以使用，但你要看得懂並能解釋每一行。AI 給的規格一定要用原廠文件確認。[CLAUDE.md](CLAUDE.md) 是給 Claude 的規則。
