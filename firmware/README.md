# 韌體

| 資料夾 | 內容 |
|---|---|
| `flight/` | 空中端。目前每秒送一包**模擬**遙測，沒有點火或開傘輸出 |
| `ground/` | 地面端。收 LoRa，從 USB 印出 |
| `lib/avionics_core/` | 不依賴硬體：封包、CRC、狀態機、單位換算 |
| `lib/lora_link/` | 腳位、LoRa 設定與收發 |
| `tests/` | 在電腦上跑的單元測試 |

## 安裝

用 VS Code 安裝 PlatformIO IDE 擴充套件，或執行 `pip install platformio`。第一次編譯會下載工具鏈，可能要很久，建議先在宿舍或社辦完成。

## 編譯與燒錄

在 repo 最上層執行：

```
pio run -d firmware/flight                 # 只編譯
pio run -d firmware/flight -t upload       # 燒錄
pio device monitor -b 115200               # 看輸出
```

地面端把 `flight` 換成 `ground`。

## 啟用 LoRa

預設頻率為 0，不啟動無線電。空中端仍會從 USB 印出資料，所以一塊板子就能練習。

1. 先確認通訊組已完成 Q08 查證。
2. 複製 `lib/lora_link/src/radio_local.example.h`，改名為 `radio_local.h`。
3. 填入頻率與功率。兩塊板子的頻率要相同。
4. **先接好天線**，再重新編譯燒錄。

`radio_local.h` 不會進 repo。

## 單元測試

```
pio test -d firmware/tests
```

需要電腦上有 `g++`。Windows 沒有內建，可以安裝 [WinLibs](https://winlibs.com/) 並把 `bin` 資料夾加入 PATH；不想安裝也沒關係，開 PR 後 CI 會幫你跑。
