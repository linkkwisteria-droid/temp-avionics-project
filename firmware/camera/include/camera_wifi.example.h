#pragma once
// 複製成 camera_wifi.h 再修改。camera_wifi.h 不會進 repo。
// 沒有這個檔案時只錄影，不開 WiFi、不發射任何訊號（這是預設）。
//
// 開啟前先確認：
// 1. 團隊已同意飛行中使用 WiFi（和 D02 的現行決定不同，見 docs/design-decisions.md）。
// 2. 發射場規則允許，且法規問題已有結論。
// 名稱與密碼要和 firmware/control/include/ground_wifi.h 相同。
#define CAMERA_WIFI_SSID "NCKU-ISP-GROUND"
#define CAMERA_WIFI_PASSWORD "change-me"
