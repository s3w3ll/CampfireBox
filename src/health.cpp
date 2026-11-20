#include "health.h"

#include <ArduinoJson.h>
#include <WiFi.h>
#include <esp_heap_caps.h>
#include <esp_timer.h>
#include <sdkconfig.h>

#include "config.h"
#include "hub.h"

namespace {

constexpr uint32_t kSampleEveryMs = 1000;
constexpr uint32_t kLogEveryMs = 30000;

// lwIP's limit on simultaneous TCP connections (16 in the Arduino build).
// Every open page holds one; loading a page briefly needs more.
#ifdef CONFIG_LWIP_MAX_ACTIVE_TCP
constexpr uint16_t kConnectionLimit = CONFIG_LWIP_MAX_ACTIVE_TCP;
#else
constexpr uint16_t kConnectionLimit = 16;
#endif

// Written in loop() only; read by the web task (single 32-bit words).
volatile uint32_t lowestLargest = UINT32_MAX;
volatile uint8_t peakPhones = 0;
volatile uint16_t peakPages = 0;

uint32_t lastSampleMs = 0;
uint32_t lastLogMs = 0;
health::Level loggedLevel = health::Level::Ok;  // the level in the last [health] line

health::Sample take() {
  health::Sample s;
  s.freeBytes = heap_caps_get_free_size(MALLOC_CAP_8BIT);
  s.largestBlock = heap_caps_get_largest_free_block(MALLOC_CAP_8BIT);
  s.lowestLargest = lowestLargest == UINT32_MAX ? s.largestBlock : lowestLargest;
  s.lowestFree = heap_caps_get_minimum_free_size(MALLOC_CAP_8BIT);
  s.phones = WiFi.softAPgetStationNum();
  s.maxPhones = cfg::MAX_GUESTS;
  s.pages = static_cast<uint16_t>(hub::pageCount());
  s.connectionLimit = kConnectionLimit;
  s.biggestMessage = hub::biggestMessage();
  s.dropped = hub::droppedMessages();
  return s;
}

const char* levelName(health::Level l) {
  return l == health::Level::Danger ? "DANGER" : l == health::Level::Tight ? "TIGHT" : "OK";
}

String uptime() {
  const uint32_t mins = static_cast<uint32_t>(esp_timer_get_time() / 60000000ULL);
  return mins >= 60 ? String(mins / 60) + "h" + String(mins % 60) + "m" : String(mins) + "m";
}

void log(const health::Sample& s, health::Level level) {
  Serial.printf(
      "[health] %s %s | mem %u KB free, largest block %u KB (lowest %u KB), lowest free %u KB"
      " | phones %u/%u (peak %u), pages %u/%u conns (peak %u) | biggest msg %.1f KB, dropped %u\n",
      uptime().c_str(), levelName(level), s.freeBytes / 1024, s.largestBlock / 1024,
      s.lowestLargest / 1024, s.lowestFree / 1024, s.phones, s.maxPhones, peakPhones, s.pages,
      s.connectionLimit, peakPages, s.biggestMessage / 1024.0f, s.dropped);
}

}  // namespace

namespace health {

void begin(AsyncWebServer& server) {
  server.on("/api/health", HTTP_GET, [](AsyncWebServerRequest* req) {
    const Sample s = take();
    JsonDocument doc;
    doc["level"] = levelName(verdict(s));
    doc["uptimeMs"] = static_cast<uint64_t>(esp_timer_get_time() / 1000);
    doc["freeBytes"] = s.freeBytes;
    doc["totalBytes"] = heap_caps_get_total_size(MALLOC_CAP_8BIT);
    doc["largestBlock"] = s.largestBlock;
    doc["lowestLargest"] = s.lowestLargest;
    doc["lowestFree"] = s.lowestFree;
    doc["phones"] = s.phones;
    doc["maxPhones"] = s.maxPhones;
    doc["peakPhones"] = peakPhones;
    doc["pages"] = s.pages;
    doc["peakPages"] = peakPages;
    doc["connectionLimit"] = s.connectionLimit;
    doc["biggestMessage"] = s.biggestMessage;
    doc["dropped"] = s.dropped;
    doc["psramBytes"] = ESP.getPsramSize();
    String body;
    serializeJson(doc, body);
    AsyncWebServerResponse* res = req->beginResponse(200, "application/json", body);
    res->addHeader("Cache-Control", "no-store");
    req->send(res);
  });
}

void loop() {
  const uint32_t now = millis();
  if (now - lastSampleMs < kSampleEveryMs) return;
  lastSampleMs = now;

  const Sample s = take();
  if (s.largestBlock < lowestLargest) lowestLargest = s.largestBlock;
  if (s.phones > peakPhones) peakPhones = s.phones;
  if (s.pages > peakPages) peakPages = s.pages;

  // Log on schedule, or straight away when it's worse than the last line
  // said. Comparing with the last *logged* level (not last second's) means
  // a value flapping across a threshold prints once, not every flip.
  const Level level = verdict(s);
  const bool worse = static_cast<uint8_t>(level) > static_cast<uint8_t>(loggedLevel);
  if (worse || lastLogMs == 0 || now - lastLogMs >= kLogEveryMs) {
    log(s, level);
    lastLogMs = now ? now : 1;
    loggedLevel = level;
  }
}

}  // namespace health
