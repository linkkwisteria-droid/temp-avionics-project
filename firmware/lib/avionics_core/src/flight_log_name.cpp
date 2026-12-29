#include "flight_log_name.h"

#include <string.h>

namespace avionics {

bool isFlightLogName(const char* name) {
  if (name == nullptr || strlen(name) != 11) return false;
  if (strncmp(name, "FLT", 3) != 0 || strcmp(name + 7, ".CSV") != 0) return false;
  for (int i = 3; i < 7; ++i) {
    if (name[i] < '0' || name[i] > '9') return false;
  }
  return true;
}

}  // namespace avionics
