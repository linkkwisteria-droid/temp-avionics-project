#pragma once
#include <stddef.h>
#include <stdint.h>

#include "flight_state.h"

// 航電和酬載之間的 UART 文字格式，每行一筆，用逗號分開。
// 航電 → 酬載：AV,狀態編號,航電時間ms　以及　SET,QUALITY,數字
// 酬載 → 航電：CAM,REC 或 NO_CARD,每秒張數,供電mV
// 酬載送來的內容只用來顯示，**絕不影響飛行判斷或回收輸出**。
namespace avionics {

struct AvionicsStatus {
  FlightState state;
  uint32_t timeMs;
};

struct CameraStatus {
  bool recording;
  float framesPerSecond;
  unsigned supplyMv;
};

const int kMinJpegQuality = 8;  // 數字越小畫質越好、檔案越大
const int kMaxJpegQuality = 40;

// 回傳寫入的長度（不含結尾），緩衝區不夠就回傳 0。
size_t formatAvionicsStatus(const AvionicsStatus& status, char* out, size_t size);
size_t formatSetQuality(int quality, char* out, size_t size);

// 格式不對就回傳 false，不改動 out。
bool parseAvionicsStatus(const char* line, AvionicsStatus* out);
bool parseSetQuality(const char* line, int* out);
bool parseCameraStatus(const char* line, CameraStatus* out);

// 把收到的字元拼成一行。太長的行整行丟掉，不會只留半行被誤讀。
class LineReader {
 public:
  LineReader() : length_(0), overflow_(false) {}
  // 收滿一行就回傳 true，內容在 line()。
  bool push(char c);
  const char* line() const { return line_; }

 private:
  char line_[64];
  size_t length_;
  bool overflow_;
};

}  // namespace avionics
