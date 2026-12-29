#include <unity.h>

#include "payload_power.h"

using avionics::PayloadPower;
using avionics::FlightState;

void setUp() {}
void tearDown() {}

void test_off_before_pad() {
  PayloadPower payload(60000);
  TEST_ASSERT_FALSE(payload.update(0, FlightState::Boot));
  TEST_ASSERT_FALSE(payload.update(20, FlightState::SelfTest));
  TEST_ASSERT_FALSE(payload.update(40, FlightState::Config));
}

void test_on_from_pad_through_descent() {
  PayloadPower payload(60000);
  TEST_ASSERT_TRUE(payload.update(0, FlightState::Pad));
  TEST_ASSERT_TRUE(payload.update(3600000, FlightState::Pad));
  TEST_ASSERT_TRUE(payload.update(3600020, FlightState::Boost));
  TEST_ASSERT_TRUE(payload.update(3601000, FlightState::Coast));
  TEST_ASSERT_TRUE(payload.update(3604000, FlightState::Descent));
}

void test_turns_off_after_landing_hold_and_stays_off() {
  PayloadPower payload(60000);
  payload.update(0, FlightState::Descent);
  TEST_ASSERT_TRUE(payload.update(1000, FlightState::Landed));
  TEST_ASSERT_TRUE(payload.update(60999, FlightState::Landed));
  TEST_ASSERT_FALSE(payload.update(61000, FlightState::Landed));
  TEST_ASSERT_FALSE(payload.update(1500, FlightState::Landed));  // 毫秒計數歸零之後
}

void test_reset_turns_off_and_allows_another_run() {
  PayloadPower payload(60000);
  payload.update(0, FlightState::Landed);
  payload.update(60000, FlightState::Landed);
  TEST_ASSERT_FALSE(payload.update(70000, FlightState::Boot));
  TEST_ASSERT_TRUE(payload.update(80000, FlightState::Pad));
  TEST_ASSERT_TRUE(payload.update(90000, FlightState::Landed));
}

void test_hold_works_across_millis_rollover() {
  PayloadPower payload(60000);
  TEST_ASSERT_TRUE(payload.update(0xFFFFFF00u, FlightState::Landed));
  TEST_ASSERT_TRUE(payload.update(1000, FlightState::Landed));
  TEST_ASSERT_FALSE(payload.update(60000, FlightState::Landed));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_off_before_pad);
  RUN_TEST(test_on_from_pad_through_descent);
  RUN_TEST(test_turns_off_after_landing_hold_and_stays_off);
  RUN_TEST(test_reset_turns_off_and_allows_another_run);
  RUN_TEST(test_hold_works_across_millis_rollover);
  return UNITY_END();
}
