#include "gimbal_mode.h"

#include <math.h>

namespace avionics {

namespace {
const float kDeadZone = 0.15f;         // 搖桿放開時不會剛好在正中央
const float kManualDegPerS = 60.0f;    // 推到底的速度
const uint32_t kAimTimeoutMs = 1500;
}  // namespace

const char* gimbalModeName(GimbalMode mode) {
  switch (mode) {
    case GimbalMode::Manual: return "MANUAL";
    case GimbalMode::Auto: return "AUTO";
    case GimbalMode::Hold: return "HOLD";
  }
  return "UNKNOWN";
}

GimbalController::GimbalController(const ServoConfig& pan, const ServoConfig& tilt)
    : pan_(pan, 0.0f), tilt_(tilt, 0.0f), mode_(GimbalMode::Hold), hasAim_(false), aimStale_(false),
      lastAimMs_(0), panPulse_(0), tiltPulse_(0) {}

void GimbalController::setMode(GimbalMode mode) {
  mode_ = mode;
  hasAim_ = false;  // 切換後要等新的角度，不沿用很久以前的
  aimStale_ = false;
  pan_.hold();
  tilt_.hold();
}

void GimbalController::requestMode(GimbalMode mode) { setMode(mode); }

void GimbalController::requestHome() {
  setMode(GimbalMode::Manual);
  pan_.setTarget(0.0f);
  tilt_.setTarget(0.0f);
}

void GimbalController::aim(const AimCommand& command, uint32_t nowMs) {
  if (mode_ != GimbalMode::Auto) return;
  pan_.setTarget(command.panDeg);
  tilt_.setTarget(command.tiltDeg);
  hasAim_ = true;
  lastAimMs_ = nowMs;
}

void GimbalController::update(const GimbalInputs& in, float dtS) {
  if (in.autoPressed) setMode(GimbalMode::Auto);
  if (in.homePressed) requestHome();
  if (in.holdPressed) setMode(GimbalMode::Hold);  // 放在最後：同時按時以停住為準

  const bool moved = fabsf(in.joystickX) > kDeadZone || fabsf(in.joystickY) > kDeadZone;
  if (moved && !in.holdPressed) {
    if (mode_ != GimbalMode::Manual) setMode(GimbalMode::Manual);
    const float step = kManualDegPerS * dtS;
    const float x = fabsf(in.joystickX) > kDeadZone ? in.joystickX : 0.0f;
    const float y = fabsf(in.joystickY) > kDeadZone ? in.joystickY : 0.0f;
    pan_.setTarget(pan_.currentDeg() + x * step);
    tilt_.setTarget(tilt_.currentDeg() + y * step);
  }

  aimStale_ = mode_ == GimbalMode::Auto && (!hasAim_ || in.timeMs - lastAimMs_ > kAimTimeoutMs);
  if (aimStale_) {
    pan_.hold();
    tilt_.hold();
  }
  panPulse_ = pan_.update(dtS);
  tiltPulse_ = tilt_.update(dtS);
}

}  // namespace avionics
