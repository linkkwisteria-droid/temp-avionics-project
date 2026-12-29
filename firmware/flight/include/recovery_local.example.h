#pragma once
// 回收輸出設定。預設編譯沒有任何回收輸出；複製成 recovery_local.h 才會啟用。
// recovery_local.h 不會進 repo。
//
// !!! 目前只准接 LED、燈泡或沒有負載的伺服馬達，不准接 e-match !!!
// 腳位（Q03）與通道數（Q07）還沒決定，也還沒通過安全審查，見 SAFETY.md。
// 航電第一次飛行只當記錄器，不要啟用這個檔案。
//
// 腳位固定在 board_pins.h：NMOS 是 IO2，伺服馬達是 IO3，偵測是 IO1。
// 兩種輸出可以只用一種，不用的設成 0。兩種都用時會同時動作。

#define RECOVERY_USE_NMOS 1
#define RECOVERY_USE_SERVO 1

// 以下都是假設值，要由推進組、回收組與安全審查人確認。
#define RECOVERY_PULSE_MS 1000       // NMOS 只導通這麼久
#define RECOVERY_MIN_APOGEE_M 15.0f  // UNO12 小火箭預估最高約 42–48 m

// 伺服馬達的脈波寬度（微秒）。開機就會轉到 CLOSED，釋放後停在 OPEN 直到斷電。
// 先拆下連桿試角度：超出行程會卡住並耗大電流。
#define RECOVERY_SERVO_CLOSED_US 1200
#define RECOVERY_SERVO_OPEN_US 1800

// 用模擬資料在桌上測試時才設成 1。設成 0 時，模擬版永遠不會輸出。
#define RECOVERY_BENCH_TEST 0
