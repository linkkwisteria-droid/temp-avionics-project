#include <Adafruit_BMP280.h>
#include <Adafruit_LSM6DSO32.h>
#include <Arduino.h>
#include <TinyGPSPlus.h>
#include <Wire.h>

#include "board_pins.h"
#include "sensors.h"
#include "ubx.h"
#include "units.h"

namespace sensors {

namespace {

// IMU 哪一軸沿著箭身、哪個方向朝上。IMU 水平放在感測板上、晶片面朝箭頭，
// 所以是 Z 軸。依裝法推算，待實機驗證：
// 箭頭朝上靜止時，加速度應該讀到約 +1 g；讀到 -1 g 就把方向改成 -1。
const int kBodyAxis = 2;
const float kBodyDirection = 1.0f;

const uint32_t kGpsMaxAgeMs = 3000;

Adafruit_LSM6DSO32 imu;
Adafruit_BMP280 baro(&Wire);
TinyGPSPlus gpsParser;
bool imuReady = false;
bool baroReady = false;
uint32_t lastGpsConfigMs = 0;
int gpsConfigSends = 0;

// GPS 沒有電池時，斷電就忘記設定，而且剛開機可能還沒準備好，所以多送幾次。
void configureGps(uint32_t now) {
  if (gpsConfigSends >= 5 || now - lastGpsConfigMs < 2000) return;
  lastGpsConfigMs = now;
  ++gpsConfigSends;
  uint8_t message[avionics::kUbxNav5Size];
  avionics::buildUbxDynamicModel(8, message);
  Serial1.write(message, sizeof(message));
}

}  // namespace

bool simulated() { return false; }
void holdSimulation() {}
void startSimulation(uint32_t) {}

void begin() {
  Wire.begin(pins::kI2cSda, pins::kI2cScl, 400000);
  Wire.setTimeOut(20);  // 感測器接觸不良時很快放棄，不要卡住主程式

  imuReady = imu.begin_I2C(0x6A);
  if (imuReady) {
    imu.setAccelRange(LSM6DSO32_ACCEL_RANGE_32_G);
    imu.setGyroRange(LSM6DS_GYRO_RANGE_2000_DPS);
    imu.setAccelDataRate(LSM6DS_RATE_208_HZ);
    imu.setGyroDataRate(LSM6DS_RATE_208_HZ);
  }
  // 模組的 SDO 接法不同，位址可能是 0x76 或 0x77，兩個都試。
  baroReady = baro.begin(0x76) || baro.begin(0x77);
  if (baroReady) {
    baro.setSampling(Adafruit_BMP280::MODE_NORMAL, Adafruit_BMP280::SAMPLING_X1,
                     Adafruit_BMP280::SAMPLING_X4, Adafruit_BMP280::FILTER_X2,
                     Adafruit_BMP280::STANDBY_MS_1);
  }
  Serial1.setRxBufferSize(1024);
  Serial1.begin(9600, SERIAL_8N1, pins::kGpsRx, pins::kGpsTx);
}

Reading read(uint32_t) {
  Reading r = {};
  if (imuReady) {
    sensors_event_t accel, gyro, temperature;
    r.accelValid = imu.getEvent(&accel, &gyro, &temperature);
    if (r.accelValid) {
      const float a[3] = {accel.acceleration.x, accel.acceleration.y, accel.acceleration.z};
      const float g[3] = {gyro.gyro.x, gyro.gyro.y, gyro.gyro.z};
      bool allZero = true;
      for (int i = 0; i < 3; ++i) {
        r.accel[i] = avionics::metersPerSecond2ToG(a[i]);
        r.gyro[i] = g[i] * RAD_TO_DEG;
        allZero = allZero && a[i] == 0.0f;
      }
      // 線鬆掉時常讀到三軸全 0，真實感測器因為有雜訊不會剛好都是 0。
      r.accelValid = !allZero;
      r.accelG = kBodyDirection * r.accel[kBodyAxis];
    }
  }
  if (baroReady) {
    r.pressurePa = baro.readPressure();
    r.temperatureC = baro.readTemperature();
    r.pressureValid = r.pressurePa > 30000.0f && r.pressurePa < 110000.0f;
  }
  return r;
}

void serviceGps(uint32_t nowMs) {
  while (Serial1.available() > 0) gpsParser.encode(static_cast<char>(Serial1.read()));
  configureGps(nowMs);
}

GpsFix gps(uint32_t) {
  GpsFix f = {};
  f.satellites = static_cast<uint8_t>(gpsParser.satellites.value());
  f.valid = gpsParser.location.isValid() && gpsParser.location.age() < kGpsMaxAgeMs;
  if (f.valid) {
    f.latitudeE7 = static_cast<int32_t>(lround(gpsParser.location.lat() * 1e7));
    f.longitudeE7 = static_cast<int32_t>(lround(gpsParser.location.lng() * 1e7));
    f.altitudeM = static_cast<float>(gpsParser.altitude.meters());
  }
  return f;
}

}  // namespace sensors
