#pragma once
#include <stdint.h>

#include "flight_state.h"

// 決定酬載（例如錄影）的電源該不該開。只回答要不要開，不碰腳位，所以能在電腦上測試。
// 相機開機要好幾秒，所以在待發射就先開，不等偵測到起飛。
namespace avionics {

class PayloadPower {
 public:
  // 落地後再錄這麼久才關，留下完整的落地畫面。
  explicit PayloadPower(uint32_t landedHoldMs) : holdMs_(landedHoldMs), landed_(false), landedMs_(0), done_(false) {}

  bool update(uint32_t nowMs, FlightState state) {
    switch (state) {
      case FlightState::Pad:
      case FlightState::Boost:
      case FlightState::Coast:
      case FlightState::Descent:
        landed_ = false;
        return true;
      case FlightState::Landed:
        if (!landed_) {
          landed_ = true;
          landedMs_ = nowMs;
          done_ = false;
        }
        // 記住已經關過：毫秒計數約 49.7 天會歸零，不能讓相機又打開。
        if (nowMs - landedMs_ >= holdMs_) done_ = true;
        return !done_;
      default:
        landed_ = false;
        return false;
    }
  }

 private:
  uint32_t holdMs_;
  bool landed_;
  uint32_t landedMs_;
  bool done_;
};

}  // namespace avionics
