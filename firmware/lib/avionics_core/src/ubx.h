#pragma once
#include <stddef.h>
#include <stdint.h>

// u-blox GPS 的二進位設定指令。
namespace avionics {

const size_t kUbxNav5Size = 44;

// 產生 UBX-CFG-NAV5：設定「動態模型」。
// 預設模型是給車用的，超過約 12 km 高度或特定速度就不輸出定位；
// 上箭要用 airborne 模型。model：6 = airborne <1g、8 = airborne <4g。
// 火箭推進段會超過 4 g，所以上升時 GPS 仍可能失鎖，不能拿來判斷最高點（D04）。
void buildUbxDynamicModel(uint8_t model, uint8_t out[kUbxNav5Size]);

}  // namespace avionics
