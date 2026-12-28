#pragma once
#include <stdint.h>

#include "state_machine.h"

// 開傘輸出的腳位控制。沒有 recovery_local.h 時，所有函式都不做任何事。
namespace recovery {

// 必須是 setup() 的第一行：越早把腳位固定在關閉越好。
void begin();

// 狀態機每更新一次就呼叫一次。
void update(uint32_t nowMs, const avionics::StateMachine& stateMachine);

// 開傘輸出是否占用了原本量電池的腳位。
bool usesBatteryPin();

}  // namespace recovery
