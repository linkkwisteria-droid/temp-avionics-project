#include "wifi_files.h"

#include <Arduino.h>
#include <SD.h>
#include <WebServer.h>
#include <WiFi.h>
#include <errno.h>
#include <lwip/sockets.h>
#include <string.h>

#include "flight_log.h"
#include "flight_log_name.h"
#include "wifi_page.h"

#if __has_include("wifi_secrets.h")
#include "wifi_secrets.h"
#endif

namespace wifi_files {

#ifdef WIFI_AP_SSID

namespace {

const uint32_t kIdleOffMs = 10UL * 60 * 1000;  // 忘記關時自動關閉，省電也避免干擾
const uint32_t kStallMs = 15000;
const int kMaxClients = 2;

WebServer server(80);
bool on = false;
bool routesReady = false;
uint32_t activeMs = 0;

// 正在下載的檔案。每次 loop() 只送一小塊：一次送完整個檔案會讓主程式停住好幾十秒。
NetworkClient receiver;
File source;
size_t remaining = 0;
uint8_t block[4096];
size_t blockLength = 0, blockSent = 0;
uint32_t progressMs = 0;

void endDownload() {
  source.close();
  receiver.stop();
  remaining = blockLength = blockSent = 0;
}

bool downloading() { return static_cast<bool>(source); }

String requestedPath() {
  const String name = server.arg("name");
  return avionics::isFlightLogName(name.c_str()) ? "/" + name : String();
}

void handleList() {
  activeMs = millis();
  flight_log::flush();  // 讓正在記錄的檔案也顯示最新大小
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", "");
  char item[96];
  snprintf(item, sizeof(item), "{\"card\":%s,\"logging\":%s,\"card_mb\":%lu,\"files\":[",
           flight_log::mounted() ? "true" : "false", flight_log::working() ? "true" : "false",
           flight_log::mounted() ? static_cast<unsigned long>(SD.cardSize() >> 20) : 0UL);
  server.sendContent(item);
  bool first = true;
  File root = flight_log::mounted() ? SD.open("/") : File();
  while (root) {
    File entry = root.openNextFile();
    if (!entry) break;
    if (!avionics::isFlightLogName(entry.name())) continue;
    snprintf(item, sizeof(item), "%s{\"name\":\"%s\",\"size\":%lu,\"current\":%s}", first ? "" : ",",
             entry.name(), static_cast<unsigned long>(entry.size()),
             strcmp(entry.name(), flight_log::currentName()) == 0 ? "true" : "false");
    server.sendContent(item);
    first = false;
  }
  server.sendContent("]}");
  server.sendContent("");
}

void handleDownload() {
  activeMs = millis();
  const String path = requestedPath();
  if (path.isEmpty()) return server.send(400, "text/plain", "bad name");
  if (downloading()) return server.send(503, "text/plain", "another download is running");
  flight_log::flush();
  source = SD.open(path, FILE_READ);
  if (!source) return server.send(404, "text/plain", "not found");
  remaining = source.size();  // 之後新寫入的部分不送，長度才會和標頭一致
  receiver = server.client();
  char header[220];
  const int n = snprintf(header, sizeof(header),
                         "HTTP/1.1 200 OK\r\nContent-Type: text/csv\r\nContent-Length: %lu\r\n"
                         "Content-Disposition: attachment; filename=%s\r\n"
                         "Cache-Control: no-store\r\nConnection: close\r\n\r\n",
                         static_cast<unsigned long>(remaining), path.c_str() + 1);
  receiver.write(reinterpret_cast<const uint8_t*>(header), n);
  progressMs = millis();
}

void handleDelete() {
  activeMs = millis();
  // 其他網站的頁面不能加這個標頭，避免有人用連結騙你刪檔。
  if (server.header("X-Avionics") != "delete") return server.send(403, "text/plain", "forbidden");
  const String path = requestedPath();
  if (path.isEmpty()) return server.send(400, "text/plain", "bad name");
  if (downloading() || path.substring(1) == flight_log::currentName()) {
    return server.send(409, "text/plain", "file in use");
  }
  if (!SD.remove(path)) return server.send(500, "text/plain", "delete failed");
  Serial.printf("# deleted %s\n", path.c_str());
  server.send(200, "text/plain", "ok");
}

void continueDownload(uint32_t now) {
  if (!downloading()) return;
  if (blockSent == blockLength) {
    if (remaining == 0) return endDownload();
    blockLength = source.read(block, remaining < sizeof(block) ? remaining : sizeof(block));
    blockSent = 0;
    if (blockLength == 0 || blockLength > sizeof(block)) {
      blockLength = 0;
      return endDownload();  // 讀卡失敗：長度不足，瀏覽器會顯示下載失敗
    }
    remaining -= blockLength;
  }
  // MSG_DONTWAIT：對方來不及收就下次再送，不在這裡等。
  const int sent = send(receiver.fd(), block + blockSent, blockLength - blockSent, MSG_DONTWAIT);
  if (sent > 0) {
    blockSent += sent;
    progressMs = activeMs = now;
  } else if ((sent < 0 && errno != EAGAIN && errno != EWOULDBLOCK) || now - progressMs > kStallMs) {
    endDownload();
  }
}

}  // namespace

bool start(uint32_t nowMs) {
  activeMs = nowMs;
  if (on) return true;
  // 範例密碼大家都看得到，不能用。少於 8 個字時 softAP 也會拒絕。
  if (strcmp(WIFI_AP_PASSWORD, "change-me") == 0 || strlen(WIFI_AP_PASSWORD) < 8) return false;
  WiFi.persistent(false);
  if (!WiFi.mode(WIFI_AP) || !WiFi.softAP(WIFI_AP_SSID, WIFI_AP_PASSWORD, 6, 0, kMaxClients)) {
    WiFi.mode(WIFI_OFF);
    return false;
  }
  if (!routesReady) {
    routesReady = true;
    server.on("/", HTTP_GET, [] { server.send_P(200, "text/html; charset=utf-8", kFilesPage); });
    server.on("/api/files", HTTP_GET, handleList);
    server.on("/download", HTTP_GET, handleDownload);
    server.on("/delete", HTTP_POST, handleDelete);
    static const char* headers[] = {"X-Avionics"};
    server.collectHeaders(headers, 1);
  }
  server.enableDelay(false);  // 沒有連線時不要每次多等 1 ms
  server.begin();
  on = true;
  Serial.printf("# wifi on: http://%s/\n", WiFi.softAPIP().toString().c_str());
  return true;
}

void stop() {
  if (!on) return;
  on = false;
  endDownload();
  server.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  Serial.println("# wifi off");
}

bool active() { return on; }

void service(uint32_t nowMs, bool allowed) {
  if (!on) return;
  if (!allowed || (!downloading() && nowMs - activeMs >= kIdleOffMs)) return stop();
  server.handleClient();
  continueDownload(nowMs);
}

#else

bool start(uint32_t) {
  Serial.println("# wifi disabled: see firmware/flight/include/wifi_secrets.example.h");
  return false;
}
void stop() {}
bool active() { return false; }
void service(uint32_t, bool) {}

#endif

}  // namespace wifi_files
