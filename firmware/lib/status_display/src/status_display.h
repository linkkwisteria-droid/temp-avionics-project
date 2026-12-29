#pragma once

// Heltec 板上的 OLED，空中與地面共用。
// 更新一次大約要 25 ms，所以空中韌體只在地面時更新，飛行中不碰螢幕。
namespace status_display {

const int kLineCount = 5;

void begin();
// title 用大字顯示，lines 是下面的小字，每行最多 21 個英文字。
void show(const char* title, const char (&lines)[kLineCount][22]);

}  // namespace status_display
