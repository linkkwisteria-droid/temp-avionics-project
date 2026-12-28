#include "crc16.h"

namespace avionics {

uint16_t crc16(const uint8_t* data, size_t length) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < length; ++i) {
    crc = static_cast<uint16_t>(crc ^ (static_cast<uint16_t>(data[i]) << 8));
    for (int bit = 0; bit < 8; ++bit) {
      const bool topBitSet = (crc & 0x8000) != 0;
      crc = static_cast<uint16_t>(crc << 1);
      if (topBitSet) {
        crc = static_cast<uint16_t>(crc ^ 0x1021);
      }
    }
  }
  return crc;
}

}  // namespace avionics
