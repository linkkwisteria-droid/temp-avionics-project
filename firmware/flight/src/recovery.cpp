#include "recovery.h"

#include <Arduino.h>

#if __has_include("recovery_local.h")
#include "recovery_local.h"
#endif

#ifdef RECOVERY_FIRE_PIN

#include <esp_timer.h>

#include "board_pins.h"
#include "recovery_output.h"
#include "sensors.h"

namespace recovery {

namespace {

const int kPin = RECOVERY_FIRE_PIN;
// 只允許已查過開機行為、而且沒有接其他東西的腳位。11–13 要 XIAO ESP32S3 Plus 才有。
static_assert(kPin == 1 || kPin == 11 || kPin == 12 || kPin == 13, "RECOVERY_FIRE_PIN not allowed");
static_assert(RECOVERY_PULSE_MS > 0 && RECOVERY_PULSE_MS <= 3000, "RECOVERY_PULSE_MS out of range");

avionics::RecoveryOutput output({RECOVERY_MIN_APOGEE_M, RECOVERY_PULSE_MS});
esp_timer_handle_t offTimer = nullptr;
bool on = false;

void turnOff(void*) { digitalWrite(kPin, LOW); }

}  // namespace

void begin() {
  digitalWrite(kPin, LOW);  // 先設成低電位再改成輸出，切換瞬間才不會跳高
  pinMode(kPin, OUTPUT);
  digitalWrite(kPin, LOW);
  const esp_timer_create_args_t args = {turnOff, nullptr, ESP_TIMER_TASK, "recovery_off", true};
  if (esp_timer_create(&args, &offTimer) != ESP_OK) offTimer = nullptr;
}

bool usesBatteryPin() { return kPin == pins::kBatterySense; }

void update(uint32_t nowMs, const avionics::StateMachine& sm) {
  if (sensors::simulated() && !RECOVERY_BENCH_TEST) return;
  const bool want = output.update(
      {nowMs, sm.state(), sm.maxAltitudeM(), sm.selfTestFailed(), sm.timeoutOccurred()});
  if (want == on) return;
  on = want;
  if (!on) {
    turnOff(nullptr);
    Serial.println("# recovery output off");
    return;
  }
  // 先啟動關閉計時再打開：就算主迴圈之後卡住，計時器仍會把輸出關掉。
  // 計時器啟動失敗就不輸出。
  if (offTimer == nullptr || esp_timer_start_once(offTimer, RECOVERY_PULSE_MS * 1000ULL) != ESP_OK) {
    Serial.println("# recovery timer failed: output blocked");
    return;
  }
  digitalWrite(kPin, HIGH);
  Serial.println("# recovery output on");
}

}  // namespace recovery

#else

namespace recovery {
void begin() {}
void update(uint32_t, const avionics::StateMachine&) {}
bool usesBatteryPin() { return false; }
}  // namespace recovery

#endif
