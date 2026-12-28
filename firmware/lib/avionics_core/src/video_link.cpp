#include "video_link.h"

#include <string.h>

#include "crc16.h"

// 標頭：magic(1)、塊編號(1)、總塊數(1)、保留(1)、圖編號(2)、最後一塊長度(2)，低位在前。
namespace avionics {

uint8_t videoChunkCount(size_t frameSize) {
  const size_t count = (frameSize + kVideoChunkData - 1) / kVideoChunkData;
  return count > 255 ? 0 : static_cast<uint8_t>(count);
}

size_t writeVideoChunk(uint16_t frameId, const uint8_t* frame, size_t frameSize, uint8_t index,
                       uint8_t* out) {
  const uint8_t count = videoChunkCount(frameSize);
  if (index >= count) return 0;
  const size_t lastSize = frameSize - (count - 1u) * kVideoChunkData;
  const size_t size = index + 1 == count ? lastSize : kVideoChunkData;
  out[0] = kVideoMagic;
  out[1] = index;
  out[2] = count;
  out[3] = 0;
  out[4] = static_cast<uint8_t>(frameId & 0xFF);
  out[5] = static_cast<uint8_t>(frameId >> 8);
  out[6] = static_cast<uint8_t>(lastSize & 0xFF);
  out[7] = static_cast<uint8_t>(lastSize >> 8);
  memcpy(out + kVideoHeaderSize, frame + index * kVideoChunkData, size);
  return kVideoHeaderSize + size;
}

bool VideoAssembler::add(const uint8_t* packet, size_t length) {
  if (length <= kVideoHeaderSize || packet[0] != kVideoMagic) return false;
  const uint8_t index = packet[1];
  const uint8_t count = packet[2];
  const uint16_t id = static_cast<uint16_t>(packet[4] | (packet[5] << 8));
  const size_t lastSize = static_cast<size_t>(packet[6] | (packet[7] << 8));
  const size_t dataSize = length - kVideoHeaderSize;
  if (count == 0 || index >= count || lastSize == 0 || lastSize > kVideoChunkData) return false;
  if (dataSize != (index + 1 == count ? lastSize : kVideoChunkData)) return false;
  const size_t total = (count - 1u) * kVideoChunkData + lastSize;
  if (total > capacity_) return false;

  if (!active_ || id != frameId_ || count != count_ || total != size_) {
    active_ = true;
    frameId_ = id;
    size_ = total;
    count_ = count;
    received_ = 0;
    memset(seen_, 0, sizeof(seen_));
  }
  const uint8_t mask = static_cast<uint8_t>(1u << (index % 8));
  if (seen_[index / 8] & mask) return false;  // 重複收到
  seen_[index / 8] = static_cast<uint8_t>(seen_[index / 8] | mask);
  memcpy(buffer_ + index * kVideoChunkData, packet + kVideoHeaderSize, dataSize);
  if (++received_ < count_) return false;
  active_ = false;
  return true;
}

void writeUsbFrameHeader(const uint8_t* frame, size_t frameSize, uint8_t out[kUsbFrameHeaderSize]) {
  out[0] = 0xA5;
  out[1] = 0x5A;
  for (int i = 0; i < 4; ++i) out[2 + i] = static_cast<uint8_t>((frameSize >> (8 * i)) & 0xFF);
  const uint16_t crc = crc16(frame, frameSize);
  out[6] = static_cast<uint8_t>(crc & 0xFF);
  out[7] = static_cast<uint8_t>(crc >> 8);
}

}  // namespace avionics
