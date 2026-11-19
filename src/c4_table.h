#pragma once

#include <ArduinoJson.h>
#include <ESPAsyncWebServer.h>
#include <connect_four.h>

// The camp's Connect-4 table: two seats (red and yellow), everyone else
// watches. Same shape as the tic-tac-toe table - phones send what they want
// ("c4.sit", "c4.drop", "c4.again", "c4.leave"), the ESP32 referees and
// broadcasts the new state to every phone on the Connect-4 page.
namespace c4_table {

// `action` is the message type without the "c4." prefix.
void handle(AsyncWebSocketClient* client, const char* action, JsonDocument& msg);

// A phone connected or disconnected: re-send state (seats show "away").
void onPresenceChanged(uint32_t leavingClientId);

// The camp's house rule - implemented in c4_house_rule.cpp. May the player
// whose turn it is drop into `column` right now? Only asked about columns
// that aren't full.
bool moveAllowed(const c4::Game& game, int column);

}  // namespace c4_table
