# 第 2 課：Arduino 與 C++

**學完會**：編譯韌體、看序列埠輸出、改程式並跑測試。

**準備**：安裝 PlatformIO（見 [firmware/README.md](../../firmware/README.md)）。第一次下載很久，請在上課前完成。沒有板子也能做練習 A。

## 先懂兩件事

- `setup()` 開機時跑一次，`loop()` 一直重複跑。
- **不要用 `delay()` 等很久。** 等待時什麼都不能做，也就會漏掉感測資料。打開 `firmware/flight/src/main.cpp`，看它怎麼用 `millis()` 判斷「時間到了沒」。

## 練習 A：不用板子

1. 打開 `firmware/tests/test/test_units/test_main.cpp`。
2. 加一個測試：2 g 應該等於約 19.61 m/s²。
3. 執行 `pio test -d firmware/tests`。電腦沒有 g++ 的話，push 後看 CI 結果。
4. 故意把答案改錯，看看失敗訊息長怎樣，再改回來。

## 練習 B：需要板子

1. 燒錄空中韌體，用 `pio device monitor -b 115200` 看輸出。
2. 對照 [interfaces.md](../interfaces.md) 第 4 節，說出每一欄的意義。
3. 把 `kTelemetryPeriodMs` 從 1000 改成 500，觀察序號與時間的變化。
4. 改用電腦端程式顯示：`python -m ground_station --port COM5`（在 `ground-software` 資料夾執行，COM 編號換成你的）。

練習的修改不用送 PR，用 `git restore 檔案名稱` 還原。

## 想一想

`millis()` 約 49.7 天後會歸零。為什麼 `now - start >= period` 沒問題，`now >= start + period` 卻會出錯？

**完成標準**：能向同學解釋 `loop()` 裡的每個 `if` 在等什麼。
