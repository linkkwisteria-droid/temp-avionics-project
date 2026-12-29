#pragma once
#include <stdint.h>

#include "flight_state.h"
#include "sensors.h"

// 把完整資料存進 microSD（D08）。
namespace flight_log {

bool begin();
bool working();
void write(uint32_t nowMs, avionics::FlightState state, const sensors::Reading& r, float altitudeM,
           float velocityMps, const sensors::GpsFix& fix, uint16_t batteryMv, bool detectClosed);

}  // namespace flight_log
