// 地面接收韌體：收 LoRa 封包，檢查 CRC，再從 USB 印出一行文字給電腦。
//
// 同一行也從 GPIO47 送給地面站控制板，所以不接電腦時控制板仍有資料。
//
// 按鈕：左、右、確認用來改火箭的設定；GO / NO-GO 決定火箭能不能進入待發射。
// 指令只能從這塊板子的實體按鈕送出，電腦與網頁都不能送。
// 沒有設定 LORA_COMMAND_KEY 時只接收，不傳送任何東西到空中端。
#include <Arduino.h>

#include "board_pins.h"
#include "command_link.h"
#include "debounce.h"
#include "ground_menu.h"
#include "lora_link.h"
#include "radio_config.h"
#include "status_display.h"
#include "telemetry_packet.h"

using namespace avionics;

namespace {

bool radioReady = false;
lora_link::BeginResult beginResult = lora_link::BeginResult::Disabled;
uint32_t lastNoticeMs = 0;
TelemetryData last = {};
float lastRssi = 0.0f;
float maxAltitudeM = 0.0f;
uint32_t lastPacketMs = 0;
bool hasPacket = false;

const uint8_t kCommandKey[kSecretKeySize] = LORA_COMMAND_KEY;
CommandSender sender(kCommandKey);
GroundMenu menu;
GoButton goButton;
bool redraw = false;
const uint32_t kLinkLostMs = 12000;  // 遙測最慢設成 5 秒一包，漏一包還不算斷訊

// 燈與按鈕只相信火箭自己回報的狀態，不是「按過按鈕」。
bool linkOk(uint32_t now) { return hasPacket && now - lastPacketMs < kLinkLostMs; }
FlightState rocketState(uint32_t now) { return linkOk(now) ? last.state : FlightState::Boot; }

// 一般遙測沒有驗證碼，可能是同頻率的另一支火箭。
// 所以有密碼時，還要有驗證過的狀態也說在 PAD，才能顯示 GO。
bool rocketIsGo(uint32_t now) {
  if (rocketState(now) != FlightState::Pad) return false;
  return !sender.enabled() || (sender.linked(now) && sender.status().state == FlightState::Pad);
}

// 每 5 秒重印一次：USB 序列埠常在開機後才打開，只印一次會錯過。
void printNotReadyNotice(uint32_t now) {
  if (now - lastNoticeMs < 5000) return;
  lastNoticeMs = now;
  Serial1.println("# lora not ready");
  if (beginResult == lora_link::BeginResult::Disabled) {
    Serial.println("# lora disabled: see firmware/lib/lora_link/src/radio_local.example.h");
  } else {
    Serial.printf("# lora init failed, code %d\n", lora_link::lastError());
  }
}

bool rocketHeard = false;  // 剛收完火箭的封包，火箭馬上會開始聽
uint32_t rocketHeardMs = 0;

void printStatus() {
  const RocketSettings& s = sender.status().settings;
  Serial.printf("# rocket settings buzzer=%d camera=%d test=%d quality=%u period=%u wifi=%d\n", s.buzzer,
                s.camera, s.cameraTest, s.quality, s.periodS, s.wifi);
  // 指令回覆比下一包遙測早到，先更新狀態，GO 的燈才不會慢一拍。
  if (hasPacket) {
    last.state = sender.status().state;
    lastPacketMs = millis();
  }
  redraw = true;
}

void handlePacket() {
  static uint8_t buffer[64];
  lora_link::Received received;
  if (!lora_link::pollReceive(buffer, sizeof(buffer), &received)) return;

  if (received.error != 0) {
    Serial.printf("# rx error, code %d\n", received.error);
    return;
  }
  rocketHeardMs = millis();
  rocketHeard = true;
  if (sender.onPacket(buffer, received.length, millis())) {
    printStatus();
    return;
  }
  TelemetryData data;
  const DecodeResult result = decodeTelemetry(buffer, received.length, &data);
  if (result != DecodeResult::Ok) {
    Serial.printf("# dropped packet: %s\n", decodeResultName(result));
    return;
  }
  last = data;
  lastRssi = received.rssiDbm;
  lastPacketMs = millis();
  hasPacket = true;
  if (data.altitudeM > maxAltitudeM) maxAltitudeM = data.altitudeM;
  char line[160];
  if (formatTelemetryLine(data, true, received.rssiDbm, received.snrDb, line, sizeof(line)) > 0) {
    Serial.println(line);
    Serial1.println(line);
  }
  digitalWrite(pins::kStatusLed, !digitalRead(pins::kStatusLed));  // 每收到一包就變換一次
}

void request(const Command& command, uint32_t now) {
  const bool ok = sender.request(command, now);
  Serial.printf("# command %u value %u %s\n", static_cast<unsigned>(command.id), command.value,
                ok ? "requested" : "not sent: no link");
  redraw = true;
}

void serviceButtons(uint32_t now) {
  static Debounce left(20), right(20), okKey(20);
  const RocketSettings& current = sender.status().settings;
  const bool canEdit = sender.linked(now) && menu.editableIn(rocketState(now));
  Command command;
  const struct { Debounce& button; int pin; MenuKey key; } keys[] = {
      {left, pins::kGroundLeft, MenuKey::Left},
      {right, pins::kGroundRight, MenuKey::Right},
      {okKey, pins::kGroundOk, MenuKey::Ok}};
  for (const auto& k : keys) {
    if (!k.button.pressed(digitalRead(k.pin) == LOW, now)) continue;
    redraw = true;
    if (menu.press(k.key, current, canEdit, now, &command)) request(command, now);
  }
  menu.tick(canEdit, now);
  if (goButton.update(digitalRead(pins::kGroundGo) == LOW, rocketState(now), now, &command)) {
    request(command, now);
  }
  digitalWrite(pins::kGroundGoLed, rocketIsGo(now) ? HIGH : LOW);
  digitalWrite(pins::kGroundNoGoLed, rocketState(now) <= FlightState::Pad && !rocketIsGo(now) ? HIGH : LOW);
}

void serviceSender(uint32_t now) {
  static CommandSender::State shown = CommandSender::State::Idle;
  // 火箭送完後要一點時間才開始聽。
  const bool listening = rocketHeard && now - rocketHeardMs >= 25;
  uint8_t packet[kCommandSize];
  if (!lora_link::isSending()) {
    const size_t length = sender.poll(now, listening, packet);
    if (length > 0) lora_link::startSend(packet, length);
    if (listening) rocketHeard = false;
  }
  if (sender.state() == shown) return;
  shown = sender.state();
  redraw = true;
  if (shown == CommandSender::State::Done) {
    Serial.printf("# command result: %s\n", commandResultName(sender.result()));
  } else if (shown == CommandSender::State::NoReply) {
    Serial.println("# command result: no reply");
  }
}

// 畫面最下面一行：指令送到哪裡了。
void commandLine(uint32_t now, char (&out)[22]) {
  if (!sender.enabled()) {
    snprintf(out, sizeof(out), "COMMANDS OFF: NO KEY");
  } else if (goButton.holdingForGo()) {
    snprintf(out, sizeof(out), "KEEP HOLDING FOR GO");
  } else if (sender.state() == CommandSender::State::Waiting) {
    snprintf(out, sizeof(out), "SENDING...");
  } else if (sender.state() == CommandSender::State::NoReply) {
    snprintf(out, sizeof(out), "NO REPLY, CHECK STATE");
  } else if (sender.state() == CommandSender::State::Done) {
    snprintf(out, sizeof(out), "ROCKET: %s", commandResultName(sender.result()));
  } else {
    snprintf(out, sizeof(out), sender.linked(now) ? "READY" : "WAITING FOR ROCKET");
  }
}

// 不接電腦也不接控制板時，這塊板子自己就能當簡易地面站。
void updateDisplay(uint32_t now) {
  static uint32_t lastDrawMs = 0;
  if (!redraw && now - lastDrawMs < 500) return;
  redraw = false;
  lastDrawMs = now;
  char lines[status_display::kLineCount][22] = {};
  if (!radioReady) {
    snprintf(lines[0], sizeof(lines[0]), "%s",
             beginResult == lora_link::BeginResult::Disabled ? "frequency not set" : "radio failed");
    status_display::show("LORA OFF", lines);
    return;
  }
  const char* const go = !linkOk(now) ? "NO LINK" : rocketIsGo(now) ? "GO" : "NO-GO";
  if (menu.page() > 0) {
    char value[12];
    menu.valueText(sender.status().settings, value, sizeof(value));
    snprintf(lines[0], sizeof(lines[0]), "%s", go);
    if (!sender.linked(now)) {
      snprintf(lines[2], sizeof(lines[2]), "NO ROCKET SETTINGS");
    } else if (menu.editing()) {
      snprintf(lines[2], sizeof(lines[2]), "  <  %s  >", value);
      snprintf(lines[3], sizeof(lines[3]), "OK = SEND");
    } else {
      snprintf(lines[2], sizeof(lines[2]), "  %s", value);
      snprintf(lines[3], sizeof(lines[3]), menu.editableIn(last.state) ? "OK = CHANGE" : "LOCKED");
    }
    commandLine(now, lines[4]);
    status_display::show(menu.name(), lines);
    return;
  }
  if (!hasPacket) {
    commandLine(now, lines[4]);
    status_display::show("NO DATA", lines);
    return;
  }
  snprintf(lines[0], sizeof(lines[0]), "ALT %.1f m", last.altitudeM);
  snprintf(lines[1], sizeof(lines[1]), "MAX %.1f m", maxAltitudeM);
  snprintf(lines[2], sizeof(lines[2]), "BAT %.2fV SAT %u", last.batteryMv / 1000.0, last.satellites);
  // WiFi 開著時 GO 會被拒絕，要讓人看得到原因。
  const char* const note = !sender.linked(now) ? "" : sender.status().settings.wifi ? " WIFI ON"
                           : !sender.status().settings.buzzer ? " BUZ OFF" : "";
  snprintf(lines[3], sizeof(lines[3]), "%.0fdBm %lus%s", lastRssi,
           static_cast<unsigned long>((now - lastPacketMs) / 1000),
           note);
  commandLine(now, lines[4]);
  char title[20];
  snprintf(title, sizeof(title), "%s %s", flightStateName(last.state),
           last.state <= FlightState::Pad || !linkOk(now) ? go : "");
  status_display::show(title, lines);
}

}  // namespace

void setup() {
  Serial.begin(115200);
  status_display::begin();
  Serial1.begin(115200, SERIAL_8N1, -1, pins::kGroundUartTx);
  pinMode(pins::kStatusLed, OUTPUT);
  digitalWrite(pins::kStatusLed, LOW);
  for (int pin : {pins::kGroundLeft, pins::kGroundRight, pins::kGroundOk, pins::kGroundGo}) {
    pinMode(pin, INPUT_PULLUP);
  }
  for (int pin : {pins::kGroundGoLed, pins::kGroundNoGoLed}) {
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT);
  }

  beginResult = lora_link::begin();
  if (beginResult == lora_link::BeginResult::Ready) {
    lora_link::setListening(true);
    radioReady = lora_link::lastError() == 0;
    if (!radioReady) beginResult = lora_link::BeginResult::Failed;
  }
}

void loop() {
  const uint32_t now = millis();
  serviceButtons(now);
  if (radioReady) {
    lora_link::serviceSend();
    handlePacket();
    serviceSender(millis());
  } else {
    printNotReadyNotice(millis());
  }
  updateDisplay(millis());
}
