#include "payload_link.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

namespace avionics {

namespace {

size_t checked(int written, size_t size) {
  return written > 0 && static_cast<size_t>(written) < size ? static_cast<size_t>(written) : 0;
}

// %n 記錄讀到哪裡：後面還有多餘的字就算格式錯誤。
bool consumed(const char* line, int end) { return end > 0 && line[end] == '\0'; }

}  // namespace

size_t formatAvionicsStatus(const AvionicsStatus& status, char* out, size_t size) {
  return checked(snprintf(out, size, "AV,%u,%lu", static_cast<unsigned>(status.state),
                          static_cast<unsigned long>(status.timeMs)),
                 size);
}

size_t formatSetQuality(int quality, char* out, size_t size) {
  if (quality < kMinJpegQuality || quality > kMaxJpegQuality) return 0;
  return checked(snprintf(out, size, "SET,QUALITY,%d", quality), size);
}

bool parseAvionicsStatus(const char* line, AvionicsStatus* out) {
  unsigned state = 0;
  unsigned long timeMs = 0;
  int end = 0;
  if (sscanf(line, "AV,%1u,%10lu%n", &state, &timeMs, &end) != 2 || !consumed(line, end)) return false;
  if (state >= kFlightStateCount) return false;
  out->state = static_cast<FlightState>(state);
  out->timeMs = static_cast<uint32_t>(timeMs);
  return true;
}

bool parseSetQuality(const char* line, int* out) {
  int quality = 0;
  int end = 0;
  if (sscanf(line, "SET,QUALITY,%3d%n", &quality, &end) != 1 || !consumed(line, end)) return false;
  if (quality < kMinJpegQuality || quality > kMaxJpegQuality) return false;
  *out = quality;
  return true;
}

bool parseCameraStatus(const char* line, CameraStatus* out) {
  char mode[8] = "";
  float fps = 0.0f;
  unsigned mv = 0;
  int end = 0;
  if (sscanf(line, "CAM,%7[A-Z_],%f,%5u%n", mode, &fps, &mv, &end) != 3 || !consumed(line, end)) {
    return false;
  }
  const bool recording = strcmp(mode, "REC") == 0;
  if (!recording && strcmp(mode, "NO_CARD") != 0) return false;
  if (!isfinite(fps) || fps < 0.0f || fps > 1000.0f) return false;
  out->recording = recording;
  out->framesPerSecond = fps;
  out->supplyMv = mv;
  return true;
}

bool LineReader::push(char c) {
  if (c == '\n' || c == '\r') {
    const bool complete = length_ > 0 && !overflow_;
    line_[length_] = '\0';
    length_ = 0;
    overflow_ = false;
    return complete;
  }
  if (length_ >= sizeof(line_) - 1) {
    overflow_ = true;
    return false;
  }
  line_[length_++] = c;
  return false;
}

}  // namespace avionics
