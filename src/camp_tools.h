#pragma once

#include <ArduinoJson.h>
#include <ESPAsyncWebServer.h>

// Timers & polls - shared by everyone on the "tools" page.
//
// Phone -> box:
//   {"t":"tools.timer.add","label":"Marshmallows","secs":180}
//   {"t":"tools.timer.extend","id":3,"secs":60}   {"t":"tools.timer.cancel","id":3}
//   {"t":"tools.poll.add","q":"Dinner?","options":["Chili","Pasta"]}
//   {"t":"tools.poll.vote","id":2,"choice":1}      (vote again to change it)
//   {"t":"tools.poll.close","id":2}                {"t":"tools.poll.remove","id":2}
// Box -> phone:
//   {"t":"tools.state","timers":[...],"polls":[...]}
//
// When a timer runs out every open Campfire page pops up an alert (alerts.h).
// Nothing here is saved to flash: timers and polls are for tonight.
namespace camp_tools {

void loop();  // from loop(): finishes timers, auto-closes polls
void handle(AsyncWebSocketClient* client, const char* action, JsonDocument& msg);
void onPresenceChanged(uint32_t leavingClientId);

// What the auto-close rule gets to look at - see poll_close.cpp.
struct PollFacts {
  int votes;          // phones that have voted
  int peopleHere;     // phones with any Campfire page open right now
  int options;        // number of answers
  int leaderVotes;    // votes for the most popular answer
  int runnerUpVotes;  // votes for the second most popular answer
  uint32_t openForMs; // how long the poll has been open
};
// Should this open poll close by itself now? Implemented in poll_close.cpp.
bool pollShouldClose(const PollFacts& facts);

}  // namespace camp_tools
