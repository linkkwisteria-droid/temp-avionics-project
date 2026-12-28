#ifdef AVIONICS_SIMULATED
#include "sensors.h"
#include "simulated_flight.h"
#include "units.h"

#include <math.h>

namespace sensors {

namespace {
// 測試用座標，不是真實發射場。
const int32_t kPadLatE7 = 230000000;
const int32_t kPadLonE7 = 1202000000;
}  // namespace

void begin() {}
bool simulated() { return true; }
void serviceGps(uint32_t) {}

Reading read(uint32_t nowMs) {
  const avionics::SimulatedSample s =
      avionics::simulatedFlightAt(nowMs % avionics::kSimulatedFlightLengthMs);
  Reading r = {};
  r.accelValid = r.pressureValid = true;
  r.accelG = r.accel[1] = s.accelG;
  // 用高度反推氣壓，讓後面的換算程式也真的跑過一遍。
  r.pressurePa = avionics::kSeaLevelPressurePa * powf(1.0f - s.altitudeM / 44330.77f, 5.255877f);
  r.temperatureC = 25.0f;
  return r;
}

GpsFix gps(uint32_t) { return {true, kPadLatE7, kPadLonE7, 0.0f, 10}; }

}  // namespace sensors
#endif
