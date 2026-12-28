// 把 simulation/ 產生的含雜訊飛行資料餵給狀態機，再和模擬的真實階段比對。
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <unity.h>

#include "altitude_filter.h"
#include "flight_config.h"
#include "state_machine.h"

using namespace avionics;

void setUp() {}
void tearDown() {}

static FILE* openData() {
  // PlatformIO 執行時的工作目錄可能不同，所以試兩個位置。
  FILE* f = fopen("../../simulation/data/nominal_flight.csv", "r");
  if (f == NULL) f = fopen("simulation/data/nominal_flight.csv", "r");
  return f;
}

void test_noisy_flight() {
  FILE* f = openData();
  TEST_ASSERT_NOT_NULL_MESSAGE(f, "run: python simulation/flight_sim.py");

  StateMachine sm(assumedFlightConfig());
  AltitudeFilter filter(0.2f, 0.02f);  // 和空中韌體相同，才測得到濾波造成的延遲
  uint32_t detectedMs[kFlightStateCount] = {0};
  uint32_t truthMs[kFlightStateCount] = {0};
  bool truthSeen[kFlightStateCount] = {false};
  bool detectedSeen[kFlightStateCount] = {false};

  char line[256];
  TEST_ASSERT_NOT_NULL(fgets(line, sizeof(line), f));  // 標題列
  int rows = 0;
  while (fgets(line, sizeof(line), f) != NULL) {
    unsigned long timeMs;
    char truth[16];
    float altitude, accel;
    TEST_ASSERT_EQUAL_INT(4, sscanf(line, "%lu,%15[^,],%f,%f", &timeMs, truth, &altitude, &accel));
    ++rows;
    for (uint8_t i = 0; i < kFlightStateCount; ++i) {
      if (!truthSeen[i] && strcmp(truth, flightStateName(static_cast<FlightState>(i))) == 0) {
        truthSeen[i] = true;
        truthMs[i] = static_cast<uint32_t>(timeMs);
      }
    }
    StateInputs in;
    in.timeMs = static_cast<uint32_t>(timeMs);
    in.accelValid = true;
    in.accelG = accel;
    in.altitudeValid = true;
    filter.update(altitude, 0.02f);
    in.altitudeM = filter.altitudeM();
    in.selfTestOk = true;
    in.padRequested = true;
    const uint8_t state = static_cast<uint8_t>(sm.update(in));
    if (!detectedSeen[state]) {
      detectedSeen[state] = true;
      detectedMs[state] = in.timeMs;
    }
  }
  fclose(f);
  TEST_ASSERT_GREATER_THAN_INT(1000, rows);
  TEST_ASSERT_TRUE(sm.state() == FlightState::Landed);
  TEST_ASSERT_FALSE(sm.timeoutOccurred());

  // 判斷不可早於事件本身，也不可太晚。上限是開發用的合理值，不是飛行規格。
  const uint32_t allowedDelayMs[kFlightStateCount] = {0, 0, 0, 0, 500, 1000, 2500, 10000};
  for (uint8_t i = 4; i < kFlightStateCount; ++i) {
    const char* name = flightStateName(static_cast<FlightState>(i));
    TEST_ASSERT_TRUE_MESSAGE(truthSeen[i] && detectedSeen[i], name);
    printf("%s: truth %lu ms, detected %lu ms\n", name, static_cast<unsigned long>(truthMs[i]),
           static_cast<unsigned long>(detectedMs[i]));
    if (i != 7) TEST_ASSERT_TRUE_MESSAGE(detectedMs[i] >= truthMs[i], name);
    TEST_ASSERT_TRUE_MESSAGE(detectedMs[i] <= truthMs[i] + allowedDelayMs[i], name);
  }
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_noisy_flight);
  return UNITY_END();
}
