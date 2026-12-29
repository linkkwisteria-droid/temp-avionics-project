// 錄影酬載：一通電就開始錄影到自己的 microSD，可選擇用 WiFi 傳預覽畫面到地面。
//
// 錄影優先：傳送在另一個工作執行，WiFi 斷線或變慢時只會少傳幾張，不會少錄。
// 影片是連續的 JPEG（.mjpeg），每張各自完整，突然斷電也只會壞掉最後一小段。
#include <Arduino.h>
#include <SD.h>
#include <SPI.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <esp_camera.h>

#include "camera_pins.h"
#include "payload_link.h"
#include "video_link.h"

#if __has_include("camera_wifi.h")
#include "camera_wifi.h"
#endif

using namespace avionics;

namespace {

const uint32_t kFlushPeriodMs = 1000;
const uint32_t kSegmentMs = 5UL * 60UL * 1000UL;  // 每 5 分鐘換檔，檔案壞掉時損失較少
const uint32_t kPreviewPeriodMs = 200;            // 預覽最多每秒 5 張；錄影不受影響
const size_t kPreviewCapacity = 120000;
const uint16_t kVideoPort = 5600;

bool cameraReady = false;
bool cardReady = false;
File video;
File timing;  // 每張的時間，之後才能和飛行紀錄對齊
int session = 0;
int segment = 0;
uint32_t segmentStartMs = 0;
uint32_t lastFlushMs = 0;
uint32_t frameCount = 0;

LineReader avionicsReader;
AvionicsStatus avionicsStatus = {};
uint32_t avionicsSeenMs = 0;
bool avionicsSeen = false;

uint8_t* previewBuffer = nullptr;
volatile size_t previewSize = 0;  // 0 = 傳送工作有空，可以放下一張
TaskHandle_t previewHandle = nullptr;

bool beginCamera() {
  camera_config_t c = {};
  c.ledc_channel = LEDC_CHANNEL_0;
  c.ledc_timer = LEDC_TIMER_0;
  c.pin_d0 = 15;
  c.pin_d1 = 17;
  c.pin_d2 = 18;
  c.pin_d3 = 16;
  c.pin_d4 = 14;
  c.pin_d5 = 12;
  c.pin_d6 = 11;
  c.pin_d7 = 48;
  c.pin_xclk = 10;
  c.pin_pclk = 13;
  c.pin_vsync = 38;
  c.pin_href = 47;
  c.pin_sccb_sda = 40;
  c.pin_sccb_scl = 39;
  c.pin_pwdn = -1;
  c.pin_reset = -1;
  c.xclk_freq_hz = 20000000;
  c.frame_size = FRAMESIZE_VGA;
  c.pixel_format = PIXFORMAT_JPEG;
  c.grab_mode = CAMERA_GRAB_LATEST;
  c.fb_location = CAMERA_FB_IN_PSRAM;
  c.jpeg_quality = 12;  // 數字越小畫質越好、檔案越大
  c.fb_count = 3;       // 寫卡片偶爾會停頓，多留幾張緩衝
  return esp_camera_init(&c) == ESP_OK;
}

bool openSegment(uint32_t now) {
  if (video) video.close();
  if (timing) timing.close();
  char name[32];
  snprintf(name, sizeof(name), "/VID%04d_%03d.MJPEG", session, segment);
  video = SD.open(name, FILE_WRITE);
  snprintf(name, sizeof(name), "/VID%04d_%03d.CSV", session, segment);
  timing = SD.open(name, FILE_WRITE);
  if (!video || !timing) return false;
  timing.println("frame,time_ms,bytes,flight_state,flight_ms");
  ++segment;
  segmentStartMs = now;
  return true;
}

bool beginCard() {
  SPI.begin(pins::kSdSck, pins::kSdMiso, pins::kSdMosi, pins::kSdCs);
  if (!SD.begin(pins::kSdCs, SPI, 20000000)) return false;
  // 找沒用過的編號，絕不覆蓋舊影片。
  char name[32];
  for (session = 1; session < 10000; ++session) {
    snprintf(name, sizeof(name), "/VID%04d_000.MJPEG", session);
    if (!SD.exists(name)) return openSegment(millis());
  }
  return false;
}

void record(const camera_fb_t* fb, uint32_t now) {
  if (!cardReady) return;
  if (now - segmentStartMs >= kSegmentMs && !openSegment(now)) {
    cardReady = false;
    return;
  }
  if (video.write(fb->buf, fb->len) != fb->len) {
    cardReady = false;  // 卡片拔掉或寫滿；狀態燈會改成快閃
    Serial.println("# card write failed");
    return;
  }
  // 換算成航電的時間，影片就能和飛行紀錄對齊。還沒收到航電資料時留空。
  char flight[32] = ",";
  if (avionicsSeen) {
    snprintf(flight, sizeof(flight), "%s,%lu", flightStateName(avionicsStatus.state),
             static_cast<unsigned long>(avionicsStatus.timeMs + (now - avionicsSeenMs)));
  }
  timing.printf("%lu,%lu,%u,%s\n", static_cast<unsigned long>(frameCount),
                static_cast<unsigned long>(now), static_cast<unsigned>(fb->len), flight);
  if (now - lastFlushMs >= kFlushPeriodMs) {
    lastFlushMs = now;
    video.flush();
    timing.flush();
  }
}

#ifdef CAMERA_WIFI_SSID
void previewTask(void*) {
  static uint8_t packet[kVideoPacketMax];
  WiFiUDP udp;
  uint16_t id = 0;
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    const size_t size = previewSize;
    if (WiFi.status() == WL_CONNECTED) {
      const uint8_t count = videoChunkCount(size);
      for (uint8_t i = 0; i < count; ++i) {
        const size_t n = writeVideoChunk(id, previewBuffer, size, i, packet);
        udp.beginPacket(WiFi.gatewayIP(), kVideoPort);
        udp.write(packet, n);
        udp.endPacket();
        vTaskDelay(1);  // 分散送出，避免塞滿 WiFi 緩衝區而整批被丟掉
      }
      ++id;
    }
    previewSize = 0;
  }
}
#endif

void beginPreview() {
#ifdef CAMERA_WIFI_SSID
  previewBuffer = static_cast<uint8_t*>(ps_malloc(kPreviewCapacity));
  if (previewBuffer == nullptr) return;
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(CAMERA_WIFI_SSID, CAMERA_WIFI_PASSWORD);
  xTaskCreatePinnedToCore(previewTask, "preview", 4096, nullptr, 1, &previewHandle, 0);
#else
  Serial.println("# wifi disabled: recording only");
#endif
}

void offerPreview(const camera_fb_t* fb, uint32_t now) {
  static uint32_t last = 0;
  if (previewHandle == nullptr || previewSize != 0 || fb->len > kPreviewCapacity) return;
  if (now - last < kPreviewPeriodMs) return;
  last = now;
  memcpy(previewBuffer, fb->buf, fb->len);
  previewSize = fb->len;
  xTaskNotifyGive(previewHandle);
}

void serviceAvionics(uint32_t now) {
  while (Serial1.available() > 0) {
    if (!avionicsReader.push(static_cast<char>(Serial1.read()))) continue;
    int quality = 0;
    if (parseAvionicsStatus(avionicsReader.line(), &avionicsStatus)) {
      avionicsSeenMs = now;
      avionicsSeen = true;
    } else if (cameraReady && parseSetQuality(avionicsReader.line(), &quality)) {
      sensor_t* sensor = esp_camera_sensor_get();
      if (sensor != nullptr) sensor->set_quality(sensor, quality);
    }
  }
}

void report(uint32_t now) {
  static uint32_t last = 0;
  static uint32_t lastFrames = 0;
  if (now - last < 5000) return;
  char line[48];
  snprintf(line, sizeof(line), "CAM,%s,%.1f,%lu", cameraReady && cardReady ? "REC" : "NO_CARD",
           (frameCount - lastFrames) * 1000.0 / (now - last),
           static_cast<unsigned long>(analogReadMilliVolts(pins::kBatterySense) * 2));
  Serial.println(line);
  Serial1.println(line);
  last = now;
  lastFrames = frameCount;
}

}  // namespace

void setup() {
  digitalWrite(pins::kStatusLed, LOW);
  pinMode(pins::kStatusLed, OUTPUT);
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);
  Serial1.begin(115200, SERIAL_8N1, pins::kAvionicsRx, pins::kAvionicsTx);
  cameraReady = beginCamera();
  if (!cameraReady) Serial.println("# camera init failed");
  cardReady = beginCard();
  if (!cardReady) Serial.println("# microSD failed: not recording");
  if (cameraReady) beginPreview();
}

void loop() {
  if (cameraReady) {
    camera_fb_t* fb = esp_camera_fb_get();
    if (fb != nullptr) {
      const uint32_t now = millis();
      record(fb, now);
      offerPreview(fb, now);
      esp_camera_fb_return(fb);
      ++frameCount;
    }
  } else {
    delay(10);
  }
  const uint32_t now = millis();
  serviceAvionics(now);
  report(now);
  // 慢閃 = 正在錄影；快閃 = 有問題，不要發射。
  const uint32_t period = cameraReady && cardReady ? 1000 : 200;
  digitalWrite(pins::kStatusLed, (now % period) < 50 ? HIGH : LOW);
}
