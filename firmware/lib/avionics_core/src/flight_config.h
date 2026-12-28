#pragma once
#include "state_machine.h"

namespace avionics {

// !!! 全部是開發用的「假設值」，不可用於真實飛行 !!!
// UNO12 推力曲線（Q01）與火箭重量、最大加速度（Q02）都還沒有資料。
// 收到資料後，用模擬重新決定每個數字，並在 PR 寫明依據。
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
