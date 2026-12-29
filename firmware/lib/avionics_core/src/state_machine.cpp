#include "state_machine.h"

#include <math.h>

namespace avionics {

StateMachine::StateMachine(const StateMachineConfig& config) : config_(config) { reset(0); }

void StateMachine::reset(uint32_t nowMs) {
  hasAltitude_ = false;
  maxAltitudeM_ = 0.0f;
  selfTestFailed_ = false;
  timeoutOccurred_ = false;
  enter(FlightState::Boot, nowMs);
}

void StateMachine::enter(FlightState next, uint32_t nowMs) {
  state_ = next;
  enteredMs_ = nowMs;
  conditionActive_ = false;
  conditionSinceMs_ = nowMs;
  hasLandedReference_ = false;
  landedReferenceM_ = 0.0f;
}

bool StateMachine::cancelPad(uint32_t nowMs) {
  // 在 PAD 時，conditionActive_ 代表最近一次的加速度已超過起飛門檻，正在計時。
  if (state_ != FlightState::Pad || conditionActive_) return false;
  enter(FlightState::Config, nowMs);
  return true;
}

// 條件必須「連續」成立一段時間才算數；中斷一次就重新計時。
// 單一筆異常讀數因此不會造成誤判。
bool StateMachine::heldFor(bool condition, uint32_t nowMs, uint32_t requiredMs) {
  if (!condition) {
    conditionActive_ = false;
    return false;
  }
  if (!conditionActive_) {
    conditionActive_ = true;
    conditionSinceMs_ = nowMs;
  }
  return nowMs - conditionSinceMs_ >= requiredMs;
}

// 用「現在減開始」而不是「現在大於期限」：毫秒計數約 49.7 天後會歸零，
// 無號整數相減在歸零前後都算得對。
bool StateMachine::timedOut(uint32_t nowMs, uint32_t limitMs) const {
  return nowMs - enteredMs_ >= limitMs;
}

FlightState StateMachine::update(const StateInputs& in) {
  const uint32_t now = in.timeMs;
  // NaN 或無限大不能拿來判斷，一律當成無效。
  const bool accelOk = in.accelValid && isfinite(in.accelG);
  const bool altitudeOk = in.altitudeValid && isfinite(in.altitudeM);

  const bool inFlight = state_ == FlightState::Boost || state_ == FlightState::Coast;
  if (altitudeOk && inFlight && (!hasAltitude_ || in.altitudeM > maxAltitudeM_)) {
    maxAltitudeM_ = in.altitudeM;
    hasAltitude_ = true;
  }

  switch (state_) {
    case FlightState::Boot:
      enter(FlightState::SelfTest, now);
      break;

    case FlightState::SelfTest:
      if (heldFor(in.selfTestOk, now, config_.selfTestHoldMs)) {
        selfTestFailed_ = false;
        enter(FlightState::Config, now);
      } else if (timedOut(now, config_.selfTestTimeoutMs)) {
        // 仍進入 CONFIG，讓人能查看原因；但自檢沒過就不能進 PAD。
        selfTestFailed_ = true;
        timeoutOccurred_ = true;
        enter(FlightState::Config, now);
      }
      break;

    case FlightState::Config:
      if (in.selfTestOk) selfTestFailed_ = false;
      if (in.padRequested && in.selfTestOk) {
        enter(FlightState::Pad, now);
      }
      // 不設逾時：沒有人確認，就不應自己進入待發射。
      break;

    case FlightState::Pad:
      // 不設逾時：在發射架上可能等很久。
      if (heldFor(accelOk && in.accelG > config_.launchAccelG, now, config_.launchHoldMs)) {
        hasAltitude_ = altitudeOk;
        maxAltitudeM_ = altitudeOk ? in.altitudeM : 0.0f;
        enter(FlightState::Boost, now);
      }
      break;

    case FlightState::Boost:
      if (heldFor(accelOk && in.accelG < config_.burnoutAccelG, now, config_.burnoutHoldMs)) {
        enter(FlightState::Coast, now);
      } else if (timedOut(now, config_.boostTimeoutMs)) {
        timeoutOccurred_ = true;
        enter(FlightState::Coast, now);
      }
      break;

    case FlightState::Coast: {
      // D04：最高點以氣壓高度為主，不用 GPS。IMU 輔助留待後續工作。
      const bool falling =
          altitudeOk && hasAltitude_ && in.altitudeM < maxAltitudeM_ - config_.apogeeDropM;
      if (heldFor(falling, now, config_.apogeeHoldMs)) {
        enter(FlightState::Descent, now);
      } else if (timedOut(now, config_.coastTimeoutMs)) {
        timeoutOccurred_ = true;
        enter(FlightState::Descent, now);
      }
      break;
    }

    case FlightState::Descent: {
      bool steady = false;
      if (altitudeOk) {
        steady = hasLandedReference_ &&
                 fabsf(in.altitudeM - landedReferenceM_) <= config_.landedBandM;
        if (!steady) {
          // 高度離開範圍：以新高度為基準重新計時。
          landedReferenceM_ = in.altitudeM;
          hasLandedReference_ = true;
        }
      }
      if (heldFor(steady, now, config_.landedHoldMs)) {
        enter(FlightState::Landed, now);
      } else if (timedOut(now, config_.descentTimeoutMs)) {
        timeoutOccurred_ = true;
        enter(FlightState::Landed, now);
      }
      break;
    }

    case FlightState::Landed:
      break;
  }
  return state_;
}

}  // namespace avionics
