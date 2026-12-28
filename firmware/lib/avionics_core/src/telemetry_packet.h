#pragma once
#include <stddef.h>
#include <stdint.h>

#include "flight_state.h"

// 遙測封包 v1（草案，加入 GPS）。格式說明在 docs/interfaces.md，兩邊必須一致。
namespace avionics {

const uint8_t kPacketMagic = 0x4E;    // 'N'，用來快速排除別人的 LoRa 封包
const uint8_t kPacketVersion = 1;
const size_t kPacketSize = 30;

enum TelemetryFlag : uint16_t {
  kFlagSimulated = 1u << 0,        // 模擬資料，不可當成真實飛行
  kFlagAltitudeInvalid = 1u << 1,
  kFlagAccelInvalid = 1u << 2,
  kFlagBatteryInvalid = 1u << 3,
  kFlagSelfTestFailed = 1u << 4,
  kFlagStateTimeout = 1u << 5,     // 曾有狀態是因為逾時才轉換
  kFlagGpsInvalid = 1u << 6,       // 沒有定位，經緯度不可使用
  kFlagLogFailed = 1u << 7,        // microSD 沒有在記錄
};

struct TelemetryData {
  uint16_t sequence;     // 每包加 1，地面用來算掉了幾包；65535 後回到 0
  uint32_t timeMs;       // 開機後的毫秒數
  FlightState state;
  uint16_t flags;
  float altitudeM;       // 相對發射架的高度
  float velocityMps;     // 向上為正
  float accelG;          // 沿箭身方向；靜止直立時約 +1 g
  uint16_t batteryMv;
  int32_t latitudeE7;    // 緯度乘以 10^7。用整數，因為 float 只準到約 1 m
  int32_t longitudeE7;
  uint8_t satellites;
};

enum class DecodeResult : uint8_t { Ok, WrongSize, WrongMagic, WrongVersion, BadCrc, BadState };

const char* decodeResultName(DecodeResult result);

// out 至少要有 kPacketSize 個 byte。
void encodeTelemetry(const TelemetryData& in, uint8_t* out);

// 只有回傳 Ok 時才會寫入 out。
DecodeResult decodeTelemetry(const uint8_t* in, size_t length, TelemetryData* out);

// 兩個序號之間掉了幾包。用 uint16 相減，所以 65535 -> 0 也算得對。
uint16_t missedPackets(uint16_t previous, uint16_t current);

// 轉成電腦端讀的一行文字（"TLM,..."，不含換行）。
// 沒有經過無線電時 hasRadio 設 false，rssi 與 snr 會留空。
// 回傳寫入的字數；緩衝區不夠時回傳 0。
size_t formatTelemetryLine(const TelemetryData& data, bool hasRadio, float rssiDbm, float snrDb,
                           char* out, size_t outSize);

}  // namespace avionics
