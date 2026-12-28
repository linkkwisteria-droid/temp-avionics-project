#include <math.h>
#include <unity.h>

#include "units.h"

using namespace avionics;

void setUp() {}
void tearDown() {}

void test_g_conversion() {
  TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f, metersPerSecond2ToG(9.80665f));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 313.8128f, gToMetersPerSecond2(32.0f));
}

void test_pressure_to_altitude() {
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, pressureToAltitudeM(100000.0f, 100000.0f));
  // 標準大氣表：1000 m 對應 89874.6 Pa。
  TEST_ASSERT_FLOAT_WITHIN(2.0f, 1000.0f, pressureToAltitudeM(89874.6f, kSeaLevelPressurePa));
}

void test_bad_pressure_returns_nan() {
  TEST_ASSERT_TRUE(isnan(pressureToAltitudeM(0.0f, 101325.0f)));
  TEST_ASSERT_TRUE(isnan(pressureToAltitudeM(-5.0f, 101325.0f)));
  TEST_ASSERT_TRUE(isnan(pressureToAltitudeM(NAN, 101325.0f)));
  TEST_ASSERT_TRUE(isnan(pressureToAltitudeM(90000.0f, 0.0f)));
}

void test_scaling_saturates() {
  TEST_ASSERT_EQUAL_INT16(1234, toScaledInt16(123.4f, 10.0f));
  TEST_ASSERT_EQUAL_INT16(-1234, toScaledInt16(-123.4f, 10.0f));
  TEST_ASSERT_EQUAL_INT16(32767, toScaledInt16(99999.0f, 10.0f));
  TEST_ASSERT_EQUAL_INT16(-32768, toScaledInt16(-99999.0f, 10.0f));
  TEST_ASSERT_EQUAL_INT16(0, toScaledInt16(NAN, 10.0f));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_g_conversion);
  RUN_TEST(test_pressure_to_altitude);
  RUN_TEST(test_bad_pressure_returns_nan);
  RUN_TEST(test_scaling_saturates);
  return UNITY_END();
}
