// 空中端韌體：讀感測器、判斷飛行階段、存 microSD、送出遙測。
//
// 不會接收任何無線指令。預設編譯沒有回收輸出；只有放了 recovery_local.h 才會啟用，
// 而且目前只准接 LED、燈泡或沒有負載的伺服馬達，見 SAFETY.md。
// 進入待發射只能由人用 USB 輸入 PAD，見 firmware/README.md。
#include <Arduino.h>
#include <string.h>

#include "altitude_filter.h"
#include "board_pins.h"
#include "flight_config.h"
#include "flight_log.h"
#include "lora_link.h"
#include "payload_link.h"
#include "payload_power.h"
#include "recovery.h"
#include "sensors.h"
#include "state_machine.h"
#include "status_display.h"
#include "telemetry_packet.h"
#include "units.h"

using namespace avionics;

namespace {

const uint32_t kStepMs = 20;
// UNO12 小火箭的推進段只有約 0.8 秒，每秒一筆會整段漏掉，所以飛行中要送快一點。
// 一包在目前的 LoRa 設定約 72 ms，200 ms 來得及送完。占用時間是否合規仍待 Q08。
const uint32_t kGroundTelemetryMs = 1000;
const uint32_t kFlightTelemetryMs = 200;

StateMachine stateMachine(assumedFlightConfig());
PayloadPower payloadPower(60000);  // 落地後再開 60 秒（建議值，待決）
bool payloadOn = false;
bool payloadTest = false;  // 地面檢查時用 USB 指令打開
bool payloadSeen = false;
uint32_t payloadSeenMs = 0;
CameraStatus camera = {};
LineReader payloadReader;
AltitudeFilter altitudeFilter(0.2f, 0.02f);  // 假設值，要用實測資料調整
sensors::Reading reading = {};
float referencePa = 0.0f;
bool padRequested = false;
bool radioReady = false;
uint16_t sequence = 0;
uint32_t lastStepMs = 0;
uint32_t lastTelemetryMs = 0;

bool onGround() { return stateMachine.state() < FlightState::Boost; }

uint32_t telemetryPeriodMs() {
  return onGround() || stateMachine.state() == FlightState::Landed ? kGroundTelemetryMs
                                                                  : kFlightTelemetryMs;
}

// Heltec 板上的分壓平常是斷開的。V3.1 以前低電位打開，V3.2 改成高電位打開。
// 舊版有上拉電阻，所以先當輸入讀一次，就能分辨是哪一版（待實機驗證）。
void beginBattery() {
  pinMode(pins::kBatteryEnable, INPUT);
  delay(2);
  const bool oldBoard = digitalRead(pins::kBatteryEnable) == HIGH;
  pinMode(pins::kBatteryEnable, OUTPUT);
  digitalWrite(pins::kBatteryEnable, oldBoard ? LOW : HIGH);
}

uint16_t readBatteryMv() {
  // 390k + 100k 分壓，量到的是電池電壓的 100 / 490。
  return static_cast<uint16_t>(analogReadMilliVolts(pins::kBatterySense) * 49UL / 10);
}

void step(uint32_t now) {
  const float dt = (now - lastStepMs) / 1000.0f;
  lastStepMs = now;
  reading = sensors::read(now);

  if (reading.pressureValid) {
    if (referencePa <= 0.0f) referencePa = reading.pressurePa;
    // 在地面時讓基準慢慢跟著天氣走；一起飛就固定，否則會把爬升當成天氣變化。
    // PAD 也不更新：起飛偵測需要一點時間，這段時間不能改基準。
    if (stateMachine.state() < FlightState::Pad) {
      referencePa += 0.01f * (reading.pressurePa - referencePa);
    }
    altitudeFilter.update(pressureToAltitudeM(reading.pressurePa, referencePa), dt);
  }

  StateInputs in;
  in.timeMs = now;
  in.accelValid = reading.accelValid;
  in.accelG = reading.accelG;
  in.altitudeValid = reading.pressureValid;
  in.altitudeM = altitudeFilter.altitudeM();
  in.selfTestOk = reading.accelValid && reading.pressureValid && fabsf(reading.accelG) < 2.0f;
  in.padRequested = padRequested;
  const FlightState before = stateMachine.state();
  stateMachine.update(in);
  recovery::update(now, stateMachine);
  if (stateMachine.state() != before) {
    Serial.printf("# state %s\n", flightStateName(stateMachine.state()));
  }
  flight_log::write(now, stateMachine.state(), reading, altitudeFilter.altitudeM(),
                    altitudeFilter.velocityMps(), sensors::gps(now), readBatteryMv(),
                    recovery::detectClosed());
}

void sendTelemetry(uint32_t now) {
  const sensors::GpsFix fix = sensors::gps(now);
  TelemetryData data = {};
  data.sequence = sequence++;
  data.timeMs = now;
  data.state = stateMachine.state();
  if (sensors::simulated()) data.flags |= kFlagSimulated;
  if (!reading.pressureValid) data.flags |= kFlagAltitudeInvalid;
  if (!reading.accelValid) data.flags |= kFlagAccelInvalid;
  if (stateMachine.selfTestFailed()) data.flags |= kFlagSelfTestFailed;
  if (stateMachine.timeoutOccurred()) data.flags |= kFlagStateTimeout;
  if (!fix.valid) data.flags |= kFlagGpsInvalid;
  if (!flight_log::working()) data.flags |= kFlagLogFailed;
  data.altitudeM = altitudeFilter.altitudeM();
  data.velocityMps = altitudeFilter.velocityMps();
  data.accelG = reading.accelG;
  data.batteryMv = readBatteryMv();
  if (data.batteryMv < 2500) data.flags |= kFlagBatteryInvalid;  // 只插 USB 或沒接分壓
  data.latitudeE7 = fix.latitudeE7;
  data.longitudeE7 = fix.longitudeE7;
  data.satellites = fix.satellites;

  if (radioReady) {
    uint8_t packet[kPacketSize];
    encodeTelemetry(data, packet);
    if (!lora_link::startSend(packet, sizeof(packet))) {
      Serial.printf("# lora send failed, code %d\n", lora_link::lastError());
    }
  }
  // 同時從 USB 印出，只有一塊板子也能練習。
  char line[160];
  if (formatTelemetryLine(data, false, 0.0f, 0.0f, line, sizeof(line)) > 0) Serial.println(line);
}

// 只從 USB 讀指令。無線端沒有任何路徑會走到這裡。
void serviceUsbCommands() {
  static char buffer[24];
  static size_t length = 0;
  while (Serial.available() > 0) {
    const char c = static_cast<char>(Serial.read());
    if (c != '\n' && c != '\r') {
      if (length < sizeof(buffer) - 1) buffer[length++] = c;
      continue;
    }
    buffer[length] = '\0';
    length = 0;
    if (strcmp(buffer, "PAD") == 0) {
      padRequested = true;
      Serial.println("# pad requested");
    } else if (strcmp(buffer, "RESET") == 0 && (onGround() || stateMachine.state() == FlightState::Landed)) {
      padRequested = false;
      stateMachine.reset(millis());
      Serial.println("# state machine reset");
    } else if (strcmp(buffer, "PAYLOAD ON") == 0 && stateMachine.state() < FlightState::Pad) {
      payloadTest = true;
    } else if (strcmp(buffer, "PAYLOAD OFF") == 0) {
      payloadTest = false;  // 只取消測試；待發射後的供電不受影響
    } else if (strncmp(buffer, "QUALITY ", 8) == 0 && onGround()) {
      char command[32];
      if (payloadOn && formatSetQuality(atoi(buffer + 8), command, sizeof(command)) > 0) {
        Serial2.println(command);
        Serial.printf("# sent %s\n", command);
      } else {
        Serial.println("# quality rejected: payload off or value not 8-40");
      }
    }
  }
}

// 酬載電源只看飛行階段，和回收輸出無關。地面上可以用 USB 指令先開來檢查。
void updatePayload(uint32_t now) {
  if (!onGround() || stateMachine.state() == FlightState::Pad) payloadTest = false;
  const bool want = payloadPower.update(now, stateMachine.state()) || payloadTest;
  if (want != payloadOn) {
    payloadOn = want;
    digitalWrite(pins::kPayloadPower, want ? HIGH : LOW);
    if (want) {
      Serial2.begin(115200, SERIAL_8N1, pins::kPayloadRx, pins::kPayloadTx);
    } else {
      // 酬載沒電時訊號線也要放低，否則電會從訊號線灌進酬載。
      Serial2.end();
      digitalWrite(pins::kPayloadTx, LOW);
      pinMode(pins::kPayloadTx, OUTPUT);
      payloadSeen = false;
    }
    Serial.printf("# payload power %s\n", want ? "on" : "off");
  }
  if (!payloadOn) return;

  while (Serial2.available() > 0) {
    if (payloadReader.push(static_cast<char>(Serial2.read())) &&
        parseCameraStatus(payloadReader.line(), &camera)) {
      payloadSeen = true;
      payloadSeenMs = now;
    }
  }
  // 每秒告訴酬載目前的階段與時間，之後影片才能和飛行紀錄對齊。
  static uint32_t lastSentMs = 0;
  static FlightState lastState = FlightState::Boot;
  if (now - lastSentMs < 1000 && stateMachine.state() == lastState) return;
  lastSentMs = now;
  lastState = stateMachine.state();
  char line[32];
  const AvionicsStatus status = {lastState, now};
  if (formatAvionicsStatus(status, line, sizeof(line)) > 0) Serial2.println(line);
}

bool payloadAlive(uint32_t now) { return payloadSeen && now - payloadSeenMs < 12000; }

// 蓋上外殼前檢查用。更新一次約 25 ms，會拖慢取樣，所以從待發射到落地前都不更新，
// 螢幕會停在剛進入待發射時的畫面。
void updateDisplay(uint32_t now) {
  static uint32_t last = 0;
  static bool frozen = false;
  const FlightState state = stateMachine.state();
  const bool live = state < FlightState::Pad || state == FlightState::Landed;
  if (live) frozen = false;
  if (frozen || (!live && state != FlightState::Pad)) return;
  if (live && now - last < 1000) return;
  last = now;
  frozen = !live;

  const sensors::GpsFix fix = sensors::gps(now);
  char lines[status_display::kLineCount][22];
  snprintf(lines[0], sizeof(lines[0]), "BAT %.2fV SD %s", readBatteryMv() / 1000.0,
           flight_log::working() ? "OK" : "FAIL");
  snprintf(lines[1], sizeof(lines[1]), "IMU %s BARO %s", reading.accelValid ? "OK" : "FAIL",
           reading.pressureValid ? "OK" : "FAIL");
  snprintf(lines[2], sizeof(lines[2]), "GPS %s %u SAT", fix.valid ? "OK" : "--", fix.satellites);
  snprintf(lines[3], sizeof(lines[3]), "LORA %s DET %s", radioReady ? "ON" : "OFF",
           recovery::detectClosed() ? "CLOSED" : "OPEN");
  if (state == FlightState::Landed) {
    snprintf(lines[4], sizeof(lines[4]), "MAX %.1f m", stateMachine.maxAltitudeM());
  } else if (!payloadOn) {
    snprintf(lines[4], sizeof(lines[4]), "CAM POWER OFF");
  } else if (!payloadAlive(now)) {
    snprintf(lines[4], sizeof(lines[4]), "CAM NO REPLY");
  } else {
    snprintf(lines[4], sizeof(lines[4]), "CAM %s %.0f FPS", camera.recording ? "REC" : "NO CARD",
             camera.framesPerSecond);
  }
  status_display::show(flightStateName(state), lines);
}

// 桌上測試用：偵測開關一有變化就印出來。
void reportDetect() {
  static int last = -1;
  const int closed = recovery::detectClosed() ? 1 : 0;
  if (closed == last) return;
  last = closed;
  Serial.printf("# recovery detect %s\n", closed ? "closed" : "open");
}

// 蓋起外殼後靠聲音判斷：待發射每 3 秒短響一次；自檢失敗連續快響；落地長響方便尋找。
void updateIndicators(uint32_t now) {
  bool buzz = false;
  if (stateMachine.selfTestFailed() && onGround()) {
    buzz = (now % 300) < 100;
  } else if (stateMachine.state() == FlightState::Pad) {
    buzz = (now % 3000) < 60;
  } else if (stateMachine.state() == FlightState::Landed) {
    buzz = (now % 2000) < 700;
  }
  digitalWrite(pins::kBuzzer, buzz ? HIGH : LOW);
  // 有在記錄才慢閃，沒有記錄就快閃。
  const uint32_t period = flight_log::working() ? 1000 : 200;
  digitalWrite(pins::kStatusLed, (now % period) < 50 ? HIGH : LOW);
}

}  // namespace

void setup() {
  recovery::begin();  // 必須在最前面
  digitalWrite(pins::kPayloadPower, LOW);
  pinMode(pins::kPayloadPower, OUTPUT);
  digitalWrite(pins::kPayloadTx, LOW);
  pinMode(pins::kPayloadTx, OUTPUT);
  digitalWrite(pins::kBuzzer, LOW);
  pinMode(pins::kBuzzer, OUTPUT);
  pinMode(pins::kStatusLed, OUTPUT);
  Serial.setTxBufferSize(1024);  // 印一行要好幾 ms，放大緩衝區才不會拖慢取樣
  Serial.begin(115200);
  beginBattery();
  status_display::begin();

  sensors::begin();
  if (!flight_log::begin()) Serial.println("# microSD failed: not logging");

  const lora_link::BeginResult result = lora_link::begin();
  radioReady = result == lora_link::BeginResult::Ready;
  if (result == lora_link::BeginResult::Disabled) {
    Serial.println("# lora disabled: see firmware/lib/lora_link/src/radio_local.example.h");
  } else if (result == lora_link::BeginResult::Failed) {
    Serial.printf("# lora init failed, code %d\n", lora_link::lastError());
  }
  if (sensors::simulated()) padRequested = true;  // 模擬時不用等人輸入
  stateMachine.reset(millis());
  lastStepMs = millis();
}

void loop() {
  const uint32_t now = millis();
  lora_link::serviceSend();
  sensors::serviceGps(now);
  serviceUsbCommands();
  if (now - lastStepMs >= kStepMs) step(now);
  if (now - lastTelemetryMs >= telemetryPeriodMs()) {
    lastTelemetryMs = now;
    sendTelemetry(now);
  }
  updateIndicators(now);
  updatePayload(now);
  updateDisplay(now);
  reportDetect();
}
