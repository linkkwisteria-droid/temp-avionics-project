#pragma once
// 開傘輸出設定。預設編譯沒有任何開傘輸出；複製成 recovery_local.h 才會啟用。
// recovery_local.h 不會進 repo。
//
// !!! 目前只准接 LED 或燈泡，不准接 e-match !!!
// 腳位（Q03）與通道數（Q07）還沒決定，也還沒通過安全審查，見 SAFETY.md。
// 航電第一次飛行只當記錄器，不要啟用這個檔案。

// D0。這支腳原本量電池電壓，啟用前要拆掉主板的 R1、R2、C1：
// 介面板的下拉電阻一旦鬆脫，分壓後的約 2 V 就可能讓 MOSFET 部分導通。
#define RECOVERY_FIRE_PIN 1

// 以下都是假設值，要由推進組、回收組與安全審查人確認。
#define RECOVERY_PULSE_MS 1000
#define RECOVERY_MIN_APOGEE_M 15.0f  // UNO12 小火箭預估最高約 42–48 m

// 用模擬資料在桌上測試 LED 時才設成 1。設成 0 時，模擬版永遠不會輸出。
#define RECOVERY_BENCH_TEST 0
