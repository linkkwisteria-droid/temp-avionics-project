#include "lora_link.h"

#include <Arduino.h>
#include <RadioLib.h>
#include <SPI.h>

#include "board_pins.h"
#include "radio_config.h"

namespace lora_link {

namespace {

SX1262 radio = new Module(pins::kLoraNss, pins::kLoraDio1, pins::kLoraReset, pins::kLoraBusy);

// DIO1 變高代表「送完了」或「收到了」。
// volatile：中斷隨時會改它，要求編譯器每次都重新讀取。
volatile bool dio1Fired = false;
bool sending = false;
bool receiving = false;
bool listening = false;
uint32_t sendStartedMs = 0;
int errorCode = RADIOLIB_ERR_NONE;

// 遠大於一包的傳送時間。超過就當作失敗，避免永遠等不到完成訊號而再也不送。
const uint32_t kSendTimeoutMs = 1000;

void IRAM_ATTR onDio1() { dio1Fired = true; }

}  // namespace

BeginResult begin() {
  if (LORA_FREQUENCY_HZ == 0) return BeginResult::Disabled;

  SPI.begin(pins::kLoraSck, pins::kLoraMiso, pins::kLoraMosi, pins::kLoraNss);

  // DIO3 供電給板上的 TCXO。1.8 V 取自 Meshtastic 對同一塊板的設定，待實機驗證。
  radio.tcxoVoltage = RadioLibTCXOVoltage_t::Voltage1V8;

  ConfigLoRa_t config;
  config.frequency = LORA_FREQUENCY_HZ;
  config.bandwidth = kLoraBandwidthHz;
  config.spreadingFactor = kLoraSpreadingFactor;
  config.codingRate = kLoraCodingRate;
  config.syncWord = RADIOLIB_LORA_SYNC_WORD_PRIVATE;
  config.power = LORA_TX_POWER_DBM;
  config.preambleLength = kLoraPreambleLength;
  errorCode = radio.begin(config);
  if (errorCode != RADIOLIB_ERR_NONE) return BeginResult::Failed;

  // 收發切換由 SX1262 的 DIO2 自動控制，參考 Meshtastic 對同一塊板的設定，待實機驗證。
  errorCode = radio.setDio2AsRfSwitch(true);
  if (errorCode != RADIOLIB_ERR_NONE) return BeginResult::Failed;
  radio.setDio1Action(onDio1);
  return BeginResult::Ready;
}

int lastError() { return errorCode; }

bool startSend(const uint8_t* data, size_t length) {
  if (sending) return false;
  receiving = false;
  dio1Fired = false;
  errorCode = radio.startTransmit(data, length);
  sending = errorCode == RADIOLIB_ERR_NONE;
  sendStartedMs = millis();
  if (!sending && listening) startReceive();
  return sending;
}

void serviceSend() {
  if (!sending) return;
  if (dio1Fired || millis() - sendStartedMs > kSendTimeoutMs) {
    dio1Fired = false;
    radio.finishTransmit();
    sending = false;
    if (listening) startReceive();
  }
}

bool isSending() { return sending; }

void setListening(bool on) {
  if (on == listening) return;
  listening = on;
  if (sending) return;  // 送完時 serviceSend() 會依新的設定處理
  if (on) {
    startReceive();
  } else {
    receiving = false;
    radio.standby();
  }
}

bool startReceive() {
  dio1Fired = false;
  errorCode = radio.startReceive();
  receiving = errorCode == RADIOLIB_ERR_NONE;
  return receiving;
}

bool pollReceive(uint8_t* buffer, size_t bufferSize, Received* out) {
  if (!receiving || !dio1Fired) return false;
  dio1Fired = false;
  out->length = radio.getPacketLength();
  const size_t toRead = out->length < bufferSize ? out->length : bufferSize;
  out->error = radio.readData(buffer, toRead);
  out->rssiDbm = radio.getRSSI();
  out->snrDb = radio.getSNR();
  startReceive();
  return true;
}

}  // namespace lora_link
