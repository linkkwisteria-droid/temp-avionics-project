# 韌體

火箭、地面與錄影酬載上所有板子的程式，用 PlatformIO 編譯。

## 結構

```
firmware/
├── flight/                空中主板
├── ground/                地面 LoRa 板
├── control/               地面控制板
├── camera/                錄影酬載
├── lib/                   多塊板子共用的程式庫
│   ├── avionics_core/     不碰硬體的計算與判斷
│   ├── lora_link/         腳位、LoRa 設定與收發
│   └── status_display/    Heltec 板上的螢幕
└── tests/                 在電腦上跑的單元測試
```

前四個資料夾各是一塊板子，可以單獨編譯。裡面的 `src/` 是程式，`platformio.ini` 是編譯設定，`include/`（`ground/` 沒有）放設定範例檔。

| 板子 | 工作 |
|---|---|
| `flight/` | 讀感測器、判斷階段、存 microSD、送遙測、WiFi 下載。預設沒有回收輸出，見[任務板](../docs/build-manual.md#4-任務板) |
| `ground/` | 收 LoRa，顯示在螢幕、從 USB 印出，也送給控制板。四顆按鈕送 GO / NO-GO 與設定 |
| `control/` | 雲台、面板、OLED、WiFi 熱點、圖傳轉送 |
| `camera/` | 錄到 microSD，可選擇用 WiFi 傳預覽 |

### `flight/src/`

| 檔案 | 工作 |
|---|---|
| `main.cpp` | 主迴圈，從這裡開始看 |
| `sensors.h`、`real_sensors.cpp`、`simulated_sensors.cpp` | 感測器的共同介面，以及真實與模擬兩種版本 |
| `flight_log.*` | 寫入 microSD |
| `recovery.*` | 任務板的回收腳位。**點火相關，修改要經過安全審查** |
| `wifi_files.*`、`wifi_page.h` | 用 WiFi 下載與刪除紀錄 |

### `lib/avionics_core/src/`

| 檔案 | 工作 |
|---|---|
| `state_machine`、`flight_state`、`flight_config` | 飛行階段的判斷、編號與門檻 |
| `altitude_filter`、`units` | 高度與速度的計算、單位換算 |
| `telemetry_packet`、`telemetry_text`、`crc16` | 遙測封包、文字格式與檢查碼 |
| `command_link`、`siphash`、`ground_menu` | 無線指令、驗證碼與三顆按鈕的選單 |
| `recovery_output` | 開傘輸出的判斷。**點火相關，修改要經過安全審查** |
| `payload_link`、`payload_power`、`video_link` | 和酬載通訊、酬載電源、影像分塊 |
| `gimbal`、`gimbal_mode`、`debounce` | 追箭雲台與按鈕去彈跳 |
| `ubx`、`flight_log_name`、`simulated_flight` | GPS 設定、紀錄檔名檢查、模擬資料 |

**新程式放哪裡**：不碰硬體的放 `avionics_core`，並在 `tests/test/` 加測試；要碰腳位的放各板子的 `src/`。

## 安裝

用 VS Code 安裝 PlatformIO IDE 擴充套件，或執行 `pip install platformio`。第一次編譯會下載工具鏈，可能要很久，建議先在宿舍或社辦完成。

## 編譯與燒錄

在 repo 最上層執行：

```
pio run -d firmware/flight                 # 只編譯
pio run -d firmware/flight -t upload       # 燒錄
pio device monitor -b 115200               # 看輸出
```

其他板子把 `flight` 換成 `ground`、`control` 或 `camera`。`flight` 有兩種版本，**燒錄時要指定**：

```
pio run -d firmware/flight -e simulated -t upload   # 不接感測器，用模擬資料練習
pio run -d firmware/flight -e flight -t upload      # 接上真實感測器
```

真實版開機後停在 CONFIG。在序列埠監看視窗輸入 `PAD` 才會進入待發射，輸入 `RESET` 可以重來（飛行中無效）。`PAYLOAD ON`、`PAYLOAD OFF` 測試酬載電源，`QUALITY 數字` 設定錄影品質。這些是桌上測試用的 USB 指令。

## 啟用 LoRa

預設頻率為 0，不啟動無線電。空中端仍會從 USB 印出資料，所以一塊板子就能練習。

1. 先確認通訊組已完成 Q08 查證。
2. 複製 `lib/lora_link/src/radio_local.example.h`，改名為 `radio_local.h`。
3. 填入頻率與功率。兩塊板子的頻率要相同。
4. 要用 GO / NO-GO 與無線設定，再填 `LORA_COMMAND_KEY`。兩塊板子的密碼要相同，每支火箭用不同的密碼。沒填就關閉這個功能。**這部分還沒通過安全審查。**
5. **先接好天線**，再重新編譯燒錄。

`radio_local.h` 不會進 repo。

### 用兩塊空的 Heltec 練習 GO / NO-GO

不需要感測器與記憶卡。兩塊板**都接好天線、相距 1 公尺以上**再通電。

1. `radio_local.h` 填好頻率、最低功率（-9 dBm）與密碼。
2. 一塊燒 `flight` 的 `simulated` 版當火箭，另一塊燒 `ground` 並接上四顆按鈕。
3. 地面螢幕顯示 `READY` 後，用左、右、確認改 `BUZZER`，確認螢幕回覆 `ROCKET: OK`。
4. 按住 GO 2 秒，火箭變成 `PAD`、綠燈亮。**15 秒後**模擬火箭會自動起飛。
5. 重新通電再做一次，這次在 15 秒內按 NO-GO，火箭要回到 `CONFIG`，而且不會起飛。
6. 拔掉地面板天線**之前先斷電**。不可以沒接天線就發射。

這只是低功率桌上測試。125 kHz 不可以加大功率，程式會拒絕編譯；要加大功率得先改成 500 kHz 並確認規定，見 [LoRa 規定](../docs/design-decisions.md#8-lora-規定q08-查證草稿)。

## 啟用 WiFi

| 板子 | 複製這個檔案 | 沒有它時 |
|---|---|---|
| 控制板 | `control/include/ground_wifi.example.h` → `ground_wifi.h` | 沒有熱點，其他功能照常 |
| 火箭 | `flight/include/wifi_secrets.example.h` → `wifi_secrets.h` | 不能用 WiFi 下載紀錄，要開蓋拿記憶卡。有它時平常仍關閉，要用 LoRa 指令打開 |
| 錄影酬載 | `camera/include/camera_wifi.example.h` → `camera_wifi.h` | 只錄影，不發射任何訊號 |

密碼要改掉。錄影酬載的 WiFi 和 D02 有衝突，**團隊同意前不要在飛行中開啟**。

## 單元測試

```
pio test -d firmware/tests
```

需要電腦上有 `g++`。Windows 沒有內建，可以安裝 [WinLibs](https://winlibs.com/) 並把 `bin` 資料夾加入 PATH；不想安裝也沒關係，開 PR 後 CI 會幫你跑。
