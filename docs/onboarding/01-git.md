# 第 1 課：Git 與第一個 PR

**學完會**：開分支、存 commit、送出 PR。

**準備**：GitHub 帳號、Git、VS Code。安裝方式見 [CONTRIBUTING.md](../../CONTRIBUTING.md)。

## 為什麼要用 Git

很多人同時改同一份程式時，用聊天軟體傳檔案很快就會搞不清楚哪個是最新版。Git 記住每次修改，改壞了也能回到之前。

## 練習

1. 把 repo clone 到自己的電腦。
2. 開分支：`git switch -c docs/hello-你的英文名`
3. 建立 `docs/onboarding/members/你的英文名.md`，寫兩行：想加入哪一組、想學什麼。**不要寫電話、學號等個人資料，暱稱也可以。**
4. 執行 `git status`，再執行 `git diff`。觀察哪一個會顯示新檔案。
5. `git add`、`git commit`、`git push`，然後開 PR。
6. 找一位同學互相審查，至少留一則具體的建議。

## 想一想

- 為什麼不直接改 `main`？
- 兩個人改了同一行會發生什麼事？可以和同學故意試一次。

**完成標準**：PR 已合併，而且你審查過別人的 PR。
