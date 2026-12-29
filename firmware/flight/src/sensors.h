#pragma once
#include <stdint.h>

// 感測器的共同介面。真實感測器在 real_sensors.cpp，模擬在 simulated_sensors.cpp，
// 由 platformio.ini 決定編譯哪一個，主程式不必知道差別。
namespace sensors {

struct Reading {
  bool accelValid;
  float accelG;      // 沿箭身方向，靜止直立時約 +1 g
  float accel[3];    // g，感測器自己的三軸
  float gyro[3];     // 度/秒
  bool pressureValid;
  float pressurePa;
  float temperatureC;
};

struct GpsFix {
  bool valid;
  int32_t latitudeE7;
  int32_t longitudeE7;
  float altitudeM;
  uint8_t satellites;
};

void begin();
// 每 20 ms 呼叫一次。
Reading read(uint32_t nowMs);
// 每次 loop 都要呼叫，否則序列埠緩衝區會滿而掉資料。
void serviceGps(uint32_t nowMs);
GpsFix gps(uint32_t nowMs);
bool simulated();

// 練習 GO / NO-GO 用：hold 讓模擬火箭停在發射架上，start 從頭開始飛。真實感測器版沒有作用。
void holdSimulation();
void startSimulation(uint32_t nowMs);

}  // namespace sensors
