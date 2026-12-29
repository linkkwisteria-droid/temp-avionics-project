#include <string.h>
#include <unity.h>

#include "command_link.h"
#include "flight_config.h"
#include "flight_log_name.h"
#include "ground_menu.h"
#include "recovery_output.h"
#include "state_machine.h"

using namespace avionics;

void setUp() {}
void tearDown() {}

// 測試用的密碼，不是真的。
static const uint8_t kKey[16] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};
static const uint8_t kOtherKey[16] = {1};
static const uint8_t kNoKey[16] = {0};

// 一支假的火箭：收指令、執行、回覆狀態。
struct Rocket {
  CommandReceiver receiver;
  RocketStatus status;
  int executed;
  explicit Rocket(uint32_t session, const uint8_t (&key)[16] = kKey)
      : receiver(key, session), status(), executed(0) {
    status = {session, 0, CommandResult::Applied, FlightState::Config, defaultRocketSettings()};
  }
  void hear(const uint8_t* packet, size_t length) {
    Command c;
    if (receiver.receive(packet, length, &c) != CommandReceiver::Check::New) return;
    ++executed;
    status.lastResult = applyCommand(c, status.state, true, &status.settings);
    status.lastCounter = receiver.lastCounter();
  }
  void tell(CommandSender& ground, uint32_t now) {
    uint8_t out[kStatusSize];
    encodeStatus(status, kKey, out);
    TEST_ASSERT_TRUE(ground.onPacket(out, sizeof(out), now));
  }
};

void test_siphash_matches_reference_vectors() {
  uint8_t data[15];
  for (uint8_t i = 0; i < 15; ++i) data[i] = i;
  TEST_ASSERT_TRUE(sipHash24(kKey, data, 0) == 0x726fdb47dd0e0e31ULL);
  TEST_ASSERT_TRUE(sipHash24(kKey, data, 15) == 0xa129ca6149be45e5ULL);
}

void test_setting_is_applied_and_confirmed() {
  Rocket rocket(7);
  CommandSender ground(kKey);
  TEST_ASSERT_FALSE(ground.request({CommandId::Buzzer, 0}, 0));  // 還沒聽到火箭
  rocket.tell(ground, 100);
  TEST_ASSERT_TRUE(ground.request({CommandId::Buzzer, 0}, 200));
  uint8_t p[kCommandSize];
  TEST_ASSERT_EQUAL(kCommandSize, ground.poll(200, false, p));
  rocket.hear(p, sizeof(p));
  rocket.tell(ground, 300);
  TEST_ASSERT_TRUE(ground.state() == CommandSender::State::Done);
  TEST_ASSERT_TRUE(ground.result() == CommandResult::Applied);
  TEST_ASSERT_FALSE(ground.status().settings.buzzer);
}

void test_retry_does_not_run_twice() {
  Rocket rocket(7);
  CommandSender ground(kKey);
  rocket.tell(ground, 0);
  ground.request({CommandId::Go, 0}, 0);
  uint8_t p[kCommandSize];
  ground.poll(0, false, p);
  rocket.hear(p, sizeof(p));  // 執行了，但回覆遺失
  TEST_ASSERT_EQUAL(0, ground.poll(100, false, p));
  TEST_ASSERT_EQUAL(kCommandSize, ground.poll(800, false, p));
  rocket.hear(p, sizeof(p));
  TEST_ASSERT_EQUAL(1, rocket.executed);
  rocket.tell(ground, 900);
  TEST_ASSERT_TRUE(ground.state() == CommandSender::State::Done);
}

void test_gives_up_without_reply() {
  Rocket rocket(7);
  CommandSender ground(kKey);
  rocket.tell(ground, 0);
  ground.request({CommandId::Go, 0}, 0);
  uint8_t p[kCommandSize];
  TEST_ASSERT_EQUAL(0, ground.poll(8000, true, p));
  TEST_ASSERT_TRUE(ground.state() == CommandSender::State::NoReply);
  TEST_ASSERT_EQUAL(0, ground.poll(9000, true, p));  // 放棄後不可以再送
}

void test_replay_wrong_key_and_damage_are_ignored() {
  Rocket rocket(7);
  CommandSender ground(kKey);
  rocket.tell(ground, 0);
  uint8_t go[kCommandSize], noGo[kCommandSize];
  ground.request({CommandId::Go, 0}, 0);
  ground.poll(0, false, go);
  ground.request({CommandId::NoGo, 0}, 10);
  ground.poll(10, false, noGo);
  rocket.hear(noGo, sizeof(noGo));
  rocket.hear(go, sizeof(go));  // 舊的 GO 比較晚到，不可以執行
  TEST_ASSERT_EQUAL(1, rocket.executed);

  Rocket restarted(8);  // 重開機後 session 不同
  restarted.hear(go, sizeof(go));
  TEST_ASSERT_EQUAL(0, restarted.executed);

  Rocket other(7, kOtherKey);
  other.hear(go, sizeof(go));
  TEST_ASSERT_EQUAL(0, other.executed);

  Rocket fresh(7);
  for (size_t i = 0; i < kCommandSize; ++i) {
    uint8_t bad[kCommandSize];
    memcpy(bad, go, sizeof(bad));
    bad[i] ^= 1;
    fresh.hear(bad, sizeof(bad));
  }
  fresh.hear(go, sizeof(go) - 1);
  TEST_ASSERT_EQUAL(0, fresh.executed);
}

void test_disabled_without_key_or_session() {
  TEST_ASSERT_FALSE(CommandReceiver(kNoKey, 7).enabled());
  TEST_ASSERT_FALSE(CommandReceiver(kKey, 0).enabled());
  TEST_ASSERT_FALSE(CommandSender(kNoKey).enabled());
}

void test_rocket_restart_drops_waiting_command() {
  Rocket rocket(7);
  CommandSender ground(kKey);
  rocket.tell(ground, 0);
  ground.request({CommandId::Go, 0}, 0);
  Rocket restarted(8);
  restarted.tell(ground, 500);
  TEST_ASSERT_TRUE(ground.state() == CommandSender::State::NoReply);
  uint8_t p[kCommandSize];
  TEST_ASSERT_EQUAL(0, ground.poll(600, true, p));
}

void test_ground_restart_continues_counter() {
  Rocket rocket(7);
  CommandSender first(kKey);
  rocket.tell(first, 0);
  uint8_t p[kCommandSize];
  first.request({CommandId::Quality, 20}, 0);
  first.poll(0, false, p);
  rocket.hear(p, sizeof(p));
  CommandSender second(kKey);
  rocket.tell(second, 100);
  second.request({CommandId::Quality, 30}, 100);
  second.poll(100, false, p);
  rocket.hear(p, sizeof(p));
  TEST_ASSERT_EQUAL(30, rocket.status.settings.quality);
}

void test_rules_for_each_state() {
  RocketSettings s = defaultRocketSettings();
  for (uint8_t i = 0; i < kFlightStateCount; ++i) {
    const FlightState state = static_cast<FlightState>(i);
    const bool config = state == FlightState::Config;
    const bool pad = state == FlightState::Pad;
    TEST_ASSERT_EQUAL(config, applyCommand({CommandId::Go, 0}, state, true, &s) == CommandResult::Applied);
    TEST_ASSERT_EQUAL(pad, applyCommand({CommandId::NoGo, 0}, state, false, &s) == CommandResult::Applied);
    TEST_ASSERT_EQUAL(config, applyCommand({CommandId::Buzzer, 1}, state, true, &s) == CommandResult::Applied);
  }
  TEST_ASSERT_TRUE(applyCommand({CommandId::Go, 0}, FlightState::Config, false, &s) == CommandResult::NotReady);
}

void test_bad_values_change_nothing() {
  RocketSettings s = defaultRocketSettings();
  const Command bad[] = {{CommandId::Quality, 7}, {CommandId::Quality, 41}, {CommandId::Period, 0},
                         {CommandId::Period, 6},  {CommandId::Buzzer, 2},   {static_cast<CommandId>(99), 1}};
  for (const Command& c : bad) {
    TEST_ASSERT_TRUE(applyCommand(c, FlightState::Config, true, &s) == CommandResult::BadValue);
  }
  TEST_ASSERT_TRUE(s.buzzer);
  TEST_ASSERT_EQUAL(12, s.quality);
  TEST_ASSERT_EQUAL(1, s.periodS);
}

// ---- 狀態機：GO 之前不算起飛，NO-GO 只在 PAD 有效 ----

static StateInputs input(uint32_t now, float accelG, bool go) {
  StateInputs in = {};
  in.timeMs = now;
  in.accelValid = true;
  in.accelG = accelG;
  in.altitudeValid = true;
  in.selfTestOk = accelG < 2.0f;
  in.padRequested = go;
  return in;
}

static void run(StateMachine& sm, uint32_t& now, float accelG, uint32_t ms) {
  for (uint32_t t = 0; t < ms; t += 20) sm.update(input(now += 20, accelG, false));
}

void test_no_launch_before_go() {
  StateMachine sm(assumedFlightConfig());
  uint32_t now = 0;
  run(sm, now, 1.0f, 1000);
  run(sm, now, 15.0f, 3000);
  TEST_ASSERT_TRUE(sm.state() == FlightState::Config);
}

void test_no_go_returns_to_config_and_launch_is_ignored_again() {
  StateMachine sm(assumedFlightConfig());
  uint32_t now = 0;
  run(sm, now, 1.0f, 1000);
  TEST_ASSERT_FALSE(sm.cancelPad(now));  // 還沒有 GO
  sm.update(input(now += 20, 1.0f, true));
  TEST_ASSERT_TRUE(sm.state() == FlightState::Pad);
  TEST_ASSERT_TRUE(sm.cancelPad(now));
  TEST_ASSERT_TRUE(sm.state() == FlightState::Config);
  run(sm, now, 15.0f, 1000);
  TEST_ASSERT_TRUE(sm.state() == FlightState::Config);
}

void test_no_go_is_refused_once_motor_burns() {
  StateMachine sm(assumedFlightConfig());
  uint32_t now = 0;
  run(sm, now, 1.0f, 1000);
  sm.update(input(now += 20, 1.0f, true));
  run(sm, now, 8.0f, 40);  // 剛點火，還沒判定起飛
  TEST_ASSERT_TRUE(sm.state() == FlightState::Pad);
  TEST_ASSERT_FALSE(sm.cancelPad(now));
  run(sm, now, 8.0f, 400);
  TEST_ASSERT_TRUE(sm.state() == FlightState::Boost);
  TEST_ASSERT_FALSE(sm.cancelPad(now));
  TEST_ASSERT_TRUE(sm.state() == FlightState::Boost);
}

void test_no_go_clears_recovery_sequence() {
  RecoveryOutput output({15.0f, 1000});
  const FlightState states[] = {FlightState::Pad,   FlightState::Config, FlightState::Boost,
                                FlightState::Coast, FlightState::Descent};
  uint32_t now = 0;
  for (FlightState s : states) TEST_ASSERT_FALSE(output.update({now += 100, s, 50.0f, false, false}));
}

// ---- 地面站按鈕 ----

void test_menu_edits_with_three_buttons() {
  GroundMenu menu;
  RocketSettings s = defaultRocketSettings();
  Command c = {};
  char text[16];
  TEST_ASSERT_FALSE(menu.press(MenuKey::Ok, s, true, 0, &c));  // 飛行畫面按確認沒有作用
  menu.press(MenuKey::Right, s, true, 0, &c);
  TEST_ASSERT_EQUAL_STRING("BUZZER", menu.name());
  menu.press(MenuKey::Ok, s, true, 0, &c);
  TEST_ASSERT_TRUE(menu.editing());
  menu.press(MenuKey::Left, s, true, 0, &c);
  menu.press(MenuKey::Left, s, true, 0, &c);  // 到底了不會繞回去
  menu.valueText(s, text, sizeof(text));
  TEST_ASSERT_EQUAL_STRING("OFF", text);
  TEST_ASSERT_TRUE(menu.press(MenuKey::Ok, s, true, 0, &c));
  TEST_ASSERT_TRUE(c.id == CommandId::Buzzer);
  TEST_ASSERT_EQUAL(0, c.value);
  menu.press(MenuKey::Left, s, true, 0, &c);
  menu.press(MenuKey::Left, s, true, 0, &c);
  TEST_ASSERT_EQUAL_STRING("ROCKET WIFI", menu.name());
}

void test_menu_does_not_send_when_locked_or_forgotten() {
  GroundMenu menu;
  RocketSettings s = defaultRocketSettings();
  Command c = {};
  menu.press(MenuKey::Right, s, false, 0, &c);
  menu.press(MenuKey::Ok, s, false, 0, &c);
  TEST_ASSERT_FALSE(menu.editing());
  menu.press(MenuKey::Ok, s, true, 0, &c);
  TEST_ASSERT_TRUE(menu.editing());
  TEST_ASSERT_FALSE(menu.press(MenuKey::Ok, s, true, 30000, &c));  // 逾時後要重新開始
  menu.tick(false, 30001);  // 火箭進入 PAD
  TEST_ASSERT_FALSE(menu.editing());
}

static int feed(GoButton& b, bool pressed, FlightState state, uint32_t& now, uint32_t ms, Command* c) {
  int sent = 0;
  for (uint32_t t = 0; t < ms; t += 10) {
    if (b.update(pressed, state, now += 10, c)) ++sent;
  }
  return sent;
}

void test_go_button() {
  GoButton b;
  Command c = {};
  uint32_t now = 1000;
  feed(b, false, FlightState::Config, now, 100, &c);
  TEST_ASSERT_EQUAL(0, feed(b, true, FlightState::Config, now, 1000, &c));  // 只碰一下不算
  feed(b, false, FlightState::Config, now, 100, &c);
  TEST_ASSERT_EQUAL(1, feed(b, true, FlightState::Config, now, 2500, &c));
  TEST_ASSERT_TRUE(c.id == CommandId::Go);
  TEST_ASSERT_EQUAL(0, feed(b, true, FlightState::Pad, now, 5000, &c));  // 一直按著不會變成 NO-GO
  feed(b, false, FlightState::Pad, now, 100, &c);
  TEST_ASSERT_EQUAL(1, feed(b, true, FlightState::Pad, now, 200, &c));
  TEST_ASSERT_TRUE(c.id == CommandId::NoGo);
  feed(b, false, FlightState::Boost, now, 100, &c);
  TEST_ASSERT_EQUAL(0, feed(b, true, FlightState::Boost, now, 5000, &c));
}

void test_wifi_only_in_config_and_landed_and_blocks_go() {
  RocketSettings s = defaultRocketSettings();
  TEST_ASSERT_FALSE(s.wifi);
  for (int i = 0; i < kFlightStateCount; ++i) {
    const FlightState state = static_cast<FlightState>(i);
    const bool allowed = state == FlightState::Config || state == FlightState::Landed;
    s.wifi = false;
    TEST_ASSERT_TRUE((applyCommand({CommandId::Wifi, 1}, state, true, &s) == CommandResult::Applied) == allowed);
    TEST_ASSERT_EQUAL(allowed, s.wifi);
  }
  s.wifi = true;
  TEST_ASSERT_TRUE(applyCommand({CommandId::Go, 0}, FlightState::Config, true, &s) == CommandResult::NotReady);
  TEST_ASSERT_TRUE(applyCommand({CommandId::Wifi, 2}, FlightState::Config, true, &s) == CommandResult::BadValue);
  TEST_ASSERT_TRUE(applyCommand({CommandId::Wifi, 0}, FlightState::Config, true, &s) == CommandResult::Applied);
  TEST_ASSERT_TRUE(applyCommand({CommandId::Go, 0}, FlightState::Config, true, &s) == CommandResult::Applied);
}

void test_wifi_state_reaches_ground_and_menu_works_after_landing() {
  Rocket rocket(7);
  CommandSender ground(kKey);
  rocket.status.settings.wifi = true;
  rocket.status.state = FlightState::Landed;
  rocket.tell(ground, 0);
  TEST_ASSERT_TRUE(ground.status().settings.wifi);
  GroundMenu menu;
  Command c;
  TEST_ASSERT_FALSE(menu.editableIn(FlightState::Config));  // 第 0 頁沒有東西可改
  menu.press(MenuKey::Right, ground.status().settings, false, 0, &c);
  TEST_ASSERT_TRUE(menu.editableIn(FlightState::Config));
  TEST_ASSERT_FALSE(menu.editableIn(FlightState::Landed));
  menu.press(MenuKey::Left, ground.status().settings, false, 0, &c);
  menu.press(MenuKey::Left, ground.status().settings, false, 0, &c);  // 最後一頁
  TEST_ASSERT_EQUAL_STRING("ROCKET WIFI", menu.name());
  TEST_ASSERT_TRUE(menu.editableIn(FlightState::Landed));
  TEST_ASSERT_FALSE(menu.editableIn(FlightState::Pad));
  menu.press(MenuKey::Ok, ground.status().settings, true, 0, &c);
  menu.press(MenuKey::Left, ground.status().settings, true, 0, &c);
  TEST_ASSERT_TRUE(menu.press(MenuKey::Ok, ground.status().settings, true, 0, &c));
  TEST_ASSERT_TRUE(c.id == CommandId::Wifi);
  TEST_ASSERT_EQUAL(0, c.value);
}

void test_only_flight_log_names_are_accepted() {
  TEST_ASSERT_TRUE(isFlightLogName("FLT0001.CSV"));
  const char* const bad[] = {"", "/FLT0001.CSV", "FLT001.CSV", "FLT00x1.CSV", "FLT0001.TXT",
                             "FLT0001.CSV/", "../0001.CSV", "FLT0001.CSV\r\n"};
  for (const char* name : bad) TEST_ASSERT_FALSE(isFlightLogName(name));
  TEST_ASSERT_FALSE(isFlightLogName(nullptr));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_siphash_matches_reference_vectors);
  RUN_TEST(test_setting_is_applied_and_confirmed);
  RUN_TEST(test_retry_does_not_run_twice);
  RUN_TEST(test_gives_up_without_reply);
  RUN_TEST(test_replay_wrong_key_and_damage_are_ignored);
  RUN_TEST(test_disabled_without_key_or_session);
  RUN_TEST(test_rocket_restart_drops_waiting_command);
  RUN_TEST(test_ground_restart_continues_counter);
  RUN_TEST(test_rules_for_each_state);
  RUN_TEST(test_bad_values_change_nothing);
  RUN_TEST(test_no_launch_before_go);
  RUN_TEST(test_no_go_returns_to_config_and_launch_is_ignored_again);
  RUN_TEST(test_no_go_is_refused_once_motor_burns);
  RUN_TEST(test_no_go_clears_recovery_sequence);
  RUN_TEST(test_menu_edits_with_three_buttons);
  RUN_TEST(test_menu_does_not_send_when_locked_or_forgotten);
  RUN_TEST(test_go_button);
  RUN_TEST(test_wifi_only_in_config_and_landed_and_blocks_go);
  RUN_TEST(test_wifi_state_reaches_ground_and_menu_works_after_landing);
  RUN_TEST(test_only_flight_log_names_are_accepted);
  return UNITY_END();
}
