#pragma once
#include <stdint.h>

namespace avionics {

// 按鈕去彈跳：金屬接點按下時會彈跳幾毫秒，沒處理的話按一次會變成好幾次。
class Debounce {
 public:
  explicit Debounce(uint32_t holdMs) : holdMs_(holdMs), stable_(false), last_(false), sinceMs_(0) {}

  // 按下的那一刻回傳一次 true；按住不放不會重複。
  bool pressed(bool raw, uint32_t nowMs) {
    if (raw != last_) {
      last_ = raw;
      sinceMs_ = nowMs;
    }
    if (last_ == stable_ || nowMs - sinceMs_ < holdMs_) return false;
    stable_ = last_;
    return stable_;
  }

 private:
  uint32_t holdMs_;
  bool stable_;
  bool last_;
  uint32_t sinceMs_;
};

}  // namespace avionics
