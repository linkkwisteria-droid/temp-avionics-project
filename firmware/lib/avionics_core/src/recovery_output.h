#pragma once
#include <stdint.h>

#include "flight_state.h"

// 開傘輸出的判斷（草案，屬於點火相關程式，修改要經過安全審查）。
// 這裡只回答「現在輸出該不該開」，不碰任何腳位，所以能在電腦上測試。
// 沒有任何輸入來自無線電。
namespace avionics {

struct RecoveryConfig {
  float minApogeeM;  // 最高點至少要這麼高，避免在發射架上或手上搖晃時誤動作
  uint32_t pulseMs;  // 只輸出這麼久，之後強制關閉
};

struct RecoveryInputs {
  uint32_t timeMs;
  FlightState state;
  float maxAltitudeM;
  bool selfTestFailed;
  bool timeoutOccurred;
};

class RecoveryOutput {
 public:
  explicit RecoveryOutput(const RecoveryConfig& config);

  // 狀態機每更新一次就呼叫一次，回傳輸出是否該開。
  bool update(const RecoveryInputs& in);

  bool fired() const { return fired_; }
  // 鎖定後直到斷電都不會再輸出。故意沒有提供解除的函式。
  bool locked() const { return locked_; }

 private:
  RecoveryConfig config_;
  FlightState last_;
  bool sequenceOk_;       // 從 PAD 開始，每個階段都親眼看到、沒有跳過
  bool timeoutAtCoast_;
  bool fired_;
  bool locked_;
  uint32_t firedMs_;
};

}  // namespace avionics
