#pragma once

#include <ArduinoJson.h>
#include <ESPAsyncWebServer.h>

// The camp pixel board: everyone paints on one shared 32x32 picture.
//
// Phone -> box:  {"t":"px.set","i":<0-1023>,"c":<0-15>}
//                {"t":"px.undo"}                 (take back your last pixel, recharges you)
//                {"t":"px.replay"}               (ask for the time-lapse)
//                {"t":"px.vote","on":true|false} (vote to wipe the board)
// Box -> phone:  {"t":"px.board","pixels":"<1024 hex digits>","cooldown":ms,"wait":ms,"undo":i}
//                {"t":"px.set","i":..,"c":..,"by":"Sam"[,"undo":true]}
//                {"t":"px.wait","ms":..,"undo":i} (your cooldown; i = pixel you can undo, or -1)
//                {"t":"px.replay","base":"<hex>","log":"<hex>"}
//                {"t":"px.votes","votes":n,"viewers":n,"mine":bool}
namespace canvas {

void begin();  // after LittleFS is mounted: loads the saved board
void loop();   // from loop(): saves to flash when due

void handle(AsyncWebSocketClient* client, const char* action, JsonDocument& msg);
void sendBoard(AsyncWebSocketClient* client);
void onPresenceChanged(uint32_t leavingClientId);

// The grown-ups' console: wipe the board (and its time-lapse) without a vote.
// Web task only, like painting.
void wipeByGrownUp();

// Does the wipe vote pass? Implemented in canvas_wipe.cpp.
// `votes` = phones with the board open that voted to wipe,
// `viewers` = phones with the board open (always >= votes, >= 1).
bool wipeVotePasses(int votes, int viewers);

}  // namespace canvas
