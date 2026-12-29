#pragma once
#include <stdint.h>

// 用 WiFi 下載飛行紀錄、刪除舊檔。平常完全關閉，只有收到 LoRa 指令才打開。
// 這裡只碰記憶卡，沒有任何功能可以改設定、進入待發射或控制輸出。
namespace wifi_files {

// 沒有設定名稱與密碼，或啟動失敗時回傳 false。
bool start(uint32_t nowMs);
void stop();
bool active();

// 每次 loop() 都要呼叫。allowed 是 false（待發射與飛行中）或太久沒人用時會自動關閉。
void service(uint32_t nowMs, bool allowed);

}  // namespace wifi_files
