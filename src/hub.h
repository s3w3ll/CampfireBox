#pragma once

#include <ArduinoJson.h>
#include <ESPAsyncWebServer.h>

#include <functional>
#include <vector>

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

// Reply to the page that sent the message being handled (web task only:
// the client pointer is only valid inside the library's callback).
void send(AsyncWebSocketClient* client, const JsonDocument& doc);
void sendError(AsyncWebSocketClient* client, const char* msg);

// ---- Safe from ANY task, including loop() ----
// These work from the hub's own (locked) list of pages that said hello and
// send by client id, which the library looks up under its own lock.
//
// LOCKING RULE: never call a send while holding your own module's lock.
// Sending takes the library's client lock, and the library calls back into
// us (a page closing -> onPresenceChanged) while holding that same lock - so
// "my lock, then send" on one task plus "library lock, then my lock" on the
// other is a deadlock. Build messages under your lock into an Outbox, then
// flush() it after unlocking.

// Does this phone have at least one page open (that said hello)?
bool isConnected(IPAddress ip, uint32_t skipId = 0);

// Close every page this phone has open (the grown-ups' console sending it
// away). Web task only: it closes clients through the library directly.
void closePhone(IPAddress ip);

// fn(clientId, phoneIp) for each page subscribed to `topic` (every page
// that said hello for TOPIC_ANY). fn runs with no hub lock held.
void forEachSubscriber(uint16_t topic, const std::function<void(uint32_t id, uint32_t ip)>& fn,
                       uint32_t skipId = 0);
void sendText(uint32_t clientId, const String& text);
void send(uint32_t clientId, const JsonDocument& doc);
void broadcast(uint16_t topic, const String& text, uint32_t skipId = 0);
void broadcast(uint16_t topic, const JsonDocument& doc, uint32_t skipId = 0);

// Messages built while holding a module's own lock, sent after releasing it
// (see LOCKING RULE). Keeps their order. Not thread-safe by itself: guard it
// with the module's lock, and swap() it out before flushing.
class Outbox {
 public:
  void to(uint32_t clientId, const String& text) { items_.push_back({clientId, TOPIC_ANY, 0, text}); }
  void all(uint16_t topic, const String& text, uint32_t skipId = 0) {
    items_.push_back({0, topic, skipId, text});
  }
  void swap(Outbox& other) { items_.swap(other.items_); }
  void flush();  // sends everything, then empties; call with no locks held

 private:
  struct Item {
    uint32_t clientId;  // 0 = broadcast to `topic`
    uint16_t topic;
    uint32_t skipId;
    String text;
  };
  std::vector<Item> items_;
};

// ---- Health numbers (safe from any task) ----
// Every send above records itself. Code that calls client.text() directly
// should report with noteSent(bytes, whatText()Returned).
void noteSent(size_t bytes, bool queued);
size_t pageCount();          // pages that said hello and are still open
uint32_t biggestMessage();   // largest single message sent since boot, bytes
uint32_t droppedMessages();  // sends refused because a phone had too many queued

}  // namespace hub
