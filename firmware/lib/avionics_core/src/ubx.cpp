#include "ubx.h"

namespace avionics {

void buildUbxDynamicModel(uint8_t model, uint8_t out[kUbxNav5Size]) {
  for (size_t i = 0; i < kUbxNav5Size; ++i) out[i] = 0;
  out[0] = 0xB5;  // 固定開頭
  out[1] = 0x62;
  out[2] = 0x06;  // CFG
  out[3] = 0x24;  // NAV5
  out[4] = 36;    // 內容長度，低位在前
  out[6] = 0x01;  // mask bit 0：只改動態模型，其他設定維持原樣
  out[8] = model;
  uint8_t a = 0;
  uint8_t b = 0;
  for (size_t i = 2; i < kUbxNav5Size - 2; ++i) {
    a = static_cast<uint8_t>(a + out[i]);
    b = static_cast<uint8_t>(b + a);
  }
  out[kUbxNav5Size - 2] = a;
  out[kUbxNav5Size - 1] = b;
}

}  // namespace avionics
