# 地面站電腦端程式

讀取地面板的 USB 輸出或重播檔，顯示數值並存檔。只接收，不會傳送指令給火箭。

## 使用

需要 Python 3.10 以上。只用重播功能不必安裝套件；要接板子時先執行 `pip install -r requirements.txt`。

```
python -m ground_station --replay ../simulation/data/nominal_replay.txt --speed 5
python -m ground_station --port COM5
```

- COM 編號在 Windows 的「裝置管理員 → 連接埠」查看，Linux 通常是 `/dev/ttyACM0`。
- `--speed 0` 表示不等待，直接播完。
- 按 Ctrl+C 停止。

## 存下的檔案

每次執行會在 `logs/` 產生兩個檔案，不會覆蓋舊檔：
- `.txt`：收到的原始文字，可以再用 `--replay` 重播
- `.csv`：整理後的數值，可以用試算表打開

## 目前限制

- USB 拔掉後程式會存檔並結束，不會自動重連。
- 只有文字介面，還沒有斷訊警示與圖表。

## 測試

```
pip install -r requirements-dev.txt
python -m pytest
```
