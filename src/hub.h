#pragma once

#include <ArduinoJson.h>
#include <ESPAsyncWebServer.h>

#include <functional>

// The one WebSocket (/ws) every page talks over. Messages are JSON with a
// "t" field; the prefix routes them ("ttt.move" -> tic-tac-toe table,
// "chat.send" -> chat).
//
// A page's first message is a hello naming the topics it wants:
//   {"t":"hello","subs":["chat"],"now":<phone's Date.now()>}
// so the chat page doesn't get tic-tac-toe updates and vice versa. Every
// page that said hello also gets "alert" messages (shout-outs, rings).
namespace hub {

enum Topic : uint16_t {
  TOPIC_ANY = 0,
  TOPIC_TTT = 1 << 0,
  TOPIC_CHAT = 1 << 1,
  TOPIC_PX = 1 << 2,
  TOPIC_C4 = 1 << 3,
  TOPIC_ALERT = 1 << 4,  // the shout-out page (people list)
  TOPIC_TOOLS = 1 << 5,  // timers & polls
  TOPIC_DG = 1 << 6,     // draw & guess
  TOPIC_SNL = 1 << 7,    // snakes & ladders
  TOPIC_HP = 1 << 8,     // hot potato
};

void begin(AsyncWebServer& server);  // register before the captive catch-all
void loop();                          // call from loop(): frees dead clients

void send(AsyncWebSocketClient* client, const JsonDocument& doc);
void sendError(AsyncWebSocketClient* client, const char* msg);

// Calls fn for every connected client subscribed to `topic` (any client
// for TOPIC_ANY), except the one with id `skipId` (used while a client is
// disconnecting). Client ids start at 1.
// Web-server callbacks only - it walks the library's client list.
void forEachClient(const std::function<void(AsyncWebSocketClient&)>& fn, uint32_t skipId = 0,
                   uint16_t topic = TOPIC_ANY);

// Does this phone have at least one live page open?
bool isConnected(IPAddress ip, uint32_t skipId = 0);

// ---- Safe from ANY task, including loop() ----
// These work from the hub's own (locked) list of pages that said hello and
// send by client id, which the library looks up under its own lock. Timers
// and game clocks that fire in loop() must use these, not forEachClient.

// fn(clientId, phoneIp) for each page subscribed to `topic` (every page
// that said hello for TOPIC_ANY). fn runs with no hub lock held.
void forEachSubscriber(uint16_t topic, const std::function<void(uint32_t id, uint32_t ip)>& fn,
                       uint32_t skipId = 0);
void sendText(uint32_t clientId, const String& text);
void broadcast(uint16_t topic, const String& text, uint32_t skipId = 0);
void broadcast(uint16_t topic, const JsonDocument& doc, uint32_t skipId = 0);

// ---- Health numbers (safe from any task) ----
// Every send above records itself. Code that calls client.text() directly
// should report with noteSent(bytes, whatText()Returned).
void noteSent(size_t bytes, bool queued);
size_t pageCount();          // pages that said hello and are still open
uint32_t biggestMessage();   // largest single message sent since boot, bytes
uint32_t droppedMessages();  // sends refused because a phone had too many queued

}  // namespace hub
