// 空中端韌體：讀感測器、判斷飛行階段、存 microSD、送出遙測。
//
// 無線指令只有 GO、NO-GO 與幾項設定，起飛到落地之間不接收。
// WiFi 平常關閉，只有在 CONFIG 或落地後收到指令才打開，用來下載紀錄。
// 沒有任何指令能直接打開回收輸出。沒有設定 LORA_COMMAND_KEY 時整個功能關閉。
// 預設編譯沒有回收輸出；只有放了 recovery_local.h 才會啟用，
// 而且目前只准接 LED、燈泡或沒有負載的伺服馬達，見 SAFETY.md。
#include <Arduino.h>
#include <Preferences.h>
#include <string.h>

#include "altitude_filter.h"
#include "board_pins.h"
#include "command_link.h"
#include "flight_config.h"
#include "flight_log.h"
#include "lora_link.h"
#include "payload_link.h"
#include "payload_power.h"
#include "radio_config.h"
#include "recovery.h"
#include "sensors.h"
#include "state_machine.h"
#include "status_display.h"
#include "telemetry_packet.h"
#include "units.h"
#include "wifi_files.h"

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
bool qualityDue = false;  // 要把畫質設定送給相機
uint32_t payloadSeenMs = 0;
CameraStatus camera = {};
LineReader payloadReader;
AltitudeFilter altitudeFilter(0.2f, 0.02f);  // 假設值，要用實測資料調整
sensors::Reading reading = {};
float referencePa = 0.0f;
bool padRequested = false;
bool goOnce = false;  // 無線 GO 只試一次：這次沒進 PAD 就要重按，不會在之後突然進入

const uint8_t kCommandKey[kSecretKeySize] = LORA_COMMAND_KEY;
Preferences storage;
RocketSettings settings = defaultRocketSettings();
CommandReceiver* commands = nullptr;
CommandResult lastResult = CommandResult::Applied;
bool statusDue = false;
uint32_t statusDueMs = 0;
const uint32_t kStatusPeriodMs = 5000;
bool radioReady = false;
uint16_t sequence = 0;
uint32_t lastStepMs = 0;
uint32_t lastTelemetryMs = 0;

// 只有這兩個狀態可以開 WiFi；一離開就自動關閉（D02）。
bool wifiAllowed() {
  return stateMachine.state() == FlightState::Config || stateMachine.state() == FlightState::Landed;
}

bool onGround() { return stateMachine.state() < FlightState::Boost; }

uint32_t telemetryPeriodMs() {
  if (stateMachine.state() == FlightState::Landed) return kGroundTelemetryMs;
  return onGround() ? settings.periodS * kGroundTelemetryMs : kFlightTelemetryMs;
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
  in.padRequested = padRequested || goOnce;
  const FlightState before = stateMachine.state();
  stateMachine.update(in);
  const bool goAccepted = goOnce;
  goOnce = false;
  recovery::update(now, stateMachine);
  if (stateMachine.state() != before) {
    Serial.printf("# state %s\n", flightStateName(stateMachine.state()));
    if (goAccepted && stateMachine.state() == FlightState::Pad) sensors::startSimulation(now);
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

// ---------------------------------------------------------------- 無線指令
void beginCommands() {
  // 開機次數存在晶片裡，每次加 1 當作 session，錄下來的舊指令在下次開機就失效。
  uint32_t boots = 0;
  if (storage.begin("avionics")) {
    boots = storage.getULong("boots", 0) + 1;
    if (storage.putULong("boots", boots) == 0) boots = 0;  // 存不進去就不開放無線指令
    RocketSettings saved = settings;
    saved.buzzer = storage.getBool("buzzer", saved.buzzer);
    saved.camera = storage.getBool("camera", saved.camera);
    saved.quality = storage.getUChar("quality", saved.quality);
    saved.periodS = storage.getUChar("period", saved.periodS);
    if (settingsValid(saved)) settings = saved;
  }
  static CommandReceiver receiver(kCommandKey, boots);
  commands = &receiver;
  Serial.printf("# radio commands %s\n", receiver.enabled() ? "on" : "off");
}

void saveSettings() {
  storage.putBool("buzzer", settings.buzzer);
  storage.putBool("camera", settings.camera);
  storage.putUChar("quality", settings.quality);
  storage.putUChar("period", settings.periodS);
}

// GO 的條件：感測器正常、記憶卡有在記錄、箭身直立不動。
bool readyForGo() {
  return reading.accelValid && reading.pressureValid && fabsf(reading.accelG - 1.0f) < 0.3f &&
         (flight_log::working() || sensors::simulated());  // 模擬版可以只用一塊空板練習
}

void runCommand(const Command& command) {
  settings.wifi = wifi_files::active();
  lastResult = applyCommand(command, stateMachine.state(), readyForGo(), &settings);
  if (lastResult == CommandResult::Applied) {
    if (command.id == CommandId::Go) {
      goOnce = true;
    } else if (command.id == CommandId::NoGo) {
      // 正在起飛時狀態機會拒絕，回報 WRONG STATE。
      if (stateMachine.cancelPad(millis())) {
        padRequested = false;
        sensors::holdSimulation();
        recovery::update(millis(), stateMachine);
        Serial.println("# state CONFIG");
      } else {
        lastResult = CommandResult::WrongState;
      }
    } else if (command.id == CommandId::CameraTest) {
      payloadTest = settings.cameraTest;  // 只是現在試一下，不存起來
    } else if (command.id == CommandId::Wifi) {
      if (!settings.wifi) {
        wifi_files::stop();
      } else if (padRequested || !wifi_files::start(millis())) {
        lastResult = CommandResult::NotReady;
      }
    } else {
      saveSettings();
      if (command.id == CommandId::Quality) qualityDue = true;
    }
  }
  Serial.printf("# radio command %u value %u: %s\n", static_cast<unsigned>(command.id),
                command.value, commandResultName(lastResult));
}

void serviceCommands(uint32_t now) {
  if (!radioReady || !commands->enabled()) return;
  const FlightState state = stateMachine.state();
  const bool listen = state == FlightState::Config || state == FlightState::Pad ||
                      state == FlightState::Landed;  // 落地後只收 WiFi 指令
  lora_link::setListening(listen);
  if (!listen) {
    statusDue = false;
    return;
  }
  uint8_t buffer[64];
  lora_link::Received received;
  if (lora_link::pollReceive(buffer, sizeof(buffer), &received) && received.error == 0) {
    Command command;
    const CommandReceiver::Check check = commands->receive(buffer, received.length, &command);
    if (check == CommandReceiver::Check::New) runCommand(command);
    if (check != CommandReceiver::Check::Ignore) {
      statusDue = true;
      statusDueMs = now + 60;  // 留時間給地面站改成接收，也讓 GO 先真的執行完
    }
  }
  static uint32_t lastStatusMs = 0;
  if (!statusDue && now - lastStatusMs >= kStatusPeriodMs) {
    statusDue = true;
    statusDueMs = now;
  }
  if (!statusDue || static_cast<int32_t>(now - statusDueMs) < 0 || lora_link::isSending()) return;
  settings.cameraTest = payloadTest;
  settings.wifi = wifi_files::active();
  const RocketStatus status = {commands->session(), commands->lastCounter(), lastResult, state, settings};
  uint8_t packet[kStatusSize];
  encodeStatus(status, kCommandKey, packet);
  if (lora_link::startSend(packet, sizeof(packet))) {
    statusDue = false;
    lastStatusMs = now;
  }
}

// 只從 USB 讀指令，給桌上測試用。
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
    if (strcmp(buffer, "PAD") == 0 && wifi_files::active()) {
      Serial.println("# pad rejected: wifi is on");
    } else if (strcmp(buffer, "PAD") == 0) {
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
      const int value = atoi(buffer + 8);
      if (value >= kMinJpegQuality && value <= kMaxJpegQuality) {
        settings.quality = static_cast<uint8_t>(value);
        saveSettings();
        qualityDue = true;
        Serial.printf("# quality %d\n", value);
      } else {
        Serial.println("# quality rejected: value not 8-40");
      }
    }
  }
}

// 酬載電源只看飛行階段，和回收輸出無關。地面上可以用 USB 指令先開來檢查。
void updatePayload(uint32_t now) {
  if (!onGround() || stateMachine.state() == FlightState::Pad) payloadTest = false;
  const bool flightWant = payloadPower.update(now, stateMachine.state());  // 每次都要呼叫，它要計時
  const bool want = (settings.camera && flightWant) || payloadTest;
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
      if (!payloadSeen) qualityDue = true;  // 相機剛開機，還不知道設定
      payloadSeen = true;
      payloadSeenMs = now;
    }
  }
  if (qualityDue && payloadSeen) {
    qualityDue = false;
    char command[32];
    if (formatSetQuality(settings.quality, command, sizeof(command)) > 0) Serial2.println(command);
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
  digitalWrite(pins::kBuzzer, buzz && settings.buzzer ? HIGH : LOW);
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
  beginCommands();
  if (sensors::simulated()) {
    // 沒有啟用無線指令時自動起飛；有啟用就停在發射架上，等地面站按 GO。
    if (radioReady && commands->enabled()) {
      sensors::holdSimulation();
    } else {
      padRequested = true;
    }
  }
  stateMachine.reset(millis());
  lastStepMs = millis();
}

void loop() {
  const uint32_t now = millis();
  lora_link::serviceSend();
  serviceCommands(now);
  sensors::serviceGps(now);
  serviceUsbCommands();
  wifi_files::service(now, wifiAllowed());
  if (now - lastStepMs >= kStepMs) step(now);
  // 設定回覆還在送時先等它送完，不要丟掉這一包遙測。
  if (now - lastTelemetryMs >= telemetryPeriodMs() && !lora_link::isSending()) {
    lastTelemetryMs = now;
    sendTelemetry(now);
  }
  updateIndicators(now);
  updatePayload(now);
  updateDisplay(now);
  reportDetect();
}
