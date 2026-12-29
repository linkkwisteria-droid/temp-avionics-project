#pragma once
#include <stdint.h>

namespace avionics {

const float kStandardGravity = 9.80665f;       // m/s^2
const float kSeaLevelPressurePa = 101325.0f;   // 標準大氣，不是當天實際氣壓

float metersPerSecond2ToG(float value);
float gToMetersPerSecond2(float value);

// 由氣壓換算高度（標準大氣公式，約 11 km 以下適用）。
// 想要「離地高度」時，把 referencePa 設成在發射架上量到的氣壓，
// 這樣天氣造成的氣壓變化就不會變成高度誤差。
// 氣壓不合理（<= 0 或非數字）時回傳 NaN。
float pressureToAltitudeM(float pressurePa, float referencePa);

// 把實數放大後存成 int16。超出範圍時停在最大或最小值，
// 不讓它溢位：溢位會讓 3300 m 突然變成負的高度。
int16_t toScaledInt16(float value, float scale);

}  // namespace avionics
