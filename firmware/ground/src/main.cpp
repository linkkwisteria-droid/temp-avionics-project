// 地面接收韌體：收 LoRa 封包，檢查 CRC，再從 USB 印出一行文字給電腦。
//
// 同一行也從 GPIO47 送給地面站控制板，所以不接電腦時控制板仍有資料。
// 只接收，不傳送任何東西到空中端。
#include <Arduino.h>

#include "board_pins.h"
#include "lora_link.h"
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

void handlePacket() {
  uint8_t buffer[64];
  lora_link::Received received;
  if (!lora_link::pollReceive(buffer, sizeof(buffer), &received)) return;

  if (received.error != 0) {
    Serial.printf("# rx error, code %d\n", received.error);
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

// 不接電腦也不接控制板時，這塊板子自己就能當簡易地面站。
void updateDisplay(uint32_t now) {
  static uint32_t lastDrawMs = 0;
  if (now - lastDrawMs < 500) return;
  lastDrawMs = now;
  char lines[status_display::kLineCount][22] = {};
  if (!radioReady) {
    snprintf(lines[0], sizeof(lines[0]), "%s",
             beginResult == lora_link::BeginResult::Disabled ? "frequency not set" : "radio failed");
    status_display::show("LORA OFF", lines);
    return;
  }
  if (!hasPacket) {
    status_display::show("NO DATA", lines);
    return;
  }
  snprintf(lines[0], sizeof(lines[0]), "ALT %.1f m", last.altitudeM);
  snprintf(lines[1], sizeof(lines[1]), "MAX %.1f m", maxAltitudeM);
  snprintf(lines[2], sizeof(lines[2]), "BAT %.2fV SAT %u", last.batteryMv / 1000.0, last.satellites);
  snprintf(lines[3], sizeof(lines[3]), "RSSI %.0f dBm", lastRssi);
  snprintf(lines[4], sizeof(lines[4]), "LAST %lu s ago",
           static_cast<unsigned long>((now - lastPacketMs) / 1000));
  status_display::show(flightStateName(last.state), lines);
}

}  // namespace

void setup() {
  Serial.begin(115200);
  status_display::begin();
  Serial1.begin(115200, SERIAL_8N1, -1, pins::kGroundUartTx);
  pinMode(pins::kStatusLed, OUTPUT);
  digitalWrite(pins::kStatusLed, LOW);

  beginResult = lora_link::begin();
  if (beginResult == lora_link::BeginResult::Ready) {
    radioReady = lora_link::startReceive();
    if (!radioReady) beginResult = lora_link::BeginResult::Failed;
  }
}

void loop() {
  if (radioReady) {
    handlePacket();
  } else {
    printNotReadyNotice(millis());
  }
  updateDisplay(millis());
}
