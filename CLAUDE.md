# 給 Claude 的共用規則

NCKU ISP 通用火箭航電。主要貢獻者是大一新生。

## 開始前
- 先讀 `docs/design-decisions.md` 與 `docs/interfaces.md` 再改程式。碰到點火、狀態機或供電時，再讀 `SAFETY.md`。
- 「暫定」與「待決」不可寫成已確定。要改已定決策時，先提出建議，不要直接改。

## 安全（不可違反）
- 點火輸出預設關閉，開機、重啟、看門狗重置後都保持關閉。不得從無線端觸發點火。
- 點火相關變更不得自行合併。PR 要標 `safety-review`，並列出 `SAFETY.md` 的人工審查清單。
- 不協助推進劑或發動機製作，不加入第二節點火功能。
- 測試步驟只能使用 LED 或燈泡代替 e-match。

## 介面與規格
- 修改封包、腳位或狀態機介面，必須在同一個 PR 更新 `docs/interfaces.md` 與測試。
- 不猜測規格。以原廠文件為準並附連結；查不到就標「待驗證」。
- WiFi 密碼與金鑰不得進 repo，只提供 `*.example.h` 範例檔。
- LoRa 頻率預設為 0（不發射）。Q08 有結論前不要改這個預設。

## 文件
- 這是示範專案，不會直接實作；教學文件在其他專案。
- **同一類內容只寫在一份，不新增說明文件**：安全 `SAFETY.md`、操作 `docs/user-manual.md`、製造與測試 `docs/build-manual.md`、決策與待討論 `docs/design-decisions.md`、腳位與設計 `docs/interfaces.md`、專案簡介與時程 `README.md`（保持簡短）。

## 寫法
- 說明用繁體中文，程式碼識別字與 commit 用英文。
- 註解讓大一新生看得懂「為什麼」，不必逐行翻譯程式。
- 可以不依賴硬體的邏輯放 `firmware/lib/avionics_core`，並加上單元測試。
- 在分支上工作，小 commit，用 PR 合併，不直接推到 `main`。
- 回報時分開寫「已用軟體測試」與「需要人用硬體測試」。

## 指令
```
pio test -d firmware/tests                 # C++ 單元測試（電腦上需有 g++）
pio run -d firmware/flight                 # 編譯空中韌體
pio run -d firmware/ground                 # 編譯地面 LoRa 板韌體
pio run -d firmware/control                # 編譯地面控制板韌體
pio run -d firmware/camera                 # 編譯錄影酬載韌體
python simulation/flight_sim.py            # 重新產生模擬資料
cd simulation && python -m pytest
cd ground-software && python -m pytest
cd ground-software && python -m flight_analysis FLT0001.CSV   # 飛行後分析
python mechanical/avionics-capsule/capsule.py   # 重新產生密封艙並檢查（需要 CadQuery）
```
