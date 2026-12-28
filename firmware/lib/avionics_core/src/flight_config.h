#pragma once
#include "state_machine.h"

namespace avionics {

// !!! 全部是開發用的「假設值」，不可用於真實飛行 !!!
// UNO12 的推力曲線已經放進 simulation/，用這組門檻可以走完整趟模擬飛行，
// 但最高點會晚約 1.4 秒才判定。建議的新數字在 docs/design-decisions.md，等團隊確認再改。
inline StateMachineConfig assumedFlightConfig() {
  StateMachineConfig c;
  c.selfTestHoldMs = 500;
  c.selfTestTimeoutMs = 10000;

  c.launchAccelG = 3.0f;
  c.launchHoldMs = 200;

  c.burnoutAccelG = 0.5f;
  c.burnoutHoldMs = 100;
  c.boostTimeoutMs = 5000;

  c.apogeeDropM = 5.0f;
  c.apogeeHoldMs = 300;
  c.coastTimeoutMs = 30000;

  c.landedBandM = 3.0f;
  c.landedHoldMs = 5000;
  c.descentTimeoutMs = 300000;
  return c;
}

}  // namespace avionics
