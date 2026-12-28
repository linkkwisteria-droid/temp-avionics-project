// 地面接收韌體：收 LoRa 封包，檢查 CRC，再從 USB 印出一行文字給電腦。
//
// 只接收，不傳送任何東西到空中端。
#include <Arduino.h>

#include "board_pins.h"
#include "lora_link.h"
#include "telemetry_packet.h"

using namespace avionics;

namespace {

bool radioReady = false;
lora_link::BeginResult beginResult = lora_link::BeginResult::Disabled;
uint32_t lastNoticeMs = 0;

// 每 5 秒重印一次：USB 序列埠常在開機後才打開，只印一次會錯過。
void printNotReadyNotice(uint32_t now) {
  if (now - lastNoticeMs < 5000) return;
  lastNoticeMs = now;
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
  char line[128];
  if (formatTelemetryLine(data, true, received.rssiDbm, received.snrDb, line, sizeof(line)) > 0) {
    Serial.println(line);
  }
  digitalWrite(pins::kStatusLed, !digitalRead(pins::kStatusLed));  // 每收到一包就變換一次
}

}  // namespace

void setup() {
  Serial.begin(115200);
  pinMode(pins::kStatusLed, OUTPUT);
  digitalWrite(pins::kStatusLed, HIGH);  // HIGH = 熄滅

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
}
