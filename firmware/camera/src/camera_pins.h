#pragma once

// XIAO ESP32S3 Sense 的腳位（GPIO 編號）。
// 相機腳位取自 Arduino-ESP32 CameraWebServer 範例的 CAMERA_MODEL_XIAO_ESP32S3。
// microSD 腳位取自 Seeed wiki；CS 在部分頁面寫的不同，待實機驗證。
namespace pins {

const int kSdCs = 21;  // 和板上的黃色 LED 同一腳，所以不能再用那顆 LED
const int kSdSck = 7;
const int kSdMiso = 8;
const int kSdMosi = 9;

const int kBatterySense = 1;  // D0，分壓一半
const int kStatusLed = 2;     // D1，外接，高電位才會亮
const int kAvionicsTx = 43;   // D6，酬載送出，接任務板的 PAY_RX
const int kAvionicsRx = 44;   // D7，接收航電的狀態與設定

}  // namespace pins
