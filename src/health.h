#pragma once

#include <ESPAsyncWebServer.h>

// The box's own gauge: is it running out of memory or connections?
//
//   Serial log, every 30 s (and at once if things get worse):
//     [health] 1h12m OK | mem 182 KB free, largest block 96 KB (lowest 61 KB) ...
//   GET /api/health   the same numbers as JSON
//   /health.html      a page to watch them on a phone during a real evening
namespace health {

enum class Level : uint8_t { Ok, Tight, Danger };

struct Sample {
  uint32_t freeBytes;         // free memory right now
  uint32_t largestBlock;      // biggest single piece of free memory right now
  uint32_t lowestLargest;     // smallest largestBlock seen since boot (sampled 1/s)
  uint32_t lowestFree;        // least free memory ever (exact, kept by the chip)
  uint8_t phones;             // phones on the Wi-Fi
  uint8_t maxPhones;          // the hotspot's limit
  uint16_t pages;             // open Campfire pages (each holds a connection)
  uint16_t connectionLimit;   // TCP connections the network stack allows at once
  uint32_t biggestMessage;    // largest single message sent since boot
  uint32_t dropped;           // messages a phone couldn't take (queue full)
};

// How worried should we be? Written by you - see health_verdict.cpp.
Level verdict(const Sample& s);

void begin(AsyncWebServer& server);  // registers /api/health
void loop();                         // call from loop()

}  // namespace health
