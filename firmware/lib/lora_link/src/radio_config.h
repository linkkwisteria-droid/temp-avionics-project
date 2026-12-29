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
// 只能填 125000 或 500000。空中與地面要一樣。
#ifndef LORA_BANDWIDTH_HZ
#define LORA_BANDWIDTH_HZ 125000UL
#endif

// 編譯時就擋下明顯不對的設定。通過檢查不代表合法，天線增益與場地仍要由人確認。
// 規定整理在 docs/design-decisions.md 第 8 節。
#if LORA_BANDWIDTH_HZ != 125000 && LORA_BANDWIDTH_HZ != 500000
#error "LORA_BANDWIDTH_HZ must be 125000 or 500000"
#endif
#if LORA_BANDWIDTH_HZ < 500000 && LORA_TX_POWER_DBM > -9
#error "125 kHz fixed frequency is for -9 dBm bench tests only; use 500000 for more power"
#endif
#if LORA_TX_POWER_DBM < -9 || LORA_TX_POWER_DBM > 22
#error "SX1262 output power must be -9 to 22 dBm"
#endif
// 整個訊號都要在 920-925 MHz 內，所以中心頻率要離邊界至少半個頻寬。
#if LORA_FREQUENCY_HZ != 0 && (LORA_FREQUENCY_HZ < 920000000 + LORA_BANDWIDTH_HZ / 2 || \
                               LORA_FREQUENCY_HZ > 925000000 - LORA_BANDWIDTH_HZ / 2)
#error "LoRa signal must stay inside 920-925 MHz"
#endif

// 無線指令的密碼，16 個數字。全部是 0 = 不接受也不送出任何指令。
#ifndef LORA_COMMAND_KEY
#define LORA_COMMAND_KEY {0}
#endif

// 以下是開發用暫定值，空中與地面必須完全相同才收得到。
const uint32_t kLoraBandwidthHz = LORA_BANDWIDTH_HZ;
const uint8_t kLoraSpreadingFactor = 7;
const uint8_t kLoraCodingRate = 5;      // 代表 4/5
const uint8_t kLoraPreambleLength = 8;

