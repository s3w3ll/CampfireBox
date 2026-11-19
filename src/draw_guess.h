#pragma once

#include <ArduinoJson.h>
#include <ESPAsyncWebServer.h>

// Draw & guess. Everyone on the page plays; each takes one turn to draw a
// secret word while the others race to guess it.
//
// A turn: Choosing (drawer picks 1 of 3 words, 15 s) -> Drawing (80 s,
// letters revealed as hints at half and three-quarter time) -> Reveal (6 s).
// After everyone has drawn once: Results, then anyone can start again.
//
// Phone -> box:  dg.start | dg.pick {i} | dg.guess {text}
//                dg.line {c,w,p:[x0,y0,x1,y1,...]} (0..1000) | dg.clear   (drawer)
// Box -> phone:  dg.state (per phone) | dg.line | dg.clear | dg.strokes (catch-up)
//                dg.feed {kind:"guess"|"close"|"correct"|"info", nick, text, pts}
namespace draw_guess {

void loop();  // from loop(): turn clock and hints
void handle(AsyncWebSocketClient* client, const char* action, JsonDocument& msg);
void onPresenceChanged(uint32_t leavingClientId);
void sendStrokes(AsyncWebSocketClient* client);  // the drawing so far, for late arrivals

// Scoring - implemented in dg_scoring.cpp.
// order:    0 for the first correct guess this turn, 1 for the second...
// guessers: how many people could guess this turn (everyone but the drawer)
// msLeft:   time left on the clock when they got it, out of roundMs
int guesserPoints(int order, int guessers, uint32_t msLeft, uint32_t roundMs);
// correct:  how many guessed it by the end of the turn
int drawerPoints(int correct, int guessers);

}  // namespace draw_guess
