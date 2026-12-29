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

// 以下是 P1b 空中主板，主控是 XIAO ESP32S3 Plus。
const int kBatterySense = 10;  // D16，背面焊點。板上沒有分壓，要自己接兩顆 220k
const int kBuzzer = 2;        // D1
const int kSdCs = 3;          // D2
const int kPanelLed = 4;      // D3，高電位才會亮
const int kI2cSda = 5;        // D4
const int kI2cScl = 6;        // D5
const int kGpsTx = 43;        // D6，MCU 送出，接 GPS 的 RXD
const int kGpsRx = 44;        // D7，MCU 接收，接 GPS 的 TXD

// 地面 LoRa 板用同一支 D6 把資料送給控制板。
const int kGroundUartTx = 43;

// 主板接到回收板的四支腳位（建議，待決 Q03）。GPIO11–13 只有 XIAO ESP32S3 Plus 才有。
// 用途由插上的回收板決定；下面是通用回收板的預設用途。
const int kRecoveryIo1 = 1;   // D0，偵測輸入
const int kRecoveryIo2 = 11;  // D19，NMOS 輸出
const int kRecoveryIo3 = 12;  // D18，伺服馬達
const int kRecoveryIo4 = 13;  // D17，備用

// 預設編譯不會把 IO2–IO4 設成輸出。要啟用見 recovery_local.example.h 與 SAFETY.md。

}  // namespace pins
