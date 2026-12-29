#pragma once
#include <stddef.h>
#include <stdint.h>

// 對 RadioLib 的薄包裝，讓空中與地面使用同一份腳位與設定。
namespace lora_link {

enum class BeginResult { Ready, Disabled, Failed };

// Disabled：沒有設定頻率。Failed：晶片沒有回應或設定被拒絕，原因見 lastError()。
BeginResult begin();
int lastError();

// 開始送出後立刻返回，不等傳完：一包要幾十毫秒，等待期間主程式不能停。
// 上一包還沒送完時回傳 false，這一包就跳過。
bool startSend(const uint8_t* data, size_t length);

// 每次 loop() 都要呼叫，負責收尾已送完的封包。
void serviceSend();
bool isSending();

bool startReceive();

// 設成 true 後，每次送完都會自動改成接收。設成 false 會立刻停止接收。
void setListening(bool on);

struct Received {
  size_t length;     // 原始長度，可能大於 buffer
  float rssiDbm;
  float snrDb;
  int error;         // 0 = 正常
};

// 有收到東西才回傳 true，並自動繼續接收下一包。
bool pollReceive(uint8_t* buffer, size_t bufferSize, Received* out);

}  // namespace lora_link
