#include "recovery.h"

#include <Arduino.h>

#include "board_pins.h"

#if __has_include("recovery_local.h")
#include "recovery_local.h"
#define RECOVERY_ENABLED 1
#else
#define RECOVERY_ENABLED 0
#endif

namespace recovery {

namespace {

// 開關閉合時把腳位接到 GND。內建上拉讓沒插回收板時固定讀到「斷開」。
void beginDetect() { pinMode(pins::kRecoveryIo1, INPUT_PULLUP); }

}  // namespace

bool detectClosed() { return digitalRead(pins::kRecoveryIo1) == LOW; }

}  // namespace recovery

#if RECOVERY_ENABLED

#include <esp_timer.h>

#include "recovery_output.h"
#include "sensors.h"

namespace recovery {

namespace {

const int kNmosPin = pins::kRecoveryIo2;
const int kServoPin = pins::kRecoveryIo3;
const uint32_t kServoHz = 50;
const uint8_t kServoBits = 14;
static_assert(RECOVERY_USE_NMOS || RECOVERY_USE_SERVO, "enable at least one recovery output");
static_assert(RECOVERY_PULSE_MS > 0 && RECOVERY_PULSE_MS <= 3000, "RECOVERY_PULSE_MS out of range");
static_assert(RECOVERY_SERVO_CLOSED_US >= 500 && RECOVERY_SERVO_CLOSED_US <= 2500 &&
                  RECOVERY_SERVO_OPEN_US >= 500 && RECOVERY_SERVO_OPEN_US <= 2500,
              "servo pulse out of range");

avionics::RecoveryOutput output({RECOVERY_MIN_APOGEE_M, RECOVERY_PULSE_MS});
esp_timer_handle_t offTimer = nullptr;
bool on = false;

void turnOff(void*) { digitalWrite(kNmosPin, LOW); }

void moveServo(uint32_t pulseUs) {
  if (!RECOVERY_USE_SERVO) return;
  const uint32_t periodUs = 1000000UL / kServoHz;
  ledcWrite(kServoPin, (static_cast<uint64_t>(pulseUs) << kServoBits) / periodUs);
}

}  // namespace

void begin() {
  if (RECOVERY_USE_NMOS) {
    digitalWrite(kNmosPin, LOW);  // 先設成低電位再改成輸出，切換瞬間才不會跳高
    pinMode(kNmosPin, OUTPUT);
    digitalWrite(kNmosPin, LOW);
    const esp_timer_create_args_t args = {turnOff, nullptr, ESP_TIMER_TASK, "recovery_off", true};
    if (esp_timer_create(&args, &offTimer) != ESP_OK) offTimer = nullptr;
  }
  if (RECOVERY_USE_SERVO) {
    ledcAttach(kServoPin, kServoHz, kServoBits);
    moveServo(RECOVERY_SERVO_CLOSED_US);
  }
  beginDetect();
}

void update(uint32_t nowMs, const avionics::StateMachine& sm) {
  if (sensors::simulated() && !RECOVERY_BENCH_TEST) return;
  const bool want = output.update(
      {nowMs, sm.state(), sm.maxAltitudeM(), sm.selfTestFailed(), sm.timeoutOccurred()});
  if (want == on) return;
  on = want;
  if (!on) {
    // 只關 NMOS。伺服馬達停在釋放位置，關回去可能夾住傘繩。
    if (RECOVERY_USE_NMOS) turnOff(nullptr);
    Serial.println("# recovery output off");
    return;
  }
  moveServo(RECOVERY_SERVO_OPEN_US);
  if (RECOVERY_USE_NMOS) {
    // 先啟動關閉計時再打開：就算主迴圈之後卡住，計時器仍會把輸出關掉。
    // 計時器啟動失敗就不輸出。
    if (offTimer == nullptr ||
        esp_timer_start_once(offTimer, RECOVERY_PULSE_MS * 1000ULL) != ESP_OK) {
      Serial.println("# recovery timer failed: nmos blocked");
      return;
    }
    digitalWrite(kNmosPin, HIGH);
  }
  Serial.println("# recovery output on");
}

}  // namespace recovery

#else

namespace recovery {
void begin() { beginDetect(); }
void update(uint32_t, const avionics::StateMachine&) {}
}  // namespace recovery

#endif
