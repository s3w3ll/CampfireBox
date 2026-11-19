#pragma once

#include <ArduinoJson.h>
#include <ESPAsyncWebServer.h>
#include <fading_ttt.h>

// The camp's tic-tac-toe table: two seats (X and O), everyone else watches.
// The ESP32 is the referee - phones only send what they WANT to do
// ("ttt.sit", "ttt.move", "ttt.again", "ttt.leave"); the table checks it
// against the rules and broadcasts the new state to every phone.
namespace ttt_table {

// `action` is the message type without the "ttt." prefix.
void handle(AsyncWebSocketClient* client, const char* action, JsonDocument& msg);

// A phone connected or disconnected: re-send state (seats show "away").
// `leavingClientId` is the client going away, or 0.
void onPresenceChanged(uint32_t leavingClientId);

// Who starts the next game - implemented in ttt_starter.cpp.
fttt::Mark chooseStarter(fttt::Mark lastStarter, fttt::Mark lastWinner);

}  // namespace ttt_table
