#pragma once

// Heltec WiFi LoRa 32 V3 的腳位，數字是 GPIO 編號。空中主板和地面 LoRa 板都用這一款。
// 來源是 Heltec 規格書與 Arduino-ESP32 的 pins_arduino.h，狀態在 docs/interfaces.md。
// 修改時必須同一個 PR 更新 docs/interfaces.md。
namespace pins {

// ---- 板上已經接好的，不能改 ----
const int kLoraNss = 8;  // LoRa 有自己的 SPI，不和 microSD 或酬載共用
const int kLoraSck = 9;
const int kLoraMosi = 10;
const int kLoraMiso = 11;
const int kLoraReset = 12;
const int kLoraBusy = 13;
const int kLoraDio1 = 14;
const int kOledSda = 17;
const int kOledScl = 18;
const int kOledReset = 21;
const int kStatusLed = 35;     // 高電位才會亮
const int kOledPower = 36;     // Vext，低電位才供電給螢幕
const int kBatterySense = 1;   // 板上已有 390k + 100k 分壓
const int kBatteryEnable = 37; // 要先打開才量得到；V3.1 和 V3.2 的極性相反

// ---- 空中主板（P1b）自己接的 ----
const int kSdCs = 2;
const int kI2cSda = 41;  // 感測器專用
const int kI2cScl = 42;
const int kGpsTx = 47;   // MCU 送出，接 GPS 的 RXD
const int kGpsRx = 48;   // MCU 接收，接 GPS 的 TXD
const int kBuzzer = 46;  // 開機設定腳位，開機時必須是低電位；蜂鳴器電路的下拉剛好符合

// ---- 主板接到任務板的固定介面 ----
// 這四支用途固定，換任務時不能改：IO4 在待發射就會變高電位，**不可以拿它開傘**。
const int kRecoveryIo1 = 4;   // 偵測輸入，也能讀類比電壓
const int kRecoveryIo2 = 5;   // NMOS 輸出
const int kRecoveryIo3 = 6;   // 伺服馬達
const int kPayloadPower = 7;  // 酬載電源，高電位開
const int kPayloadTx = 33;    // 酬載專用 UART（UART2）
const int kPayloadRx = 34;
const int kPayloadSda = 19;   // 任務 I2C。目前的韌體沒有使用
const int kPayloadScl = 20;
const int kSpiSck = 38;       // 和主板的 microSD 共用
const int kSpiMiso = 39;
const int kSpiMosi = 40;
const int kPayloadCs = 26;    // 任務 SPI 的片選

// 地面 LoRa 板把資料送給控制板。
const int kGroundUartTx = 47;

// 地面 LoRa 板的按鈕與燈。按鈕另一端接 GND。
const int kGroundLeft = 4;
const int kGroundRight = 5;
const int kGroundOk = 6;
const int kGroundGo = 7;       // GO / NO-GO 大按鈕
const int kGroundGoLed = 41;   // 綠燈：火箭回報在 PAD
const int kGroundNoGoLed = 42; // 紅燈：火箭回報不在 PAD，或沒有訊號

// 預設編譯不會把 IO2、IO3 設成輸出。要啟用見 recovery_local.example.h 與 SAFETY.md。

}  // namespace pins
