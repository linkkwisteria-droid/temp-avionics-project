#pragma once

// 落地後用 WiFi 下載飛行紀錄、管理記憶卡。
// 複製成 wifi_secrets.h 再填入自己的值；wifi_secrets.h 已列入 .gitignore。
// 沒有這個檔案，或密碼還是 change-me 時，WiFi 永遠不會打開。
// 密碼至少 8 個字。真正的密碼絕對不要寫在這個範例檔。
#define WIFI_AP_SSID "NCKU-ISP-ROCKET"
#define WIFI_AP_PASSWORD "change-me"
