# 飛行模擬

產生含雜訊的模擬飛行，讓狀態機與地面站不必等首飛就能測試。

## 結構

```
simulation/
├── flight_sim.py          模擬程式，執行後更新 data/
├── data/                  產生的模擬資料，不要手動修改
├── motors/                發動機推力曲線
├── openrocket/            和 OpenRocket 比對用的程式與結果
├── tests/                 自動測試
└── pytest.ini             測試設定
```

## 產生資料

```
python simulation/flight_sim.py
```

| 輸出 | 用途 |
|---|---|
| `data/nominal_flight.csv` | 50 Hz 感測值與真實階段，給狀態機測試 |
| `data/nominal_replay.txt` | 遙測文字，速率和韌體相同（飛行中 5 Hz），給電腦端程式重播 |

## 資料來源

推力與火箭參數來自社內另一個設計專案 `avionics-small-1151`：

| 項目 | 數值 |
|---|---|
| 推力曲線 | `motors/UNO-12_R_processed.eng`，總衝約 20.9 N·s、峰值約 40.6 N |
| 起飛重量 | 0.680 kg，含 80 g 航電 |
| 箭身直徑 | 56 mm |

**這些數字還沒有由推進組與結構組確認（Q01、Q02）。** `.eng` 檔把推進劑重量寫成和馬達總重一樣的 0.172 kg，不合理，要請推進組確認。

## 和 OpenRocket 比對

| | 本模擬 | OpenRocket 24.12（垂直、無風） |
|---|---|---|
| 最高點 | 約 48 m | 48.0 m |

`openrocket/RunOpenRocket.java` 可以不開視窗執行 OpenRocket，把結果寫成 CSV。需要 Java 與 OpenRocket 的 jar：

```
javac -encoding UTF-8 -d build -cp OpenRocket-24.12.jar simulation/openrocket/RunOpenRocket.java
java -Djava.awt.headless=true -cp "OpenRocket-24.12.jar;build" RunOpenRocket 火箭.ork 馬達.eng 輸出.csv 0 0
```

最後兩個數字是發射角度與風速（m/s）。Linux 與 macOS 把 `;` 改成 `:`。設計檔原本的 15°、6.5 m/s 算出約 42.5 m。

## 簡化了什麼

- 只算垂直方向，沒有風、傾斜或旋轉。
- 阻力係數固定，大氣密度不隨高度變化。
- 最高點立刻開傘，沒有開傘衝擊與氣壓擾動。
- 雜訊大小是假設的，還沒有用真實感測器校正。

所以通過這裡的測試，只代表基本邏輯正確，**不代表可以飛行**。

修改模擬後要重新產生資料並一起 commit。亂數種子固定，所以同樣的設定會得到同樣的資料。
