#pragma once
#include <stddef.h>
#include <stdint.h>

// 圖傳：一張 JPEG 比一個 UDP 封包大，所以切成小塊傳送，地面再拼回來。
namespace avionics {

const uint8_t kVideoMagic = 0x56;  // 'V'
const size_t kVideoHeaderSize = 8;
const size_t kVideoChunkData = 1200;  // 加上標頭後小於 1500，避免被網路再切一次
const size_t kVideoPacketMax = kVideoHeaderSize + kVideoChunkData;

// 這張圖需要幾個封包；0 代表太大或沒有資料，應該放棄這張。
uint8_t videoChunkCount(size_t frameSize);

// 把第 index 塊寫進 out（至少 kVideoPacketMax），回傳封包長度，0 = 參數錯誤。
size_t writeVideoChunk(uint16_t frameId, const uint8_t* frame, size_t frameSize, uint8_t index,
                       uint8_t* out);

// 把收到的封包拼回一張圖。漏掉任何一塊就丟掉整張：
// 圖傳寧可少一張，也不要等重傳而越來越慢。
class VideoAssembler {
 public:
  VideoAssembler(uint8_t* buffer, size_t capacity)
      : buffer_(buffer), capacity_(capacity), active_(false), frameId_(0), size_(0), count_(0),
        received_(0) {}

  // 收滿一張時回傳 true，內容在 frame()、長度在 frameSize()。
  bool add(const uint8_t* packet, size_t length);

  const uint8_t* frame() const { return buffer_; }
  size_t frameSize() const { return size_; }

 private:
  uint8_t* buffer_;
  size_t capacity_;
  bool active_;
  uint16_t frameId_;
  size_t size_;
  uint8_t count_;
  uint8_t received_;
  uint8_t seen_[32];  // 每個 bit 代表一塊有沒有收到
};

// 雲台板用 USB 把影像交給電腦時的標頭：A5 5A、長度(4)、CRC16(2)。
// 文字行全是 ASCII，不會出現 0xA5，所以影像和文字可以共用同一條 USB。
const size_t kUsbFrameHeaderSize = 8;
void writeUsbFrameHeader(const uint8_t* frame, size_t frameSize, uint8_t out[kUsbFrameHeaderSize]);

}  // namespace avionics
