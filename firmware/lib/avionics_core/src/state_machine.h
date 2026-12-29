#pragma once
#include <stdint.h>

#include "flight_state.h"

// 飛行狀態機（草案）。
// 這個檔案只判斷「現在是哪個階段」，沒有任何點火或開傘輸出。
// 時間與感測值都由外面傳入，所以同一份程式可以在電腦上用模擬資料測試。
namespace avionics {

struct StateMachineConfig {
  uint32_t selfTestHoldMs;
  uint32_t selfTestTimeoutMs;

  float launchAccelG;          // 大於此值視為推進
  uint32_t launchHoldMs;       // 必須持續這麼久，排除搬動或敲擊

  float burnoutAccelG;         // 小於此值視為燃燒結束
  uint32_t burnoutHoldMs;
  uint32_t boostTimeoutMs;

  float apogeeDropM;           // 比最高點低這麼多才算開始下降，排除氣壓雜訊
  uint32_t apogeeHoldMs;
  uint32_t coastTimeoutMs;

  float landedBandM;           // 高度變化不超過 ± 此值
  uint32_t landedHoldMs;
  uint32_t descentTimeoutMs;
};

struct StateInputs {
  uint32_t timeMs;
  bool accelValid;
  float accelG;                // 沿箭身方向；靜止直立時約 +1 g
  bool altitudeValid;
  float altitudeM;             // 相對發射架
  bool selfTestOk;
  bool padRequested;           // 人在地面按下 GO（或用 USB 輸入 PAD），此時 WiFi 應已關閉
};

class StateMachine {
 public:
  explicit StateMachine(const StateMachineConfig& config);

  // 回到 BOOT。
  void reset(uint32_t nowMs);

  // 每次有新資料就呼叫一次，回傳目前狀態。一次最多前進一個狀態。
  FlightState update(const StateInputs& in);

  // NO-GO：從 PAD 退回 CONFIG。只在 PAD 有效。
  // 已經量到大加速度時也拒絕：可能正在起飛，這時退回就不會開傘。
  bool cancelPad(uint32_t nowMs);

  FlightState state() const { return state_; }
  float maxAltitudeM() const { return maxAltitudeM_; }
  bool selfTestFailed() const { return selfTestFailed_; }
  bool timeoutOccurred() const { return timeoutOccurred_; }

 private:
  bool heldFor(bool condition, uint32_t nowMs, uint32_t requiredMs);
  bool timedOut(uint32_t nowMs, uint32_t limitMs) const;
  void enter(FlightState next, uint32_t nowMs);

  StateMachineConfig config_;
  FlightState state_;
  uint32_t enteredMs_;
  bool conditionActive_;
  uint32_t conditionSinceMs_;
  bool hasAltitude_;
  float maxAltitudeM_;
  bool hasLandedReference_;
  float landedReferenceM_;
  bool selfTestFailed_;
  bool timeoutOccurred_;
};

}  // namespace avionics
