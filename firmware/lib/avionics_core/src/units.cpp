#include "units.h"

#include <math.h>

namespace avionics {

float metersPerSecond2ToG(float value) { return value / kStandardGravity; }
float gToMetersPerSecond2(float value) { return value * kStandardGravity; }

float pressureToAltitudeM(float pressurePa, float referencePa) {
  // 寫成 !(x > 0) 是因為 NaN 的任何比較都是 false，這樣 NaN 也會被擋下。
  if (!(pressurePa > 0.0f) || !(referencePa > 0.0f)) {
    return NAN;
  }
  return 44330.77f * (1.0f - powf(pressurePa / referencePa, 0.190263f));
}

int16_t toScaledInt16(float value, float scale) {
  const float scaled = value * scale;
  if (isnan(scaled)) return 0;  // 是否有效由封包的旗標表示
  if (scaled >= 32767.0f) return 32767;
  if (scaled <= -32768.0f) return -32768;
  return static_cast<int16_t>(lroundf(scaled));
}

}  // namespace avionics
