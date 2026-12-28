#pragma once

// 複製成同資料夾的 radio_local.h 再修改；radio_local.h 已列入 .gitignore。
//
// 填頻率之前：
// 1. 先向通訊組確認 Q08（NCC 對頻段、功率、占用時間的規定）已有結論。
// 2. 先接好天線。沒接天線就發射可能損壞無線電晶片。
// 單位是 Hz（1 MHz = 1000000 Hz）。0 代表完全不啟動無線電。
#define LORA_FREQUENCY_HZ 0UL
#define LORA_TX_POWER_DBM -9
