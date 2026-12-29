#pragma once

// 地面站控制板：ESP32-S3-DevKitC-1U-N8R8。數字是 GPIO 編號，也是板上的印字。
// 避開 0、3、45、46（開機設定）、19、20（USB）、35–37（PSRAM）、43、44（除錯序列埠）。
// 修改時必須同一個 PR 更新 docs/interfaces.md。
namespace pins {

const int kJoystickX = 4;  // 類比輸入只能用 GPIO1–10：開著 WiFi 時 ADC2 不能用
const int kJoystickY = 5;
const int kPanServo = 6;
const int kTiltServo = 7;

const int kButtonAuto = 15;
const int kButtonHold = 16;
const int kButtonHome = 17;
const int kButtonMark = 18;
const int kButtonAck = 10;

const int kI2cSda = 8;
const int kI2cScl = 9;

const int kBuzzer = 11;
const int kLedLink = 12;
const int kLedTrack = 13;
const int kLedAlarm = 14;

const int kTelemetryRx = 1;  // 接 LoRa 板的 D6

}  // namespace pins
