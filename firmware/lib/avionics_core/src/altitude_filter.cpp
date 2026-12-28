#include "altitude_filter.h"

namespace avionics {

void AltitudeFilter::update(float altitudeM, float dtS) {
  if (!ready_ || dtS <= 0.0f) {
    // 第一筆沒有前值可比，直接採用，避免從 0 慢慢爬上來。
    if (!ready_) v_ = 0.0f;
    h_ = altitudeM;
    ready_ = true;
    return;
  }
  const float predicted = h_ + v_ * dtS;
  const float error = altitudeM - predicted;
  h_ = predicted + alpha_ * error;
  v_ += beta_ * error / dtS;
}

}  // namespace avionics
