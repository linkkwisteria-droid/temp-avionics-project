#pragma once
#include <stdint.h>

#include "gimbal.h"

// 雲台的操作模式。實體按鈕與搖桿永遠優先於電腦：
// 電腦當掉或算錯時，現場的人一定能接手。
namespace avionics {

enum class GimbalMode : uint8_t { Manual, Auto, Hold };
const char* gimbalModeName(GimbalMode mode);

struct GimbalInputs {
  uint32_t timeMs;
  bool autoPressed;
  bool holdPressed;
  bool homePressed;
  float joystickX;  // -1 到 1，向右為正
  float joystickY;  // -1 到 1，向上為正
};

class GimbalController {
 public:
  GimbalController(const ServoConfig& pan, const ServoConfig& tilt);

  // 電腦算好的角度。只有 Auto 模式才會採用。
  void aim(const AimCommand& command, uint32_t nowMs);
  // 電腦要求切換模式。
  void requestMode(GimbalMode mode);
  void requestHome();

  void update(const GimbalInputs& in, float dtS);

  GimbalMode mode() const { return mode_; }
  // Auto 模式下太久沒有收到角度：停在最後位置，並讓面板顯示。
  bool aimStale() const { return aimStale_; }
  uint16_t panPulseUs() const { return panPulse_; }
  uint16_t tiltPulseUs() const { return tiltPulse_; }
  float panDeg() const { return pan_.currentDeg(); }
  float tiltDeg() const { return tilt_.currentDeg(); }

 private:
  void setMode(GimbalMode mode);

  ServoAxis pan_;
  ServoAxis tilt_;
  GimbalMode mode_;
  bool hasAim_;
  bool aimStale_;
  uint32_t lastAimMs_;
  uint16_t panPulse_;
  uint16_t tiltPulse_;
};

}  // namespace avionics
