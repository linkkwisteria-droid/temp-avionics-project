// 開傘輸出的判斷。最重要的是「不該開的時候一定不開」。
#include <math.h>
#include <unity.h>

#include "flight_config.h"
#include "recovery_output.h"
#include "state_machine.h"

using namespace avionics;

void setUp() {}
void tearDown() {}

static const RecoveryConfig kConfig = {15.0f, 1000};

static RecoveryInputs at(uint32_t ms, FlightState state, float maxAltitude = 45.0f) {
  RecoveryInputs in = {ms, state, maxAltitude, false, false};
  return in;
}

static void toCoast(RecoveryOutput& out) {
  TEST_ASSERT_FALSE(out.update(at(0, FlightState::Boot)));
  TEST_ASSERT_FALSE(out.update(at(20, FlightState::SelfTest)));
  TEST_ASSERT_FALSE(out.update(at(40, FlightState::Config)));
  TEST_ASSERT_FALSE(out.update(at(60, FlightState::Pad)));
  TEST_ASSERT_FALSE(out.update(at(80, FlightState::Boost)));
  TEST_ASSERT_FALSE(out.update(at(100, FlightState::Coast)));
}

void test_fires_once_with_limited_pulse() {
  RecoveryOutput out(kConfig);
  toCoast(out);
  TEST_ASSERT_TRUE(out.update(at(1000, FlightState::Descent)));
  TEST_ASSERT_TRUE(out.update(at(1999, FlightState::Descent)));
  TEST_ASSERT_FALSE(out.update(at(2000, FlightState::Descent)));
  TEST_ASSERT_TRUE(out.locked());
  TEST_ASSERT_FALSE(out.update(at(9000, FlightState::Landed)));
}

void test_pulse_ends_when_clock_wraps() {
  RecoveryOutput out(kConfig);
  toCoast(out);
  TEST_ASSERT_TRUE(out.update(at(0xFFFFFF00u, FlightState::Descent)));
  TEST_ASSERT_TRUE(out.update(at(0x00000100u, FlightState::Descent)));
  TEST_ASSERT_FALSE(out.update(at(0x00000400u, FlightState::Descent)));
}

void test_reset_cannot_fire_again() {
  RecoveryOutput out(kConfig);
  toCoast(out);
  out.update(at(1000, FlightState::Descent));
  out.update(at(2000, FlightState::Descent));
  toCoast(out);
  TEST_ASSERT_FALSE(out.update(at(5000, FlightState::Descent)));
}

void test_reset_on_pad_can_still_fly() {
  RecoveryOutput out(kConfig);
  out.update(at(0, FlightState::Pad));
  toCoast(out);
  TEST_ASSERT_TRUE(out.update(at(1000, FlightState::Descent)));
}

void test_skipped_states_never_fire() {
  const FlightState starts[] = {FlightState::Boot, FlightState::Config, FlightState::Pad,
                                FlightState::Boost};
  for (FlightState start : starts) {
    RecoveryOutput out(kConfig);
    out.update(at(0, start));
    TEST_ASSERT_FALSE(out.update(at(20, FlightState::Descent)));
    TEST_ASSERT_TRUE(out.locked());
  }
  RecoveryOutput noPad(kConfig);
  noPad.update(at(0, FlightState::Boost));
  noPad.update(at(20, FlightState::Coast));
  TEST_ASSERT_FALSE(noPad.update(at(40, FlightState::Descent)));
}

void test_low_or_invalid_altitude_never_fires() {
  const float heights[] = {0.0f, 14.9f, -5.0f, NAN, INFINITY};
  for (float h : heights) {
    RecoveryOutput out(kConfig);
    toCoast(out);
    TEST_ASSERT_FALSE(out.update(at(1000, FlightState::Descent, h)));
    TEST_ASSERT_FALSE(out.update(at(1020, FlightState::Descent, 45.0f)));
  }
}

void test_failed_self_test_never_fires() {
  RecoveryOutput out(kConfig);
  toCoast(out);
  RecoveryInputs in = at(1000, FlightState::Descent);
  in.selfTestFailed = true;
  TEST_ASSERT_FALSE(out.update(in));
}

void test_coast_timeout_does_not_fire() {
  RecoveryOutput out(kConfig);
  toCoast(out);
  RecoveryInputs in = at(1000, FlightState::Descent);
  in.timeoutOccurred = true;
  TEST_ASSERT_FALSE(out.update(in));
}

void test_earlier_timeout_still_fires() {
  // 自檢較慢或推進段逾時，不代表最高點判斷有錯。
  RecoveryOutput out(kConfig);
  out.update(at(0, FlightState::Pad));
  out.update(at(20, FlightState::Boost));
  RecoveryInputs in = at(40, FlightState::Coast);
  in.timeoutOccurred = true;
  out.update(in);
  in = at(1000, FlightState::Descent);
  in.timeoutOccurred = true;
  TEST_ASSERT_TRUE(out.update(in));
}

// 接上真正的狀態機跑一趟：輸出只開一段，而且在最高點之後。
void test_with_state_machine() {
  StateMachine sm(assumedFlightConfig());
  RecoveryOutput out(kConfig);
  int rises = 0;
  bool previous = false;
  uint32_t onMs = 0;
  for (uint32_t t = 0; t < 30000; t += 20) {
    // 5 秒起飛、最高 45 m 的簡單拋物線。
    const float s = t < 5000 ? 0.0f : (t - 5000) / 1000.0f;
    const float h = s <= 0.0f ? 0.0f : fmaxf(0.0f, 30.0f * s - 5.0f * s * s);
    StateInputs in = {};
    in.timeMs = t;
    in.accelValid = in.altitudeValid = in.selfTestOk = in.padRequested = true;
    in.accelG = s <= 0.0f ? 1.0f : (s < 0.8f ? 5.0f : 0.0f);
    in.altitudeM = h;
    sm.update(in);
    const RecoveryInputs r = {t, sm.state(), sm.maxAltitudeM(), sm.selfTestFailed(),
                              sm.timeoutOccurred()};
    const bool on = out.update(r);
    if (on && !previous) {
      ++rises;
      TEST_ASSERT_GREATER_THAN_UINT32(8000, t);
    }
    if (on) onMs += 20;
    previous = on;
  }
  TEST_ASSERT_EQUAL_INT(1, rises);
  TEST_ASSERT_EQUAL_UINT32(kConfig.pulseMs, onMs);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_fires_once_with_limited_pulse);
  RUN_TEST(test_pulse_ends_when_clock_wraps);
  RUN_TEST(test_reset_cannot_fire_again);
  RUN_TEST(test_reset_on_pad_can_still_fly);
  RUN_TEST(test_skipped_states_never_fire);
  RUN_TEST(test_low_or_invalid_altitude_never_fires);
  RUN_TEST(test_failed_self_test_never_fires);
  RUN_TEST(test_coast_timeout_does_not_fire);
  RUN_TEST(test_earlier_timeout_still_fires);
  RUN_TEST(test_with_state_machine);
  return UNITY_END();
}
