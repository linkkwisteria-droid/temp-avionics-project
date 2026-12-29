#pragma once
#include <stdint.h>

namespace avionics {

// 沒有感測器時用的假資料，讓韌體、無線電與電腦程式可以先串起來。
// 只是簡單公式，不代表任何真實火箭；較完整的模擬在 simulation/。
struct SimulatedSample {
  float altitudeM;
  float velocityMps;
  float accelG;
};

const uint32_t kSimulatedFlightLengthMs = 110000;

SimulatedSample simulatedFlightAt(uint32_t elapsedMs);

}  // namespace avionics
