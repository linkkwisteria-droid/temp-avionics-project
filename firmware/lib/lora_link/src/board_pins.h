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

// 以下是 P1b 空中主板與上層板。
const int kBatterySense = 1;  // D0，分壓一半
const int kBuzzer = 2;        // D1
const int kSdCs = 3;          // D2
const int kPanelLed = 4;      // D3，高電位才會亮
const int kI2cSda = 5;        // D4
const int kI2cScl = 6;        // D5
const int kGpsTx = 43;        // D6，MCU 送出，接 GPS 的 RXD
const int kGpsRx = 44;        // D7，MCU 接收，接 GPS 的 TXD

// 地面 LoRa 板用同一支 D6 把資料送給控制板。
const int kGroundUartTx = 43;

// 開傘介面板預留給舵機的三支 PWM 腳位（建議，待決 Q03）。只有 XIAO ESP32S3 Plus 才有，
// 目前沒有程式使用。
const int kServo1 = 11;  // D19
const int kServo2 = 12;  // D18
const int kServo3 = 13;  // D17

// 這裡故意沒有點火腳位：腳位分配（Q03）與通道數（Q07）都還沒決定。
// 桌上測試用的腳位只寫在 firmware/flight/include/recovery_local.example.h，見 SAFETY.md。

}  // namespace pins
