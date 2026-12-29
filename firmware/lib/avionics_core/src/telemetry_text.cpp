#include "telemetry_text.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

namespace avionics {

namespace {

const int kFieldCount = 15;

bool toDouble(const char* text, double* out) {
  char* end = nullptr;
  const double v = strtod(text, &end);
  if (end == text || *end != '\0' || !isfinite(v)) return false;
  *out = v;
  return true;
}

}  // namespace

bool parseTelemetryLine(const char* line, TelemetryText* out) {
  char copy[200];
  if (strlen(line) >= sizeof(copy)) return false;
  strcpy(copy, line);

  // 不用 strtok：它會把連續的逗號當成一個，空欄位就會消失。
  char* field[kFieldCount];
  int count = 0;
  char* start = copy;
  for (char* p = copy;; ++p) {
    if (*p != ',' && *p != '\0') continue;
    if (count == kFieldCount) return false;
    const bool last = *p == '\0';
    *p = '\0';
    field[count++] = start;
    start = p + 1;
    if (last) break;
  }
  if (count != kFieldCount || strcmp(field[0], "TLM") != 0) return false;

  double n[kFieldCount] = {0};
  const int required[] = {1, 2, 3, 5, 6, 7, 8, 9, 12};
  for (int i : required) {
    if (!toDouble(field[i], &n[i])) return false;
  }
  if (n[1] != kPacketVersion) return false;

  int state = 0;
  while (state < kFlightStateCount &&
         strcmp(field[4], flightStateName(static_cast<FlightState>(state))) != 0) {
    ++state;
  }
  if (state == kFlightStateCount) return false;

  TelemetryText t = {};
  t.data.sequence = static_cast<uint16_t>(n[2]);
  t.data.timeMs = static_cast<uint32_t>(n[3]);
  t.data.state = static_cast<FlightState>(state);
  t.data.altitudeM = static_cast<float>(n[5]);
  t.data.velocityMps = static_cast<float>(n[6]);
  t.data.accelG = static_cast<float>(n[7]);
  t.data.batteryMv = static_cast<uint16_t>(n[8]);
  t.data.flags = static_cast<uint16_t>(n[9]);
  t.data.satellites = static_cast<uint8_t>(n[12]);
  if (toDouble(field[10], &n[10]) && toDouble(field[11], &n[11])) {
    t.data.latitudeE7 = static_cast<int32_t>(lround(n[10] * 1e7));
    t.data.longitudeE7 = static_cast<int32_t>(lround(n[11] * 1e7));
  } else {
    t.data.flags |= kFlagGpsInvalid;
  }
  if (toDouble(field[13], &n[13]) && toDouble(field[14], &n[14])) {
    t.hasRadio = true;
    t.rssiDbm = static_cast<float>(n[13]);
    t.snrDb = static_cast<float>(n[14]);
  }
  *out = t;
  return true;
}

}  // namespace avionics
