#include <unity.h>

#include "altitude_filter.h"
#include "ubx.h"

using namespace avionics;

void setUp() {}
void tearDown() {}

void test_filter_starts_at_first_value() {
  AltitudeFilter f(0.2f, 0.02f);
  f.update(35.0f, 0.02f);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 35.0f, f.altitudeM());
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, f.velocityMps());
}

void test_filter_finds_constant_speed_through_noise() {
  AltitudeFilter f(0.2f, 0.02f);
  for (int i = 0; i < 500; ++i) {
    const float noise = (i % 2 == 0) ? 0.5f : -0.5f;
    f.update(20.0f * i * 0.02f + noise, 0.02f);
  }
  TEST_ASSERT_FLOAT_WITHIN(1.0f, 20.0f, f.velocityMps());
  TEST_ASSERT_FLOAT_WITHIN(1.0f, 20.0f * 499 * 0.02f, f.altitudeM());
}

void test_ubx_checksum() {
  uint8_t m[kUbxNav5Size];
  buildUbxDynamicModel(8, m);
  const uint8_t head[] = {0xB5, 0x62, 0x06, 0x24, 0x24, 0x00, 0x01, 0x00, 0x08, 0x00};
  TEST_ASSERT_EQUAL_HEX8_ARRAY(head, m, sizeof(head));
  // 用 u-blox 文件的 8-bit Fletcher 演算法手算：A = 06+24+24+01+08。
  TEST_ASSERT_EQUAL_HEX8(0x57, m[42]);
  uint8_t a = 0, b = 0;
  for (int i = 2; i < 42; ++i) { a = static_cast<uint8_t>(a + m[i]); b = static_cast<uint8_t>(b + a); }
  TEST_ASSERT_EQUAL_HEX8(b, m[43]);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_filter_starts_at_first_value);
  RUN_TEST(test_filter_finds_constant_speed_through_noise);
  RUN_TEST(test_ubx_checksum);
  return UNITY_END();
}
