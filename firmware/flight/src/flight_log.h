#pragma once
#include <stdint.h>

#include "flight_state.h"
#include "sensors.h"

// 把完整資料存進 microSD（D08）。
namespace flight_log {

bool begin();
bool working();
bool mounted();  // 記憶卡有回應；寫滿而停止記錄時仍是 true
const char* currentName();  // 正在記錄的檔名，沒有就是空字串
void flush();
void write(uint32_t nowMs, avionics::FlightState state, const sensors::Reading& r, float altitudeM,
           float velocityMps, const sensors::GpsFix& fix, uint16_t batteryMv, bool detectClosed);

}  // namespace flight_log
