# 怎麼貢獻

寫給沒用過 Git 的人。弄錯了幾乎都能救回來，放心練習。

## 先認識幾個詞

| 詞 | 意思 |
|---|---|
| repo | 整個專案資料夾，包含所有修改歷史 |
| commit | 一次存檔點，附一句說明 |
| 分支（branch） | 自己的草稿版本，不影響別人 |
| `main` | 大家共用的正式版本，不直接修改 |
| push | 把自己的 commit 上傳到 GitHub |
| PR（pull request） | 請大家檢查你的分支，通過後合併進 `main` |

## 第一次準備

1. 安裝 [Git](https://git-scm.com/downloads) 與 [VS Code](https://code.visualstudio.com/)。
2. 設定名字與信箱。它們會公開在每個 commit 上；不想公開信箱，可用 GitHub 提供的 noreply 信箱。
   ```
   git config --global user.name "你的名字"
   git config --global user.email "你的信箱"
   ```
3. 在 GitHub 的 repo 頁面按 **Code**，複製網址，再執行 `git clone 網址`。

## 每次修改的步驟

1. **選一個 issue**，留言說你要做，避免兩人重複。
2. **更新 `main` 並開新分支**：
   ```
   git switch main
   git pull
   git switch -c docs/fix-typo
   ```
   分支名稱用「類型/簡短英文」，例如 `feat/read-baro`、`fix/csv-header`。
3. **修改檔案**，一次只做一件事。
4. **看看改了什麼，再存成 commit**：
   ```
   git status
   git diff
   git add 檔案名稱
   git commit -m "docs: fix typo in onboarding"
   ```
5. **上傳**：`git push -u origin 分支名稱`
6. 到 GitHub 按 **Compare & pull request**，填完範本送出。
7. **等 CI 與審查**。要修改時，在同一個分支再 commit、push，PR 會自動更新。

### commit 訊息

用英文，開頭寫類型：

| 類型 | 用途 |
|---|---|
| `feat` | 新功能 |
| `fix` | 修正錯誤 |
| `docs` | 文件 |
| `test` | 測試 |
| `chore` | 設定與雜項 |

例如 `feat: read BMP390 pressure`。寫不出一句話時，通常代表一次改太多。

## 審查規則

- 一般 PR：至少一人核准，且 CI 通過。不要合併自己沒人看過的 PR。
- **點火相關 PR**：依 [SAFETY.md](SAFETY.md)，標 `safety-review`、兩人核准，作者不得合併。
- 改封包、腳位或狀態機介面：同一個 PR 要更新 [docs/interfaces.md](docs/interfaces.md) 與測試。
- 審查的人說明「為什麼」，對事不對人。看不懂就問，看不懂也代表說明需要改進。

## 絕對不要 commit

- WiFi 密碼、金鑰、token
- `radio_local.h`、`wifi_secrets.h`、`ground_wifi.h`、`camera_wifi.h`、`recovery_local.h`（已被 `.gitignore` 排除）
- 其他人的個人資料

**不小心上傳了密碼**：馬上告訴學長姐並更換密碼。之後再刪檔案也沒有用，歷史紀錄裡還看得到。

## 使用 AI 工具

可以使用，但你要看得懂並能解釋每一行。AI 給的規格一定要用原廠文件確認。[CLAUDE.md](CLAUDE.md) 是給 Claude 的規則。

## 常見狀況

| 狀況 | 怎麼辦 |
|---|---|
| 不小心在 `main` 改了，還沒 commit | `git switch -c 新分支名稱`，修改會一起帶過去 |
| commit 訊息打錯，還沒 push | `git commit --amend` |
| 出現 conflict | 兩人改了同一處。第一次遇到請找學長姐一起處理 |
| 完全搞不清楚 | 先執行 `git status`，截圖問人。不要用 `--force` |
