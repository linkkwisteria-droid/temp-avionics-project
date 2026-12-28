#include "simulated_flight.h"

#include "units.h"

namespace avionics {

SimulatedSample simulatedFlightAt(uint32_t elapsedMs) {
  const float padS = 15.0f;
  const float boostS = 1.5f;
  const float boostAccel = 60.0f;   // m/s^2，已扣掉重力
  const float descentSpeed = 8.0f;  // m/s

  const float burnoutV = boostAccel * boostS;
  const float burnoutH = 0.5f * boostAccel * boostS * boostS;
  const float coastS = burnoutV / kStandardGravity;
  const float apogeeH = burnoutH + 0.5f * burnoutV * coastS;

  float t = elapsedMs / 1000.0f - padS;
  if (t < 0.0f) return {0.0f, 0.0f, 1.0f};
  if (t < boostS) {
    return {0.5f * boostAccel * t * t, boostAccel * t, metersPerSecond2ToG(boostAccel) + 1.0f};
  }
  t -= boostS;
  if (t < coastS) {
    // 沒有推力也忽略空氣阻力時，加速度計量到的是 0 g（自由落體），不是 -1 g。
    return {burnoutH + burnoutV * t - 0.5f * kStandardGravity * t * t,
            burnoutV - kStandardGravity * t, 0.0f};
  }
  t -= coastS;
  const float h = apogeeH - descentSpeed * t;
  if (h > 0.0f) return {h, -descentSpeed, 1.0f};
  return {0.0f, 0.0f, 1.0f};
}

}  // namespace avionics
