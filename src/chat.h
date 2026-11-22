#pragma once

#include <ArduinoJson.h>
#include <ESPAsyncWebServer.h>

// Campfire chat: one shared room. The last 100 messages live in RAM and are
// saved to flash every 30 s (only if something changed), so a power-bank
// swap doesn't wipe the evening's conversation.
//
// Phone -> box:  {"t":"chat.send","text":"..."}   ("/roll 2d6" rolls dice)
// Box -> phone:  {"t":"chat.history","msgs":[...]}
//                {"t":"chat.msg","m":{id,ts,nick,text,sys}}
//                {"t":"chat.presence","names":[...]}
namespace chat {

void begin();  // after LittleFS is mounted: loads saved history
void loop();   // from loop(): saves to flash when due

// `action` is the message type without the "chat." prefix.
void handle(AsyncWebSocketClient* client, const char* action, JsonDocument& msg);

void sendHistory(AsyncWebSocketClient* client);
void onPresenceChanged(uint32_t leavingClientId);

// A grey centred line, e.g. "Sam joined the campfire". Safe from loop() too.
void postSystem(const String& text);

// The grown-ups' console: empty the chat, saved copy included, and clear it
// off every open chat page. Safe from any task.
void clear();

// Per-phone flood control - implemented in chat_flood.cpp.
struct FloodState {
  uint32_t lastMs = 0;   // millis() of the last allowed message
  uint8_t burst = 0;     // free for your policy to use
};
bool allowMessage(FloodState& state, uint32_t nowMs);

}  // namespace chat
