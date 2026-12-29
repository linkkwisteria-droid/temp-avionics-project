#include "status_display.h"

#include <Arduino.h>
#include <U8g2lib.h>
#include <Wire.h>

#include "board_pins.h"

namespace status_display {

namespace {

// 用第二組 I2C，螢幕故障時不會卡住感測器那一組。
U8G2_SSD1306_128X64_NONAME_F_2ND_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
bool ready = false;

}  // namespace

void begin() {
  pinMode(pins::kOledPower, OUTPUT);
  digitalWrite(pins::kOledPower, LOW);
  pinMode(pins::kOledReset, OUTPUT);
  digitalWrite(pins::kOledReset, LOW);
  delay(20);
  digitalWrite(pins::kOledReset, HIGH);
  delay(20);
  Wire1.begin(pins::kOledSda, pins::kOledScl, 400000);
  Wire1.setTimeOut(20);
  Wire1.beginTransmission(0x3C);
  ready = Wire1.endTransmission() == 0;  // 螢幕拆掉或壞掉也能正常運作
  if (ready) oled.begin();
}

void show(const char* title, const char (&lines)[kLineCount][22]) {
  if (!ready) return;
  oled.clearBuffer();
  oled.setFont(u8g2_font_7x14B_tf);
  oled.drawStr(0, 12, title);
  oled.setFont(u8g2_font_6x10_tf);
  for (int i = 0; i < kLineCount; ++i) oled.drawStr(0, 23 + i * 10, lines[i]);
  oled.sendBuffer();
}

}  // namespace status_display
