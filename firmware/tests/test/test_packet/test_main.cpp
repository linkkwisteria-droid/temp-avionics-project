#include <string.h>
#include <unity.h>

#include "crc16.h"
#include "telemetry_packet.h"
#include "telemetry_text.h"

using namespace avionics;

void setUp() {}
void tearDown() {}

static TelemetryData sample() {
  TelemetryData d;
  d.sequence = 0x1234;
  d.timeMs = 0x89ABCDEF;
  d.state = FlightState::Coast;
  d.flags = kFlagSimulated | kFlagBatteryInvalid;
  d.altitudeM = 412.3f;
  d.velocityMps = -8.1f;
  d.accelG = -0.05f;
  d.batteryMv = 3987;
  d.latitudeE7 = 229967123;
  d.longitudeE7 = -1202200456;  // 負數：確認正負號有保留
  d.satellites = 11;
  return d;
}

void test_crc_known_value() {
  // "123456789" 是 CRC 的公開標準測試字串，CCITT-FALSE 的答案是 0x29B1。
  const char* text = "123456789";
  TEST_ASSERT_EQUAL_HEX16(0x29B1, crc16(reinterpret_cast<const uint8_t*>(text), 9));
}

void test_round_trip() {
  const TelemetryData in = sample();
  uint8_t bytes[kPacketSize];
  encodeTelemetry(in, bytes);
  TelemetryData out;
  TEST_ASSERT_TRUE(decodeTelemetry(bytes, sizeof(bytes), &out) == DecodeResult::Ok);
  TEST_ASSERT_EQUAL_UINT16(in.sequence, out.sequence);
  TEST_ASSERT_EQUAL_UINT32(in.timeMs, out.timeMs);
  TEST_ASSERT_TRUE(in.state == out.state);
  TEST_ASSERT_EQUAL_UINT16(in.flags, out.flags);
  TEST_ASSERT_FLOAT_WITHIN(0.051f, in.altitudeM, out.altitudeM);
  TEST_ASSERT_FLOAT_WITHIN(0.051f, in.velocityMps, out.velocityMps);
  TEST_ASSERT_FLOAT_WITHIN(0.0051f, in.accelG, out.accelG);
  TEST_ASSERT_EQUAL_UINT16(in.batteryMv, out.batteryMv);
  TEST_ASSERT_EQUAL_INT32(in.latitudeE7, out.latitudeE7);
  TEST_ASSERT_EQUAL_INT32(in.longitudeE7, out.longitudeE7);
  TEST_ASSERT_EQUAL_UINT8(in.satellites, out.satellites);
}

void test_byte_layout_matches_document() {
  // 固定住 byte 位置。這個測試失敗代表格式變了，docs/interfaces.md 也要改。
  uint8_t b[kPacketSize];
  encodeTelemetry(sample(), b);
  const uint8_t expected[28] = {0x4E, 0x01, 0x34, 0x12, 0xEF, 0xCD, 0xAB, 0x89, 0x05, 0x09,
                                0x00, 0x1B, 0x10, 0xAF, 0xFF, 0xFB, 0xFF, 0x93, 0x0F, 0x13, 0x05, 0xB5, 0x0D, 0x78, 0xE0, 0x57,
                                0xB8, 0x0B};
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected, b, 28);
}

void test_every_single_bit_error_is_rejected() {
  uint8_t bytes[kPacketSize];
  encodeTelemetry(sample(), bytes);
  for (size_t i = 0; i < kPacketSize; ++i) {
    for (int bit = 0; bit < 8; ++bit) {
      bytes[i] = static_cast<uint8_t>(bytes[i] ^ (1 << bit));
      TelemetryData out;
      TEST_ASSERT_FALSE(decodeTelemetry(bytes, sizeof(bytes), &out) == DecodeResult::Ok);
      bytes[i] = static_cast<uint8_t>(bytes[i] ^ (1 << bit));
    }
  }
}

static void refreshCrc(uint8_t* bytes) {
  const uint16_t crc = crc16(bytes, kPacketSize - 2);
  bytes[kPacketSize - 2] = static_cast<uint8_t>(crc & 0xFF);
  bytes[kPacketSize - 1] = static_cast<uint8_t>(crc >> 8);
}

void test_rejects_size_version_and_state() {
  uint8_t bytes[kPacketSize];
  TelemetryData out;
  encodeTelemetry(sample(), bytes);
  TEST_ASSERT_TRUE(decodeTelemetry(bytes, kPacketSize - 1, &out) == DecodeResult::WrongSize);
  TEST_ASSERT_TRUE(decodeTelemetry(bytes, 0, &out) == DecodeResult::WrongSize);

  bytes[1] = kPacketVersion + 1;
  refreshCrc(bytes);
  TEST_ASSERT_TRUE(decodeTelemetry(bytes, kPacketSize, &out) == DecodeResult::WrongVersion);

  encodeTelemetry(sample(), bytes);
  bytes[8] = kFlightStateCount;
  refreshCrc(bytes);
  TEST_ASSERT_TRUE(decodeTelemetry(bytes, kPacketSize, &out) == DecodeResult::BadState);
}

void test_missed_packets() {
  TEST_ASSERT_EQUAL_UINT16(0, missedPackets(10, 11));
  TEST_ASSERT_EQUAL_UINT16(3, missedPackets(10, 14));
  TEST_ASSERT_EQUAL_UINT16(0, missedPackets(65535, 0));
  TEST_ASSERT_EQUAL_UINT16(0, missedPackets(7, 7));
}

void test_text_line() {
  char line[160];
  TelemetryData d = sample();
  d.timeMs = 12345;
  TEST_ASSERT_TRUE(formatTelemetryLine(d, true, -87.5f, 9.3f, line, sizeof(line)) > 0);
  TEST_ASSERT_EQUAL_STRING("TLM,1,4660,12345,COAST,412.3,-8.1,-0.05,3987,9,22.9967123,-120.2200456,11,"
                           "-87.5,9.3", line);
  TEST_ASSERT_TRUE(formatTelemetryLine(d, false, 0, 0, line, sizeof(line)) > 0);
  TEST_ASSERT_EQUAL_STRING("TLM,1,4660,12345,COAST,412.3,-8.1,-0.05,3987,9,22.9967123,-120.2200456,11,,",
                           line);
  d.flags = kFlagGpsInvalid;  // 沒定位時經緯度留空，避免有人把舊座標當成現在位置
  TEST_ASSERT_TRUE(formatTelemetryLine(d, false, 0, 0, line, sizeof(line)) > 0);
  TEST_ASSERT_EQUAL_STRING("TLM,1,4660,12345,COAST,412.3,-8.1,-0.05,3987,64,,,11,,", line);
  char tooSmall[10];
  TEST_ASSERT_EQUAL_UINT32(0, formatTelemetryLine(d, false, 0, 0, tooSmall, sizeof(tooSmall)));
}

void test_text_can_be_read_back() {
  char line[160];
  TelemetryData d = sample();
  TEST_ASSERT_TRUE(formatTelemetryLine(d, true, -87.5f, 9.3f, line, sizeof(line)) > 0);
  TelemetryText t;
  TEST_ASSERT_TRUE(parseTelemetryLine(line, &t));
  TEST_ASSERT_TRUE(t.data.state == FlightState::Coast);
  TEST_ASSERT_EQUAL_UINT16(d.sequence, t.data.sequence);
  TEST_ASSERT_EQUAL_UINT32(d.timeMs, t.data.timeMs);
  TEST_ASSERT_FLOAT_WITHIN(0.06f, 412.3f, t.data.altitudeM);
  TEST_ASSERT_FLOAT_WITHIN(0.06f, -8.1f, t.data.velocityMps);
  TEST_ASSERT_INT32_WITHIN(1, d.latitudeE7, t.data.latitudeE7);
  TEST_ASSERT_INT32_WITHIN(1, d.longitudeE7, t.data.longitudeE7);
  TEST_ASSERT_TRUE(t.hasRadio);
  TEST_ASSERT_FLOAT_WITHIN(0.06f, -87.5f, t.rssiDbm);

  d.flags = kFlagGpsInvalid;
  formatTelemetryLine(d, false, 0, 0, line, sizeof(line));
  TEST_ASSERT_TRUE(parseTelemetryLine(line, &t));
  TEST_ASSERT_FALSE(t.hasRadio);
  TEST_ASSERT_TRUE(t.data.flags & kFlagGpsInvalid);
}

void test_bad_text_is_rejected() {
  const char* bad[] = {"", "# hello", "TLM,1,2", "TLM,0,1,2,PAD,0,0,0,0,0,,,0,,",
                       "TLM,1,1,2,FLYING,0,0,0,0,0,,,0,,", "TLM,1,1,2,PAD,x,0,0,0,0,,,0,,",
                       "TLM,1,1,2,PAD,0,0,0,0,0,,,0,,,"};
  TelemetryText t;
  for (const char* line : bad) TEST_ASSERT_FALSE_MESSAGE(parseTelemetryLine(line, &t), line);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_crc_known_value);
  RUN_TEST(test_round_trip);
  RUN_TEST(test_byte_layout_matches_document);
  RUN_TEST(test_every_single_bit_error_is_rejected);
  RUN_TEST(test_rejects_size_version_and_state);
  RUN_TEST(test_missed_packets);
  RUN_TEST(test_text_line);
  RUN_TEST(test_text_can_be_read_back);
  RUN_TEST(test_bad_text_is_rejected);
  return UNITY_END();
}
