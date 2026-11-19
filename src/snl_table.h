#pragma once

#include <ArduinoJson.h>
#include <ESPAsyncWebServer.h>

// Snakes & ladders for up to 6 players.
//
// Every player belongs to a DEVICE (phone IP). A phone usually adds one
// player (its owner), but a shared tablet on the picnic table can add
// several - "Mia", "Leo", "Grandad" - and they all roll from that screen.
// Any mix works, and anyone else can open the page to watch.
//
// Phone -> box:  snl.add {name}  (empty = your camp name)   snl.remove {pid}
//                snl.start | snl.roll | snl.again | snl.reset
// Box -> phone:  snl.state (per device)    snl.move {pid, roll, from, landed, to, kind, ...}
namespace snl_table {

void handle(AsyncWebSocketClient* client, const char* action, JsonDocument& msg);
void onPresenceChanged(uint32_t leavingClientId);

// What happens when a roll would go past 100 - implemented in snl_overshoot.cpp.
int overshoot(int pos, int roll);

}  // namespace snl_table
