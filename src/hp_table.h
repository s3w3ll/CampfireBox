#pragma once

#include <ArduinoJson.h>
#include <ESPAsyncWebServer.h>

// Hot potato. Everyone on the page plays. The holder taps a name to pass the
// potato; when the hidden fuse runs out, the holder is burned and out. Rounds
// continue until one player is left.
//
// Phone -> box:  hp.start | hp.pass {to: player number}
// Box -> phone:  hp.state (per phone):
//   {phase: "lobby"|"live"|"boom"|"over", round, heat 0-3, holder, you,
//    burned, winner, note, canStart,
//    players: [{id, nick, alive, here, you}]}   (id -1 = watching, not playing)
// The fuse length never leaves the box - only the heat level does.
namespace hp_table {

void loop();  // from loop(): the fuse clock
void handle(AsyncWebSocketClient* client, const char* action, JsonDocument& msg);
void onPresenceChanged(uint32_t leavingClientId);

// How long this round's fuse burns, in ms - implemented in hp_fuse.cpp.
// playersLeft: players still in (2 or more), round: 1 for the first round.
uint32_t fuseMs(int playersLeft, int round);

}  // namespace hp_table
