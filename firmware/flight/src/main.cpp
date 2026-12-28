// 空中端韌體（最小版本）：用模擬資料定時送出遙測，還沒有接真實感測器。
//
// 這份程式沒有任何點火或開傘輸出，也不會接收無線指令。
#include <Arduino.h>

#include "board_pins.h"
#include "flight_config.h"
#include "lora_link.h"
#include "simulated_flight.h"
#include "state_machine.h"
#include "telemetry_packet.h"

using namespace avionics;

namespace {

const uint32_t kStateStepMs = 20;
const uint32_t kTelemetryPeriodMs = 1000;
const uint32_t kPadRequestAfterMs = 5000;  // 模擬有人按下「進入待發射」

StateMachine stateMachine(assumedFlightConfig());
bool radioReady = false;
uint16_t sequence = 0;
uint32_t flightStartMs = 0;
uint32_t lastStepMs = 0;
uint32_t lastTelemetryMs = 0;
SimulatedSample sample = {0.0f, 0.0f, 1.0f};

void restartSimulatedFlight(uint32_t now) {
  flightStartMs = now;
  stateMachine.reset(now);
}

void stepStateMachine(uint32_t now) {
  const uint32_t elapsed = now - flightStartMs;
  sample = simulatedFlightAt(elapsed);
  StateInputs in;
  in.timeMs = now;
  in.accelValid = true;
  in.accelG = sample.accelG;
  in.altitudeValid = true;
  in.altitudeM = sample.altitudeM;
  in.selfTestOk = true;
  in.padRequested = elapsed > kPadRequestAfterMs;
  stateMachine.update(in);
}

void sendTelemetry(uint32_t now) {
  TelemetryData data;
  data.sequence = sequence++;
  data.timeMs = now;
  data.state = stateMachine.state();
  data.flags = kFlagSimulated | kFlagBatteryInvalid;
  if (stateMachine.selfTestFailed()) data.flags |= kFlagSelfTestFailed;
  if (stateMachine.timeoutOccurred()) data.flags |= kFlagStateTimeout;
  data.altitudeM = sample.altitudeM;
  data.velocityMps = sample.velocityMps;
  data.accelG = sample.accelG;
  data.batteryMv = 0;  // 還沒有量測電路

  if (radioReady) {
    uint8_t packet[kPacketSize];
    encodeTelemetry(data, packet);
    if (!lora_link::startSend(packet, sizeof(packet))) {
      Serial.printf("# lora send failed, code %d\n", lora_link::lastError());
    }
  }

  // 同時從 USB 印出，只有一塊板子也能練習。
  char line[128];
  if (formatTelemetryLine(data, false, 0.0f, 0.0f, line, sizeof(line)) > 0) {
    Serial.println(line);
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);
  // 沒接電腦時不要卡在 USB 輸出：飛行中不會有人插著 USB。
  Serial.setTxTimeoutMs(0);
  pinMode(pins::kStatusLed, OUTPUT);
  digitalWrite(pins::kStatusLed, HIGH);  // HIGH = 熄滅

  const lora_link::BeginResult result = lora_link::begin();
  radioReady = result == lora_link::BeginResult::Ready;
  if (result == lora_link::BeginResult::Disabled) {
    Serial.println("# lora disabled: see firmware/lib/lora_link/src/radio_local.example.h");
  } else if (result == lora_link::BeginResult::Failed) {
    Serial.printf("# lora init failed, code %d\n", lora_link::lastError());
  }
  restartSimulatedFlight(millis());
}

void loop() {
  const uint32_t now = millis();
  lora_link::serviceSend();

  if (now - flightStartMs >= kSimulatedFlightLengthMs) {
    restartSimulatedFlight(now);  // 重複播放，方便開發
  }
  if (now - lastStepMs >= kStateStepMs) {
    lastStepMs = now;
    stepStateMachine(now);
  }
  if (now - lastTelemetryMs >= kTelemetryPeriodMs) {
    lastTelemetryMs = now;
    sendTelemetry(now);
  }
  // 每秒閃一下，表示主程式還在跑。
  digitalWrite(pins::kStatusLed, (now % 1000) < 50 ? LOW : HIGH);
}
