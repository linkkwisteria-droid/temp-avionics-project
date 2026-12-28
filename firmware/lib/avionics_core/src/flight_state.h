#pragma once
#include <stdint.h>

namespace avionics {

// 數字會放進遙測封包，所以不可以改順序；修改時要同步更新 docs/interfaces.md。
enum class FlightState : uint8_t {
  Boot = 0,
  SelfTest = 1,
  Config = 2,
  Pad = 3,
  Boost = 4,
  Coast = 5,
  Descent = 6,
  Landed = 7,
};

const uint8_t kFlightStateCount = 8;

const char* flightStateName(FlightState state);

}  // namespace avionics
