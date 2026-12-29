#pragma once
#include <stdint.h>

namespace avionics {

// alpha-beta 濾波：由帶雜訊的高度估計平滑高度與垂直速度。
// 直接用「高度差除以時間」會把氣壓雜訊放大，速度會亂跳。
class AltitudeFilter {
 public:
  // alpha、beta 越大反應越快，但雜訊也越多。目前是開發用假設值，要用實測資料調整。
  AltitudeFilter(float alpha, float beta) : alpha_(alpha), beta_(beta), ready_(false), h_(0), v_(0) {}

  void reset() { ready_ = false; }
  void update(float altitudeM, float dtS);

  float altitudeM() const { return h_; }
  float velocityMps() const { return v_; }

 private:
  float alpha_;
  float beta_;
  bool ready_;
  float h_;
  float v_;
};

}  // namespace avionics
