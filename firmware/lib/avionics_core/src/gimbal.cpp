#include "gimbal.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

namespace avionics {

namespace {

float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

bool parseAngle(const char** cursor, char terminator, float* out) {
  char* end = nullptr;
  const float value = strtof(*cursor, &end);
  if (end == *cursor || *end != terminator) return false;
  if (!isfinite(value) || fabsf(value) > 360.0f) return false;
  *out = value;
  *cursor = end + 1;
  return true;
}

}  // namespace

bool parseAimCommand(const char* line, AimCommand* out) {
  if (strncmp(line, "AIM,", 4) != 0) return false;
  const char* cursor = line + 4;
  AimCommand parsed;
  if (!parseAngle(&cursor, ',', &parsed.panDeg)) return false;
  if (!parseAngle(&cursor, '\0', &parsed.tiltDeg)) return false;
  *out = parsed;
  return true;
}

ServoAxis::ServoAxis(const ServoConfig& config, float startDeg) : config_(config) {
  currentDeg_ = targetDeg_ = clampf(startDeg, config.minDeg, config.maxDeg);
}

void ServoAxis::setTarget(float deg) { targetDeg_ = clampf(deg, config_.minDeg, config_.maxDeg); }

uint16_t ServoAxis::update(float dtS) {
  const float step = config_.maxDegPerS * (dtS > 0.0f ? dtS : 0.0f);
  currentDeg_ += clampf(targetDeg_ - currentDeg_, -step, step);
  const float servoDeg = clampf(config_.zeroDeg + config_.direction * currentDeg_, 0.0f, 180.0f);
  const float span = static_cast<float>(config_.maxPulseUs - config_.minPulseUs);
  return static_cast<uint16_t>(config_.minPulseUs + span * servoDeg / 180.0f + 0.5f);
}

}  // namespace avionics
