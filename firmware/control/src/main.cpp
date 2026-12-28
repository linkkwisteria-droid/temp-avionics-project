// 地面站控制板。
//
// 這塊板子不會傳送任何東西給火箭：雲台指令只控制地面的兩顆舵機，
// WiFi 網頁只能看資料。
//
// 分成兩個工作：
// - controlTask：按鈕、搖桿、舵機。每 10 ms 一次，優先執行，網頁變慢也不會影響雲台。
// - loop()：遙測、OLED、網頁、圖傳、USB。
#include <Arduino.h>
#include <U8g2lib.h>
#include <WebServer.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <Wire.h>

#include "control_pins.h"
#include "debounce.h"
#include "gimbal_mode.h"
#include "public_page.h"
#include "telemetry_text.h"
#include "video_link.h"

#if __has_include("ground_wifi.h")
#include "ground_wifi.h"
#endif

using namespace avionics;

namespace {

// ---------------------------------------------------------------- 設定
// 舵機：脈寬範圍依 SG90 常見值，每顆不同，裝好後要實測。
// 左右各留 5 度，不讓舵機頂到自己的極限而一直堵轉發熱。
const ServoConfig kPanConfig = {-85.0f, 85.0f, 90.0f, -1.0f, 500, 2400, 300.0f};
const ServoConfig kTiltConfig = {0.0f, 90.0f, 45.0f, 1.0f, 500, 2400, 300.0f};
const uint32_t kServoHz = 50;
const uint8_t kServoBits = 14;

const uint16_t kVideoPort = 5600;
const size_t kFrameCapacity = 120000;
const uint32_t kLinkLostMs = 5000;
const int kMaxViewers = 8;

// ---------------------------------------------------------------- 共用狀態
SemaphoreHandle_t gimbalLock;
GimbalController gimbal(kPanConfig, kTiltConfig);
volatile bool ackPressed = false;
volatile bool markPressed = false;

TelemetryText latest = {};
bool hasTelemetry = false;
uint32_t lastTelemetryMs = 0;
float maxAltitudeM = 0.0f;
bool alarmActive = false;
bool alarmSilenced = false;
uint32_t markCount = 0;

// 最近的資料，給網頁下載。約每秒一筆，保留 30 分鐘。
struct Sample {
  uint32_t timeMs;
  int32_t latitudeE7, longitudeE7;
  float altitudeM, velocityMps, accelG;
  int16_t rssi;
  uint8_t state;
};
const size_t kHistory = 1800;
Sample* history = nullptr;
size_t historyCount = 0;

U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
bool oledReady = false;
WebServer server(80);
WiFiUDP udp;
bool wifiReady = false;
uint8_t* frameBuffer = nullptr;
VideoAssembler* assembler = nullptr;

// ---------------------------------------------------------------- 雲台
void writeServo(int pin, uint16_t pulseUs) {
  const uint32_t periodUs = 1000000UL / kServoHz;
  ledcWrite(pin, (static_cast<uint64_t>(pulseUs) << kServoBits) / periodUs);
}

float joystickAxis(int pin, int center) {
  return constrain((analogRead(pin) - center) / 2048.0f, -1.0f, 1.0f);
}

void controlTask(void*) {
  // 開機時量一次中心點：每支搖桿的中心都不太一樣。開機時不要碰搖桿。
  int centerX = 0;
  int centerY = 0;
  for (int i = 0; i < 16; ++i) {
    centerX += analogRead(pins::kJoystickX);
    centerY += analogRead(pins::kJoystickY);
    vTaskDelay(pdMS_TO_TICKS(2));
  }
  centerX /= 16;
  centerY /= 16;
  // 沒接搖桿時腳位浮接，讀值會亂跳；中心離一半太遠就不使用搖桿。
  const bool joystickOk = abs(centerX - 2048) < 500 && abs(centerY - 2048) < 500;

  Debounce autoButton(20), holdButton(20), homeButton(20), markButton(20), ackButton(20);
  uint32_t last = millis();
  TickType_t wake = xTaskGetTickCount();
  for (;;) {
    vTaskDelayUntil(&wake, pdMS_TO_TICKS(10));
    const uint32_t now = millis();
    GimbalInputs in = {};
    in.timeMs = now;
    // 按鈕另一端接 GND，所以按下時讀到 LOW。
    in.autoPressed = autoButton.pressed(digitalRead(pins::kButtonAuto) == LOW, now);
    in.holdPressed = holdButton.pressed(digitalRead(pins::kButtonHold) == LOW, now);
    in.homePressed = homeButton.pressed(digitalRead(pins::kButtonHome) == LOW, now);
    if (markButton.pressed(digitalRead(pins::kButtonMark) == LOW, now)) markPressed = true;
    if (ackButton.pressed(digitalRead(pins::kButtonAck) == LOW, now)) ackPressed = true;
    if (joystickOk) {
      in.joystickX = joystickAxis(pins::kJoystickX, centerX);
      in.joystickY = joystickAxis(pins::kJoystickY, centerY);
    }
    xSemaphoreTake(gimbalLock, portMAX_DELAY);
    gimbal.update(in, (now - last) / 1000.0f);
    const uint16_t pan = gimbal.panPulseUs();
    const uint16_t tilt = gimbal.tiltPulseUs();
    xSemaphoreGive(gimbalLock);
    last = now;
    writeServo(pins::kPanServo, pan);
    writeServo(pins::kTiltServo, tilt);
  }
}

// ---------------------------------------------------------------- 遙測
void storeSample(const TelemetryText& t) {
  if (history == nullptr) return;
  if (historyCount == kHistory) {
    // 滿了就丟掉最舊的十分之一；每次只丟一筆的話，每秒都要搬整塊記憶體。
    const size_t drop = kHistory / 10;
    memmove(history, history + drop, (kHistory - drop) * sizeof(Sample));
    historyCount -= drop;
  }
  Sample& s = history[historyCount++];
  const bool gpsOk = !(t.data.flags & kFlagGpsInvalid);
  s = {t.data.timeMs,      gpsOk ? t.data.latitudeE7 : 0, gpsOk ? t.data.longitudeE7 : 0,
       t.data.altitudeM,   t.data.velocityMps,            t.data.accelG,
       static_cast<int16_t>(t.hasRadio ? t.rssiDbm : 0),  static_cast<uint8_t>(t.data.state)};
}

void onTelemetryLine(const char* line, uint32_t now) {
  Serial.println(line);  // 原樣轉給電腦，存檔與解析都在電腦做
  TelemetryText t;
  if (!parseTelemetryLine(line, &t)) return;
  // 空中端重開機後時間會倒退，最高高度要重新計算。
  if (hasTelemetry && t.data.timeMs < latest.data.timeMs) maxAltitudeM = 0.0f;
  latest = t;
  hasTelemetry = true;
  lastTelemetryMs = now;
  if (!(t.data.flags & kFlagAltitudeInvalid) && t.data.altitudeM > maxAltitudeM) {
    maxAltitudeM = t.data.altitudeM;
  }
  storeSample(t);
}

template <size_t N>
bool readLine(Stream& stream, char (&buffer)[N], size_t* length, bool* overflow) {
  while (stream.available() > 0) {
    const char c = static_cast<char>(stream.read());
    if (c == '\r') continue;
    if (c == '\n') {
      buffer[*length] = '\0';
      const bool good = *length > 0 && !*overflow;
      *length = 0;
      *overflow = false;
      if (good) return true;
      continue;
    }
    if (*length < N - 1) {
      buffer[(*length)++] = c;
    } else {
      *overflow = true;  // 太長的行整行丟掉，不要把半行當成指令
    }
  }
  return false;
}

void serviceTelemetry(uint32_t now) {
  static char line[200];
  static size_t length = 0;
  static bool overflow = false;
  while (readLine(Serial1, line, &length, &overflow)) onTelemetryLine(line, now);
}

// ---------------------------------------------------------------- 電腦指令
void serviceComputer(uint32_t now) {
  static char line[64];
  static size_t length = 0;
  static bool overflow = false;
  while (readLine(Serial, line, &length, &overflow)) {
    AimCommand command;
    xSemaphoreTake(gimbalLock, portMAX_DELAY);
    if (parseAimCommand(line, &command)) {
      gimbal.aim(command, now);
    } else if (strcmp(line, "MODE,AUTO") == 0) {
      gimbal.requestMode(GimbalMode::Auto);
    } else if (strcmp(line, "MODE,HOLD") == 0) {
      gimbal.requestMode(GimbalMode::Hold);
    } else if (strcmp(line, "MODE,HOME") == 0) {
      gimbal.requestHome();
    }
    xSemaphoreGive(gimbalLock);
    if (strcmp(line, "ACK") == 0) ackPressed = true;
  }
}

void reportGimbal(uint32_t now) {
  static uint32_t last = 0;
  if (now - last < 200) return;
  last = now;
  xSemaphoreTake(gimbalLock, portMAX_DELAY);
  const GimbalMode mode = gimbal.mode();
  const float pan = gimbal.panDeg();
  const float tilt = gimbal.tiltDeg();
  const bool stale = gimbal.aimStale();
  xSemaphoreGive(gimbalLock);
  Serial.printf("GMB,%s,%.1f,%.1f,%d\n", gimbalModeName(mode), pan, tilt, stale ? 1 : 0);
  digitalWrite(pins::kLedTrack, mode == GimbalMode::Auto && (!stale || (now % 400) < 200));
}

// ---------------------------------------------------------------- 警報與 OLED
void updateAlarm(uint32_t now) {
  const bool lost = hasTelemetry && now - lastTelemetryMs > kLinkLostMs;
  const uint16_t bad = kFlagSelfTestFailed | kFlagLogFailed | kFlagAltitudeInvalid | kFlagAccelInvalid;
  const bool active = lost || (hasTelemetry && (latest.data.flags & bad) != 0);
  if (!active) alarmSilenced = false;  // 解除後再發生，要重新響
  alarmActive = active;
  if (ackPressed) {
    ackPressed = false;
    alarmSilenced = alarmActive;
    Serial.println("BTN,ACK");
  }
  if (markPressed) {
    markPressed = false;
    Serial.printf("BTN,MARK,%lu\n", static_cast<unsigned long>(++markCount));
  }
  digitalWrite(pins::kBuzzer, alarmActive && !alarmSilenced && (now % 1000) < 150);
  digitalWrite(pins::kLedAlarm, alarmActive);
  digitalWrite(pins::kLedLink, hasTelemetry && !lost);
}

void updateOled(uint32_t now) {
  static uint32_t last = 0;
  if (!oledReady || now - last < 250) return;
  last = now;
  char text[32];
  oled.clearBuffer();
  if (!hasTelemetry) {
    oled.setFont(u8g2_font_7x14B_tf);
    oled.drawStr(0, 14, "NO DATA");
  } else {
    oled.setFont(u8g2_font_7x14B_tf);
    snprintf(text, sizeof(text), "%s%s", flightStateName(latest.data.state),
             latest.data.flags & kFlagSimulated ? " SIM" : "");
    oled.drawStr(0, 12, text);
    oled.setFont(u8g2_font_logisoso20_tn);
    snprintf(text, sizeof(text), "%.0f", static_cast<double>(latest.data.altitudeM));
    oled.drawStr(0, 38, text);
    oled.setFont(u8g2_font_6x10_tf);
    oled.drawStr(oled.getDisplayWidth() - 60, 26, "m");
    snprintf(text, sizeof(text), "%.0f m/s", static_cast<double>(latest.data.velocityMps));
    oled.drawStr(76, 38, text);
    const uint32_t age = (now - lastTelemetryMs) / 1000;
    if (age > kLinkLostMs / 1000) {
      snprintf(text, sizeof(text), "LOST %lus", static_cast<unsigned long>(age));
    } else if (latest.hasRadio) {
      snprintf(text, sizeof(text), "%.0fdBm GPS%u", static_cast<double>(latest.rssiDbm),
               latest.data.satellites);
    } else {
      snprintf(text, sizeof(text), "GPS%u", latest.data.satellites);
    }
    oled.drawStr(0, 51, text);
  }
  xSemaphoreTake(gimbalLock, portMAX_DELAY);
  snprintf(text, sizeof(text), "%s P%.0f T%.0f W%d", gimbalModeName(gimbal.mode()),
           static_cast<double>(gimbal.panDeg()), static_cast<double>(gimbal.tiltDeg()),
           wifiReady ? WiFi.softAPgetStationNum() : 0);
  xSemaphoreGive(gimbalLock);
  oled.setFont(u8g2_font_6x10_tf);
  oled.drawStr(0, 63, text);
  oled.sendBuffer();
}

// ---------------------------------------------------------------- 唯讀網頁
[[maybe_unused]] void handleLive() {
  if (!hasTelemetry) {
    server.send(200, "application/json", "{}");
    return;
  }
  const TelemetryData& d = latest.data;
  String json;
  json.reserve(1200);
  char part[200];
  snprintf(part, sizeof(part),
           "{\"state\":\"%s\",\"alt\":%.1f,\"max\":%.1f,\"vel\":%.1f,\"age\":%lu,\"sim\":%s,",
           flightStateName(d.state), static_cast<double>(d.altitudeM),
           static_cast<double>(maxAltitudeM), static_cast<double>(d.velocityMps),
           static_cast<unsigned long>(millis() - lastTelemetryMs),
           d.flags & kFlagSimulated ? "true" : "false");
  json += part;
  if (latest.hasRadio) {
    snprintf(part, sizeof(part), "\"rssi\":%.1f,", static_cast<double>(latest.rssiDbm));
  } else {
    snprintf(part, sizeof(part), "\"rssi\":null,");
  }
  json += part;
  if (d.flags & kFlagGpsInvalid) {
    json += "\"lat\":null,\"lon\":null,";
  } else {
    snprintf(part, sizeof(part), "\"lat\":%.7f,\"lon\":%.7f,", d.latitudeE7 / 1e7, d.longitudeE7 / 1e7);
    json += part;
  }
  json += "\"track\":[";
  const size_t first = historyCount > 120 ? historyCount - 120 : 0;
  for (size_t i = first; i < historyCount; ++i) {
    snprintf(part, sizeof(part), "%s%.0f", i == first ? "" : ",", static_cast<double>(history[i].altitudeM));
    json += part;
  }
  json += "]}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

[[maybe_unused]] void handleCsv() {
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.sendHeader("Content-Disposition", "attachment; filename=ncku-isp-telemetry.csv");
  server.send(200, "text/csv", "");
  server.sendContent("time_ms,state,altitude_m,velocity_mps,accel_g,lat_e7,lon_e7,rssi_dbm\n");
  String block;
  block.reserve(2200);
  char row[120];
  for (size_t i = 0; i < historyCount; ++i) {
    const Sample& s = history[i];
    snprintf(row, sizeof(row), "%lu,%s,%.1f,%.1f,%.2f,%ld,%ld,%d\n", static_cast<unsigned long>(s.timeMs),
             flightStateName(static_cast<FlightState>(s.state)), static_cast<double>(s.altitudeM),
             static_cast<double>(s.velocityMps), static_cast<double>(s.accelG),
             static_cast<long>(s.latitudeE7), static_cast<long>(s.longitudeE7), s.rssi);
    block += row;
    if (block.length() > 2000) {
      server.sendContent(block);
      block = "";
    }
  }
  if (block.length() > 0) server.sendContent(block);
  server.sendContent("");
}

void beginWifi() {
#ifdef GROUND_WIFI_SSID
  WiFi.mode(WIFI_AP);
  // 密碼少於 8 個字時 softAP 會失敗，不會變成沒有密碼的熱點。
  if (strlen(GROUND_WIFI_PASSWORD) < 8 ||
      !WiFi.softAP(GROUND_WIFI_SSID, GROUND_WIFI_PASSWORD, GROUND_WIFI_CHANNEL, 0, kMaxViewers)) {
    Serial.println("# wifi failed: check ground_wifi.h");
    return;
  }
  wifiReady = true;
  server.on("/", HTTP_GET, [] { server.send_P(200, "text/html; charset=utf-8", kPublicPage); });
  server.on("/api/live", HTTP_GET, handleLive);
  server.on("/data.csv", HTTP_GET, handleCsv);
  server.begin();
  udp.begin(kVideoPort);
  Serial.printf("# wifi ready: http://%s/\n", WiFi.softAPIP().toString().c_str());
#else
  Serial.println("# wifi disabled: see firmware/control/include/ground_wifi.example.h");
#endif
}

// ---------------------------------------------------------------- 圖傳
void serviceVideo() {
  if (!wifiReady || assembler == nullptr) return;
  static uint8_t packet[kVideoPacketMax];
  for (int i = 0; i < 64; ++i) {  // 每次最多處理 64 包，留時間給其他工作
    if (udp.parsePacket() <= 0) return;
    const int length = udp.read(packet, sizeof(packet));
    if (length <= 0 || !assembler->add(packet, static_cast<size_t>(length))) continue;
    if (!Serial) continue;  // 沒接電腦就不送
    uint8_t header[kUsbFrameHeaderSize];
    writeUsbFrameHeader(assembler->frame(), assembler->frameSize(), header);
    Serial.write(header, sizeof(header));
    Serial.write(assembler->frame(), assembler->frameSize());
  }
}

}  // namespace

void setup() {
  Serial.setTxBufferSize(4096);
  Serial.begin(115200);
  Serial.setTxTimeoutMs(50);
  const int outputs[] = {pins::kBuzzer, pins::kLedLink, pins::kLedTrack, pins::kLedAlarm};
  for (int pin : outputs) {
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT);
  }
  const int buttons[] = {pins::kButtonAuto, pins::kButtonHold, pins::kButtonHome, pins::kButtonMark,
                         pins::kButtonAck};
  for (int pin : buttons) pinMode(pin, INPUT_PULLUP);

  Serial1.setRxBufferSize(2048);
  Serial1.begin(115200, SERIAL_8N1, pins::kTelemetryRx, -1);

  Wire.begin(pins::kI2cSda, pins::kI2cScl);
  Wire.setTimeOut(20);
  Wire.beginTransmission(0x3C);
  oledReady = Wire.endTransmission() == 0;  // 沒接 OLED 也能正常運作
  if (oledReady) oled.begin();

  history = static_cast<Sample*>(ps_malloc(kHistory * sizeof(Sample)));
  frameBuffer = static_cast<uint8_t*>(ps_malloc(kFrameCapacity));
  if (frameBuffer != nullptr) {
    static VideoAssembler instance(frameBuffer, kFrameCapacity);
    assembler = &instance;
  } else {
    Serial.println("# no PSRAM: video and history disabled");
  }

  gimbalLock = xSemaphoreCreateMutex();
  ledcAttach(pins::kPanServo, kServoHz, kServoBits);
  ledcAttach(pins::kTiltServo, kServoHz, kServoBits);
  xTaskCreatePinnedToCore(controlTask, "control", 4096, nullptr, 5, nullptr, 1);
  beginWifi();
}

void loop() {
  const uint32_t now = millis();
  serviceTelemetry(now);
  serviceComputer(now);
  serviceVideo();
  updateAlarm(now);
  reportGimbal(now);
  updateOled(now);
  if (wifiReady) server.handleClient();
  delay(1);
}
