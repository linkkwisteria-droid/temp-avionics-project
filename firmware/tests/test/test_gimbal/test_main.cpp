#include <math.h>
#include <unity.h>

#include "debounce.h"
#include "gimbal.h"
#include "gimbal_mode.h"

using namespace avionics;

void setUp() {}
void tearDown() {}

static ServoConfig config() { return {-90.0f, 90.0f, 90.0f, 1.0f, 500, 2400, 300.0f}; }

void test_parse_aim() {
  AimCommand c = {1.0f, 2.0f};
  TEST_ASSERT_TRUE(parseAimCommand("AIM,-12.5,47", &c));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, -12.5f, c.panDeg);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 47.0f, c.tiltDeg);
}

void test_bad_commands_do_not_change_output() {
  const char* bad[] = {"", "AIM", "AIM,", "AIM,1", "AIM,1,", "AIM,,2", "AIM,1,2,3", "AIM,x,2",
                       "AIM,nan,2", "AIM,inf,2", "AIM,999,2", "aim,1,2", "AIM,1,2 "};
  for (const char* line : bad) {
    AimCommand c = {7.0f, 8.0f};
    TEST_ASSERT_FALSE_MESSAGE(parseAimCommand(line, &c), line);
    TEST_ASSERT_FLOAT_WITHIN(0.0f, 7.0f, c.panDeg);
    TEST_ASSERT_FLOAT_WITHIN(0.0f, 8.0f, c.tiltDeg);
  }
}

void test_pulse_width() {
  ServoAxis axis(config(), 0.0f);
  TEST_ASSERT_EQUAL_UINT16(1450, axis.update(0.02f));
  ServoAxis left(config(), -90.0f);
  TEST_ASSERT_EQUAL_UINT16(500, left.update(0.02f));
}

void test_speed_limit_and_range() {
  ServoAxis axis(config(), 0.0f);
  axis.setTarget(500.0f);
  axis.update(0.1f);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 30.0f, axis.currentDeg());
  for (int i = 0; i < 50; ++i) axis.update(0.1f);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 90.0f, axis.currentDeg());
}

void test_hold_stops_motion() {
  ServoAxis axis(config(), 0.0f);
  axis.setTarget(80.0f);
  axis.update(0.1f);
  axis.hold();
  axis.update(1.0f);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 30.0f, axis.currentDeg());
}

void test_reversed_servo() {
  ServoConfig c = config();
  c.direction = -1.0f;
  ServoAxis axis(c, 90.0f);
  TEST_ASSERT_EQUAL_UINT16(500, axis.update(0.02f));
}

static GimbalInputs idle(uint32_t t) { return {t, false, false, false, 0.0f, 0.0f}; }

void test_starts_in_hold_and_ignores_computer() {
  GimbalController g(config(), config());
  g.aim({40.0f, 40.0f}, 0);
  g.update(idle(20), 1.0f);
  TEST_ASSERT_TRUE(g.mode() == GimbalMode::Hold);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, g.panDeg());
}

void test_auto_follows_then_holds_when_computer_stops() {
  GimbalController g(config(), config());
  GimbalInputs in = idle(0);
  in.autoPressed = true;
  g.update(in, 0.02f);
  TEST_ASSERT_TRUE(g.aimStale());
  g.aim({40.0f, 30.0f}, 100);
  g.update(idle(120), 0.05f);
  TEST_ASSERT_FALSE(g.aimStale());
  const float stopped = g.panDeg();
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 15.0f, stopped);
  g.update(idle(2000), 1.0f);
  TEST_ASSERT_TRUE(g.aimStale());
  TEST_ASSERT_FLOAT_WITHIN(0.01f, stopped, g.panDeg());
}

void test_joystick_overrides_auto() {
  GimbalController g(config(), config());
  g.requestMode(GimbalMode::Auto);
  g.aim({80.0f, 0.0f}, 0);
  GimbalInputs in = idle(10);
  in.joystickX = -1.0f;
  for (int i = 0; i < 50; ++i) g.update(in, 0.02f);
  TEST_ASSERT_TRUE(g.mode() == GimbalMode::Manual);
  TEST_ASSERT_FLOAT_WITHIN(1.0f, -60.0f, g.panDeg());
  g.aim({80.0f, 0.0f}, 1000);
  g.update(idle(1020), 1.0f);
  TEST_ASSERT_FLOAT_WITHIN(1.0f, -60.0f, g.panDeg());
}

void test_hold_button_wins() {
  GimbalController g(config(), config());
  GimbalInputs in = idle(0);
  in.autoPressed = in.homePressed = in.holdPressed = true;
  in.joystickX = 1.0f;
  g.update(in, 0.5f);
  TEST_ASSERT_TRUE(g.mode() == GimbalMode::Hold);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, g.panDeg());
}

void test_small_joystick_drift_is_ignored() {
  GimbalController g(config(), config());
  GimbalInputs in = idle(0);
  in.joystickX = 0.1f;
  g.update(in, 1.0f);
  TEST_ASSERT_TRUE(g.mode() == GimbalMode::Hold);
}

void test_debounce_reports_one_press() {
  Debounce b(20);
  int presses = 0;
  const bool raw[] = {true, false, true, true, true, true, true, false, true, true, false, false, false};
  for (uint32_t i = 0; i < sizeof(raw); ++i) presses += b.pressed(raw[i], i * 10) ? 1 : 0;
  TEST_ASSERT_EQUAL_INT(1, presses);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_parse_aim);
  RUN_TEST(test_bad_commands_do_not_change_output);
  RUN_TEST(test_pulse_width);
  RUN_TEST(test_speed_limit_and_range);
  RUN_TEST(test_hold_stops_motion);
  RUN_TEST(test_reversed_servo);
  RUN_TEST(test_starts_in_hold_and_ignores_computer);
  RUN_TEST(test_auto_follows_then_holds_when_computer_stops);
  RUN_TEST(test_joystick_overrides_auto);
  RUN_TEST(test_hold_button_wins);
  RUN_TEST(test_small_joystick_drift_is_ignored);
  RUN_TEST(test_debounce_reports_one_press);
  return UNITY_END();
}
