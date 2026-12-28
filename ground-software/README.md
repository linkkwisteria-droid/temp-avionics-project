# 地面站電腦端程式

讀取地面板的 USB 輸出或重播檔，顯示數值並存檔。也能開啟網頁介面、控制地面雲台、分析飛行紀錄。**不會傳送任何指令給火箭。**

## 使用

需要 Python 3.10 以上。只用重播功能不必安裝套件；要接板子時先執行 `pip install -r requirements.txt`。

```
python -m ground_station --replay ../simulation/data/nominal_replay.txt --speed 5
python -m ground_station --port COM5
```

加上 `--web` 會開啟網頁介面：

```
python -m ground_station --replay ../simulation/data/nominal_replay.txt --web
python -m ground_station --port COM5 --web
```

網頁只有這台電腦能開。操作方法見[使用說明](../docs/user-manual.md)。

- COM 編號在 Windows 的「裝置管理員 → 連接埠」查看，Linux 通常是 `/dev/ttyACM0`。
- `--speed 0` 表示不等待，直接播完。
- 按 Ctrl+C 停止。

## 存下的檔案

每次執行會在 `logs/` 產生兩個檔案，不會覆蓋舊檔：
- `.txt`：收到的原始文字，可以再用 `--replay` 重播
- `.csv`：整理後的數值，可以用試算表打開

有圖傳時還會另外存影像。

## 飛行後分析

從 microSD 複製 `FLTnnnn.CSV` 後執行：

```
python -m flight_analysis FLT0001.CSV
```

會算出最高點、最大速度、各階段時間，並產生報告。

## 目前限制

- 文字模式在 USB 拔掉後會存檔並結束，不會自動重連。
- 還沒有接過實際的控制板。

## 測試

```
pip install -r requirements-dev.txt
python -m pytest
```
