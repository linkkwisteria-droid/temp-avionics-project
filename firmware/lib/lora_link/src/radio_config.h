#pragma once
#include <stdint.h>

// 自己的設定放在 radio_local.h（從 radio_local.example.h 複製），它不會進 repo。
#if __has_include("radio_local.h")
#include "radio_local.h"
#endif

// 預設 0 = 無線電關閉。台灣的頻段、功率與占用時間規定還沒查證（Q08），
// 所以不提供「直接能發射」的預設值。
#ifndef LORA_FREQUENCY_HZ
#define LORA_FREQUENCY_HZ 0UL
#endif
#ifndef LORA_TX_POWER_DBM
#define LORA_TX_POWER_DBM -9
#endif

// 無線指令的密碼，16 個數字。全部是 0 = 不接受也不送出任何指令。
#ifndef LORA_COMMAND_KEY
#define LORA_COMMAND_KEY {0}
#endif

// 以下是開發用暫定值，空中與地面必須完全相同才收得到。
const uint32_t kLoraBandwidthHz = 125000;
const uint8_t kLoraSpreadingFactor = 7;
const uint8_t kLoraCodingRate = 5;      // 代表 4/5
const uint8_t kLoraPreambleLength = 8;

