#include "flight_log.h"

#include <Arduino.h>
#include <SD.h>
#include <SPI.h>

#include "board_pins.h"

namespace flight_log {

namespace {

const uint32_t kFlushPeriodMs = 1000;
File file;
SPIClass sdSpi(HSPI);  // LoRa 用另一組 SPI，互不影響
bool ok = false;
bool cardReady = false;
char name[20] = "";
uint32_t lastFlushMs = 0;

}  // namespace

bool working() { return ok; }
bool mounted() { return cardReady; }
const char* currentName() { return ok ? name + 1 : ""; }  // 去掉開頭的斜線
void flush() {
  if (ok) file.flush();
}

bool begin() {
  // 任務板的 SPI 裝置和 microSD 共用：先讓它保持未選取，才不會兩個一起回應。
  digitalWrite(pins::kPayloadCs, HIGH);
  pinMode(pins::kPayloadCs, OUTPUT);
  sdSpi.begin(pins::kSpiSck, pins::kSpiMiso, pins::kSpiMosi, pins::kSdCs);
  if (!SD.begin(pins::kSdCs, sdSpi, 10000000)) return false;
  cardReady = true;

  // 找第一個沒用過的編號，絕不覆蓋以前的飛行資料。
  for (int i = 1; i < 10000; ++i) {
    snprintf(name, sizeof(name), "/FLT%04d.CSV", i);
    if (!SD.exists(name)) break;
    if (i == 9999) return false;
  }
  file = SD.open(name, FILE_WRITE);
  if (!file) return false;
  ok = file.println(
           "time_ms,state,ax_g,ay_g,az_g,gx_dps,gy_dps,gz_dps,pressure_pa,temp_c,altitude_m,"
           "velocity_mps,lat_e7,lon_e7,gps_alt_m,sats,battery_mv,detect") > 0;
  file.flush();
  Serial.printf("# logging to %s\n", name);
  return ok;
}

void write(uint32_t nowMs, avionics::FlightState state, const sensors::Reading& r, float altitudeM,
           float velocityMps, const sensors::GpsFix& fix, uint16_t batteryMv,
           bool detectClosed) {
  if (!ok) return;
  char line[240];
  const int n = snprintf(
      line, sizeof(line),
      "%lu,%s,%.3f,%.3f,%.3f,%.1f,%.1f,%.1f,%.1f,%.1f,%.2f,%.2f,%ld,%ld,%.1f,%u,%u,%d\n",
      static_cast<unsigned long>(nowMs), avionics::flightStateName(state), r.accel[0], r.accel[1],
      r.accel[2], r.gyro[0], r.gyro[1], r.gyro[2], r.pressurePa, r.temperatureC, altitudeM,
      velocityMps, static_cast<long>(fix.valid ? fix.latitudeE7 : 0),
      static_cast<long>(fix.valid ? fix.longitudeE7 : 0), fix.altitudeM, fix.satellites, batteryMv,
      detectClosed ? 1 : 0);
  if (n <= 0 || n >= static_cast<int>(sizeof(line)) ||
      file.write(reinterpret_cast<const uint8_t*>(line), n) != static_cast<size_t>(n)) {
    ok = false;  // 卡片拔掉或寫滿；由遙測旗標告訴地面
    return;
  }
  // 每秒寫實一次：突然斷電最多只少一秒資料。
  if (nowMs - lastFlushMs >= kFlushPeriodMs) {
    lastFlushMs = nowMs;
    file.flush();
  }
}

}  // namespace flight_log
