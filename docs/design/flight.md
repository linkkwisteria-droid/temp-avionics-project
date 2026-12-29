# 空中航電

## 程式分工

```mermaid
flowchart LR
  S["sensors<br>IMU、氣壓、GPS"] --> F["AltitudeFilter<br>高度與速度"]
  F --> SM["StateMachine<br>飛行階段"]
  S --> SM
  SM --> LOG["flight_log<br>microSD，50 Hz"]
  SM --> T["telemetry_packet<br>LoRa 摘要"]
```

| 檔案 | 工作 |
|---|---|
| `firmware/flight/src/main.cpp` | 主迴圈：每 20 ms 跑一步 |
| `firmware/flight/src/real_sensors.cpp`、`simulated_sensors.cpp` | 同一個介面的兩種實作，編譯時二選一 |
| `firmware/flight/src/flight_log.cpp` | 寫 microSD |
| `firmware/lib/avionics_core/` | 不依賴硬體的計算，在電腦上就能測試 |
| `firmware/lib/lora_link/` | 腳位與 LoRa 收發 |

判斷飛行階段的程式不碰硬體，時間與感測值都由外面傳入。這樣同一份程式可以用模擬飛行反覆測試，不必每次都發射。

## 高度與速度

氣壓換算成相對發射架的高度，再用 α-β 濾波同時估計高度與速度。在地面時，基準氣壓會慢慢跟著天氣調整；進入 PAD 就固定，否則會把爬升當成天氣變化。

濾波會讓高度稍微落後。濾波係數是假設值，要用實測資料調整。

## UNO12 小火箭的一次飛行

來源與限制見 [simulation/README.md](../../simulation/README.md)。

| 事件 | 點火後時間 | 高度 |
|---|---|---|
| 離地 | 約 0.1 s | 0 m |
| 推力結束 | 約 0.85 s | 約 14 m |
| 最高點 | 約 3.5 s | 約 48 m（垂直、無風） |
| 落地 | 約 8.7 s | 0 m，約 11 m/s |

原設計檔有 15° 發射角與風，最高點約 42–44 m。最大加速度約 6 g，±32 g 的 IMU 有很大餘裕。

**整趟不到 9 秒，影響了兩件事：**

- 飛行中改成每 0.2 秒送一包。原本每秒一包，會完全漏掉推進段。
- 目前的門檻要到最高點後約 1.4 秒才判定下降，那時已掉了約 7 m。建議值在[設計決策](../design-decisions.md)。

## 還沒做的事

- 不用 USB 就能進入待發射。密封艙蓋上後接不到 USB，見[設計決策](../design-decisions.md)第 0 節。
- 重開機後恢復飛行狀態。
- 用 IMU 輔助判斷最高點（D04）。
- 飛行前把 GPS 設成 Airborne 模式的實機驗證。
