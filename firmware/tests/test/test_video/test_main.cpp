#include <string.h>
#include <unity.h>

#include "crc16.h"
#include "video_link.h"

using namespace avionics;

static uint8_t frame[5000];
static uint8_t buffer[8000];

void setUp() {
  for (size_t i = 0; i < sizeof(frame); ++i) frame[i] = static_cast<uint8_t>(i * 7 + i / 256);
}
void tearDown() {}

static size_t chunk(uint16_t id, size_t size, uint8_t index, uint8_t* out) {
  return writeVideoChunk(id, frame, size, index, out);
}

void test_chunk_count() {
  TEST_ASSERT_EQUAL_UINT8(0, videoChunkCount(0));
  TEST_ASSERT_EQUAL_UINT8(1, videoChunkCount(1));
  TEST_ASSERT_EQUAL_UINT8(1, videoChunkCount(kVideoChunkData));
  TEST_ASSERT_EQUAL_UINT8(2, videoChunkCount(kVideoChunkData + 1));
  TEST_ASSERT_EQUAL_UINT8(255, videoChunkCount(255 * kVideoChunkData));
  TEST_ASSERT_EQUAL_UINT8(0, videoChunkCount(255 * kVideoChunkData + 1));
}

void test_out_of_order_and_duplicates() {
  VideoAssembler a(buffer, sizeof(buffer));
  uint8_t p[kVideoPacketMax];
  const uint8_t order[] = {4, 0, 0, 2, 1};
  for (uint8_t i : order) TEST_ASSERT_FALSE(a.add(p, chunk(9, 5000, i, p)));
  TEST_ASSERT_TRUE(a.add(p, chunk(9, 5000, 3, p)));
  TEST_ASSERT_EQUAL_UINT32(5000, a.frameSize());
  TEST_ASSERT_EQUAL_MEMORY(frame, a.frame(), 5000);
}

void test_missing_chunk_drops_only_that_frame() {
  VideoAssembler a(buffer, sizeof(buffer));
  uint8_t p[kVideoPacketMax];
  TEST_ASSERT_FALSE(a.add(p, chunk(1, 3000, 0, p)));
  TEST_ASSERT_FALSE(a.add(p, chunk(1, 3000, 1, p)));  // 第 2 塊遺失
  TEST_ASSERT_FALSE(a.add(p, chunk(2, 2000, 0, p)));
  TEST_ASSERT_TRUE(a.add(p, chunk(2, 2000, 1, p)));
  TEST_ASSERT_EQUAL_UINT32(2000, a.frameSize());
  TEST_ASSERT_EQUAL_MEMORY(frame, a.frame(), 2000);
}

void test_rejects_bad_packets() {
  uint8_t small[1000];
  VideoAssembler a(small, sizeof(small));
  uint8_t p[kVideoPacketMax];
  const size_t n = chunk(1, 5000, 0, p);
  TEST_ASSERT_FALSE(a.add(p, n));      // 超過緩衝區，不可以寫入
  TEST_ASSERT_FALSE(a.add(p, 3));
  TEST_ASSERT_FALSE(a.add(p, n - 1));  // 長度和標頭不符
  size_t m = chunk(1, 500, 0, p);
  p[1] = 5;                            // 塊編號大於總數
  TEST_ASSERT_FALSE(a.add(p, m));
  m = chunk(1, 500, 0, p);
  p[0] = 0;
  TEST_ASSERT_FALSE(a.add(p, m));
  TEST_ASSERT_TRUE(a.add(p, chunk(1, 500, 0, p)));
}

void test_usb_header() {
  uint8_t h[kUsbFrameHeaderSize];
  writeUsbFrameHeader(reinterpret_cast<const uint8_t*>("123456789"), 9, h);
  const uint8_t expected[] = {0xA5, 0x5A, 9, 0, 0, 0, 0xB1, 0x29};
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected, h, 8);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_chunk_count);
  RUN_TEST(test_out_of_order_and_duplicates);
  RUN_TEST(test_missing_chunk_drops_only_that_frame);
  RUN_TEST(test_rejects_bad_packets);
  RUN_TEST(test_usb_header);
  return UNITY_END();
}
