#include <string.h>
#include <unity.h>

#include "payload_link.h"

using namespace avionics;

void setUp() {}
void tearDown() {}

void test_avionics_status_round_trip() {
  char line[40];
  const AvionicsStatus sent = {FlightState::Descent, 4294967295u};
  TEST_ASSERT_GREATER_THAN(0, formatAvionicsStatus(sent, line, sizeof(line)));
  TEST_ASSERT_EQUAL_STRING("AV,6,4294967295", line);
  AvionicsStatus got = {};
  TEST_ASSERT_TRUE(parseAvionicsStatus(line, &got));
  TEST_ASSERT_TRUE(got.state == FlightState::Descent);
  TEST_ASSERT_EQUAL_UINT32(4294967295u, got.timeMs);
}

void test_bad_status_is_rejected() {
  AvionicsStatus got = {FlightState::Pad, 7};
  TEST_ASSERT_FALSE(parseAvionicsStatus("AV,8,100", &got));
  TEST_ASSERT_FALSE(parseAvionicsStatus("AV,3", &got));
  TEST_ASSERT_FALSE(parseAvionicsStatus("AV,3,100x", &got));
  TEST_ASSERT_FALSE(parseAvionicsStatus("", &got));
  TEST_ASSERT_TRUE(got.state == FlightState::Pad);
  TEST_ASSERT_EQUAL_UINT32(7, got.timeMs);
}

void test_quality_limits() {
  char line[40];
  int quality = 0;
  TEST_ASSERT_EQUAL(0, formatSetQuality(7, line, sizeof(line)));
  TEST_ASSERT_EQUAL(0, formatSetQuality(41, line, sizeof(line)));
  TEST_ASSERT_GREATER_THAN(0, formatSetQuality(12, line, sizeof(line)));
  TEST_ASSERT_TRUE(parseSetQuality(line, &quality));
  TEST_ASSERT_EQUAL(12, quality);
  TEST_ASSERT_FALSE(parseSetQuality("SET,QUALITY,99", &quality));
  TEST_ASSERT_FALSE(parseSetQuality("SET,QUALITY,", &quality));
  TEST_ASSERT_EQUAL(12, quality);
}

void test_camera_status() {
  CameraStatus got = {};
  TEST_ASSERT_TRUE(parseCameraStatus("CAM,REC,14.8,3912", &got));
  TEST_ASSERT_TRUE(got.recording);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 14.8f, got.framesPerSecond);
  TEST_ASSERT_EQUAL_UINT(3912, got.supplyMv);
  TEST_ASSERT_TRUE(parseCameraStatus("CAM,NO_CARD,0.0,3900", &got));
  TEST_ASSERT_FALSE(got.recording);
  TEST_ASSERT_FALSE(parseCameraStatus("CAM,OTHER,1.0,3900", &got));
  TEST_ASSERT_FALSE(parseCameraStatus("CAM,REC,nan,3900", &got));
  TEST_ASSERT_FALSE(parseCameraStatus("CAM,REC,1.0", &got));
}

static bool feed(LineReader& reader, const char* text) {
  bool complete = false;
  for (const char* p = text; *p != '\0'; ++p) complete = reader.push(*p);
  return complete;
}

void test_line_reader_drops_long_lines() {
  LineReader reader;
  TEST_ASSERT_TRUE(feed(reader, "AV,3,1\n"));
  TEST_ASSERT_EQUAL_STRING("AV,3,1", reader.line());
  TEST_ASSERT_FALSE(feed(reader, "\r\n"));
  char big[101];
  memset(big, 'x', 100);
  big[100] = '\0';
  feed(reader, big);
  TEST_ASSERT_FALSE(reader.push('\n'));
  TEST_ASSERT_TRUE(feed(reader, "AV,4,2\n"));
  TEST_ASSERT_EQUAL_STRING("AV,4,2", reader.line());
}

void test_small_buffer_returns_zero() {
  char line[5];
  const AvionicsStatus status = {FlightState::Pad, 12345};
  TEST_ASSERT_EQUAL(0, formatAvionicsStatus(status, line, sizeof(line)));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_avionics_status_round_trip);
  RUN_TEST(test_bad_status_is_rejected);
  RUN_TEST(test_quality_limits);
  RUN_TEST(test_camera_status);
  RUN_TEST(test_line_reader_drops_long_lines);
  RUN_TEST(test_small_buffer_returns_zero);
  return UNITY_END();
}
