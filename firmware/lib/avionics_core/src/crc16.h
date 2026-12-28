#pragma once
#include <stddef.h>
#include <stdint.h>

namespace avionics {

// CRC-16/CCITT-FALSE（多項式 0x1021、初始值 0xFFFF）。
// 無線傳輸可能讓幾個 bit 出錯；接收端重算 CRC，不一致就丟掉整包，
// 才不會把錯的高度當成真的。
uint16_t crc16(const uint8_t* data, size_t length);

}  // namespace avionics
