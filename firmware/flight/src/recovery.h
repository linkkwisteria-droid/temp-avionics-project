#pragma once
#include <stdint.h>

#include "state_machine.h"

// 任務板上回收輸出的腳位控制。沒有 recovery_local.h 時只讀偵測輸入，不會有任何輸出。
namespace recovery {

// 必須是 setup() 的第一行：越早把腳位固定在關閉越好。
void begin();

// 狀態機每更新一次就呼叫一次。
void update(uint32_t nowMs, const avionics::StateMachine& stateMachine);

// 偵測開關是否閉合。只用來記錄，不參與要不要開傘的判斷。
bool detectClosed();

}  // namespace recovery
