#pragma once

// 複製成同資料夾的 radio_local.h 再修改；radio_local.h 已列入 .gitignore。
//
// 填頻率之前：
// 1. 先向通訊組確認 Q08（NCC 對頻段、功率、占用時間的規定）已有結論。
// 2. 先接好天線。沒接天線就發射可能損壞無線電晶片。
// 單位是 Hz（1 MHz = 1000000 Hz）。0 代表完全不啟動無線電。
#define LORA_FREQUENCY_HZ 0UL
#define LORA_TX_POWER_DBM -9
// 125000：只能用 -9 dBm 桌上測試。500000：飛行用的候選設定。空中與地面要一樣。
#define LORA_BANDWIDTH_HZ 125000UL

// 無線指令（GO / NO-GO 與設定）的密碼。火箭和地面站要相同，每支火箭用不同的密碼。
// 自己產生：python -c "import secrets;print(','.join(map(hex,secrets.token_bytes(16))))"
// 全部是 0 就關閉無線指令。真正的密碼只能放在 radio_local.h。
#define LORA_COMMAND_KEY {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
