#pragma once

#include <ArduinoJson.h>
#include <ESPAsyncWebServer.h>

// Shout-outs and "find my phone".
//
// Phone -> box:  {"t":"alert.shout","text":"Dinner's ready!"}  everyone else
//                {"t":"alert.ring","nick":"Sam"}               just Sam's phone
// Box -> phone:  {"t":"alert","kind":"shout"|"ring"|"timer","from":..,"text":..}
//                {"t":"alert.sent","n":<pages reached>}         to the sender
//                {"t":"alert.people","names":[...]}             shout-out page
//
// Every Campfire page (camp.js) shows "alert" messages as a pop-up with a
// beep and, on Android, a buzz. A phone only hears it while it has a
// Campfire page open - a locked phone's browser is usually asleep.
namespace alerts {

void handle(AsyncWebSocketClient* client, const char* action, JsonDocument& msg);
void onPresenceChanged(uint32_t leavingClientId);

// Pop-up on every open page. Safe from loop() (used by timers).
void announce(const char* kind, const String& from, const String& text);

}  // namespace alerts
