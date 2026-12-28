#include "recovery_output.h"

#include <math.h>

namespace avionics {

RecoveryOutput::RecoveryOutput(const RecoveryConfig& config)
    : config_(config), last_(FlightState::Boot), sequenceOk_(false), timeoutAtCoast_(false),
      fired_(false), locked_(false), firedMs_(0) {}

bool RecoveryOutput::update(const RecoveryInputs& in) {
  // 時間到就關。用相減的寫法，毫秒計數歸零時也算得對。
  if (fired_) {
    if (!locked_ && in.timeMs - firedMs_ >= config_.pulseMs) locked_ = true;
    return !locked_;
  }
  if (locked_ || in.state == last_) return false;

  const FlightState from = last_;
  last_ = in.state;
  switch (in.state) {
    case FlightState::Pad:
      sequenceOk_ = true;
      break;
    case FlightState::Boost:
      sequenceOk_ = sequenceOk_ && from == FlightState::Pad;
      break;
    case FlightState::Coast:
      sequenceOk_ = sequenceOk_ && from == FlightState::Boost;
      timeoutAtCoast_ = in.timeoutOccurred;
      break;
    case FlightState::Descent: {
      // 滑行段因逾時結束，代表沒有真的量到下降。這時該不該開傘還沒決定（待決），先不輸出。
      const bool byTimeout = in.timeoutOccurred && !timeoutAtCoast_;
      const bool highEnough = isfinite(in.maxAltitudeM) && in.maxAltitudeM >= config_.minApogeeM;
      if (sequenceOk_ && from == FlightState::Coast && !byTimeout && highEnough &&
          !in.selfTestFailed) {
        fired_ = true;
        firedMs_ = in.timeMs;
        return true;
      }
      locked_ = true;  // 條件不符就放棄，不在下降途中反覆嘗試
      break;
    }
    case FlightState::Landed:
      locked_ = true;
      break;
    default:
      sequenceOk_ = false;  // 回到地面階段（例如輸入 RESET），要重新從 PAD 開始
      break;
  }
  return false;
}

}  // namespace avionics
