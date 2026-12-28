#pragma once

// XIAO ESP32S3 + Wio-SX1262（板對板接頭版）的腳位，數字是 GPIO 編號。
// 來源是 Seeed 的兩份原理圖，推導過程與狀態在 docs/interfaces.md。
// 修改時必須同一個 PR 更新 docs/interfaces.md。
namespace pins {

const int kLoraSck = 7;    // D8，和其他 SPI 裝置共用
const int kLoraMiso = 8;   // D9
const int kLoraMosi = 9;   // D10
const int kLoraNss = 41;
const int kLoraReset = 42;
const int kLoraBusy = 40;
const int kLoraDio1 = 39;
const int kLoraRfSwitch = 38;

// XIAO 板上的 LED，低電位才會亮。和 Wio-SX1262 的按鈕是同一支腳位，
// 所以程式點亮 LED 時不要按那顆按鈕。
const int kStatusLed = 21;

// 這裡故意沒有點火腳位：腳位分配（Q03）與通道數（Q07）都還沒決定，
// 而且點火相關程式必須先經過安全審查，見 SAFETY.md。

}  // namespace pins
