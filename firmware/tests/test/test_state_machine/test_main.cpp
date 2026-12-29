#include <math.h>
#include <unity.h>

#include "flight_config.h"
#include "simulated_flight.h"
#include "state_machine.h"

using namespace avionics;

void setUp() {}
void tearDown() {}

static const uint32_t kStepMs = 20;

static StateInputs quiet(uint32_t timeMs) {
  StateInputs in;
  in.timeMs = timeMs;
  in.accelValid = true;
  in.accelG = 1.0f;
  in.altitudeValid = true;
  in.altitudeM = 0.0f;
  in.selfTestOk = true;
  in.padRequested = false;
  return in;
}

// 持續輸入同一組數值一段時間，並把 in.timeMs 往前推。
static FlightState hold(StateMachine& sm, StateInputs& in, uint32_t durationMs) {
  for (uint32_t t = 0; t < durationMs; t += kStepMs) {
    in.timeMs += kStepMs;
    sm.update(in);
  }
  return sm.state();
}

static void goToPad(StateMachine& sm, StateInputs& in) {
  hold(sm, in, 1000);
  in.padRequested = true;
  hold(sm, in, 100);
  in.padRequested = false;
  TEST_ASSERT_EQUAL_STRING("PAD", flightStateName(sm.state()));
}

static void expectState(FlightState expected, const StateMachine& sm) {
  TEST_ASSERT_EQUAL_STRING(flightStateName(expected), flightStateName(sm.state()));
}

void test_starts_in_boot_and_waits_for_person_in_config() {
  StateMachine sm(assumedFlightConfig());
  expectState(FlightState::Boot, sm);
  StateInputs in = quiet(0);
  hold(sm, in, 600000);
  expectState(FlightState::Config, sm);
}

void test_failed_self_test_cannot_enter_pad() {
  StateMachine sm(assumedFlightConfig());
  StateInputs in = quiet(0);
  in.selfTestOk = false;
  in.padRequested = true;
  hold(sm, in, 60000);
  expectState(FlightState::Config, sm);
  TEST_ASSERT_TRUE(sm.selfTestFailed());
}

void test_short_knock_is_not_launch() {
  StateMachine sm(assumedFlightConfig());
  StateInputs in = quiet(0);
  goToPad(sm, in);
  for (int i = 0; i < 20; ++i) {
    in.accelG = 20.0f;
    hold(sm, in, 60);
    in.accelG = 1.0f;
    hold(sm, in, 60);
  }
  expectState(FlightState::Pad, sm);
}

void test_invalid_accel_is_not_launch() {
  StateMachine sm(assumedFlightConfig());
  StateInputs in = quiet(0);
  goToPad(sm, in);
  in.accelG = NAN;
  hold(sm, in, 2000);
  in.accelG = INFINITY;
  hold(sm, in, 2000);
  in.accelG = 20.0f;
  in.accelValid = false;
  hold(sm, in, 2000);
  expectState(FlightState::Pad, sm);
}

void test_boost_and_coast_time_out_without_sensors() {
  StateMachine sm(assumedFlightConfig());
  StateInputs in = quiet(0);
  goToPad(sm, in);
  in.accelG = 7.0f;
  hold(sm, in, 400);
  expectState(FlightState::Boost, sm);
  in.accelValid = false;
  in.altitudeValid = false;
  hold(sm, in, 5100);
  expectState(FlightState::Coast, sm);
  TEST_ASSERT_TRUE(sm.timeoutOccurred());
  hold(sm, in, 30100);
  expectState(FlightState::Descent, sm);
  hold(sm, in, 300100);
  expectState(FlightState::Landed, sm);
}

void test_single_altitude_spike_is_not_apogee() {
  StateMachine sm(assumedFlightConfig());
  StateInputs in = quiet(0);
  goToPad(sm, in);
  in.accelG = 7.0f;
  hold(sm, in, 400);
  in.accelG = 0.0f;
  in.altitudeM = 100.0f;
  hold(sm, in, 400);
  expectState(FlightState::Coast, sm);
  in.altitudeM = 20.0f;
  hold(sm, in, 40);
  in.altitudeM = 110.0f;
  hold(sm, in, 400);
  expectState(FlightState::Coast, sm);
}

// 用同一段飛行跑兩次，第二次讓毫秒計數在途中歸零，結果必須一樣。
static void flyWholeProfile(uint32_t startMs) {
  StateMachine sm(assumedFlightConfig());
  sm.reset(startMs);
  FlightState previous = sm.state();
  int transitions = 0;
  for (uint32_t t = 0; t < kSimulatedFlightLengthMs; t += kStepMs) {
    const SimulatedSample s = simulatedFlightAt(t);
    StateInputs in = quiet(startMs + t);
    in.accelG = s.accelG;
    in.altitudeM = s.altitudeM;
    in.padRequested = t > 5000;
    const FlightState now = sm.update(in);
    if (now != previous) {
      TEST_ASSERT_EQUAL_INT(static_cast<int>(previous) + 1, static_cast<int>(now));
      previous = now;
      ++transitions;
    }
  }
  expectState(FlightState::Landed, sm);
  TEST_ASSERT_EQUAL_INT(7, transitions);
  TEST_ASSERT_FALSE(sm.timeoutOccurred());
}

void test_whole_profile() { flyWholeProfile(0); }
void test_whole_profile_across_millis_overflow() { flyWholeProfile(0xFFFFFFFFu - 20000u); }

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_starts_in_boot_and_waits_for_person_in_config);
  RUN_TEST(test_failed_self_test_cannot_enter_pad);
  RUN_TEST(test_short_knock_is_not_launch);
  RUN_TEST(test_invalid_accel_is_not_launch);
  RUN_TEST(test_boost_and_coast_time_out_without_sensors);
  RUN_TEST(test_single_altitude_spike_is_not_apogee);
  RUN_TEST(test_whole_profile);
  RUN_TEST(test_whole_profile_across_millis_overflow);
  return UNITY_END();
}
