#pragma once
#include "telemetry_packet.h"

namespace avionics {

struct TelemetryText {
  TelemetryData data;
  bool hasRadio;
  float rssiDbm;
  float snrDb;
};

// 讀回 formatTelemetryLine 產生的文字行（不含換行）。
// 地面站控制板靠它取得資料，不接電腦時也能顯示。格式不對就回傳 false，不改動 out。
bool parseTelemetryLine(const char* line, TelemetryText* out);

}  // namespace avionics
