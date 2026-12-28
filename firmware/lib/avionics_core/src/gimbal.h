#pragma once
#include <stdint.h>

// 追箭雲台：解析電腦送來的角度，並限制舵機的範圍與速度。
// 這裡的指令只會送到地面的雲台，和火箭完全無關。
namespace avionics {

struct AimCommand {
  float panDeg;   // 0 = 正對發射架，向右為正
  float tiltDeg;  // 0 = 水平，90 = 正上方
};

// 格式："AIM,<pan>,<tilt>"。格式不對、非數字或超出 ±360 都回傳 false。
bool parseAimCommand(const char* line, AimCommand* out);

struct ServoConfig {
  float minDeg;
  float maxDeg;
  float zeroDeg;      // 角度 0 時舵機要轉到幾度；組裝誤差在這裡修正
  float direction;    // 1 或 -1，舵機裝反時改這裡
  uint16_t minPulseUs;  // 舵機 0 度的脈寬
  uint16_t maxPulseUs;  // 舵機 180 度的脈寬
  float maxDegPerS;   // 限速：瞬間大角度轉動會讓塑膠齒輪崩齒，也會拉低 5 V
};

class ServoAxis {
 public:
  ServoAxis(const ServoConfig& config, float startDeg);

  // 超出範圍時停在邊界，不讓舵機頂到機構。
  void setTarget(float deg);
  // 每次 loop 呼叫，回傳現在要輸出的脈寬。
  uint16_t update(float dtS);
  // 停在目前位置（失去電腦連線時用）。
  void hold() { targetDeg_ = currentDeg_; }

  float currentDeg() const { return currentDeg_; }

 private:
  ServoConfig config_;
  float currentDeg_;
  float targetDeg_;
};

}  // namespace avionics
