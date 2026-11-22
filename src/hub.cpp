#include "hub.h"

#include <atomic>
#include <map>
#include <mutex>
#include <vector>

#include "alerts.h"
#include "c4_table.h"
#include "camp_tools.h"
#include "camptime.h"
#include "canvas.h"
#include "chat.h"
#include "draw_guess.h"
#include "guests.h"
#include "hp_table.h"
#include "snl_table.h"
#include "ttt_table.h"

namespace {

AsyncWebSocket ws("/ws");

// Every page that said hello: client id -> its topics and phone IP.
// Written on the web task (hello / disconnect), read from loop() too.
struct Sub {
  uint16_t topics;
  uint32_t ip;
};
std::map<uint32_t, Sub> subscriptions;
std::mutex subsLock;

// Health counters. Sends happen on the web task AND in loop(), so atomics.
std::atomic<uint32_t> biggestSent{0};
std::atomic<uint32_t> dropped{0};

// Someone arrived or left: every view that shows "who's here" refreshes.
void presenceChanged(uint32_t leavingId) {
  ttt_table::onPresenceChanged(leavingId);
  chat::onPresenceChanged(leavingId);
  canvas::onPresenceChanged(leavingId);
  c4_table::onPresenceChanged(leavingId);
  alerts::onPresenceChanged(leavingId);
  camp_tools::onPresenceChanged(leavingId);
  draw_guess::onPresenceChanged(leavingId);
  snl_table::onPresenceChanged(leavingId);
  hp_table::onPresenceChanged(leavingId);
}

void handleHello(AsyncWebSocketClient* client, JsonDocument& msg) {
  camptime::setFromPhone(msg["now"] | 0.0);

  uint16_t topics = hub::TOPIC_ANY;
  for (JsonVariant v : msg["subs"].as<JsonArray>()) {
    const char* name = v | "";
    if (strcmp(name, "ttt") == 0) topics |= hub::TOPIC_TTT;
    if (strcmp(name, "chat") == 0) topics |= hub::TOPIC_CHAT;
    if (strcmp(name, "px") == 0) topics |= hub::TOPIC_PX;
    if (strcmp(name, "c4") == 0) topics |= hub::TOPIC_C4;
    if (strcmp(name, "alert") == 0) topics |= hub::TOPIC_ALERT;
    if (strcmp(name, "tools") == 0) topics |= hub::TOPIC_TOOLS;
    if (strcmp(name, "dg") == 0) topics |= hub::TOPIC_DG;
    if (strcmp(name, "snl") == 0) topics |= hub::TOPIC_SNL;
    if (strcmp(name, "hp") == 0) topics |= hub::TOPIC_HP;
  }
  {
    std::lock_guard<std::mutex> guard(subsLock);
    subscriptions[client->id()] = Sub{topics, static_cast<uint32_t>(client->remoteIP())};
  }

  if (topics & hub::TOPIC_CHAT) chat::sendHistory(client);
  if (topics & hub::TOPIC_PX) canvas::sendBoard(client);
  if (topics & hub::TOPIC_DG) draw_guess::sendStrokes(client);
  presenceChanged(0);  // also delivers the current game to a new game page
}

void handleMessage(AsyncWebSocketClient* client, const uint8_t* data, size_t len) {
  JsonDocument msg;
  if (deserializeJson(msg, data, len)) {
    hub::sendError(client, "Bad message");
    return;
  }
  if (!guests::find(client->remoteIP())) {
    hub::sendError(client, "Join the campfire first");
    return;
  }
  const char* type = msg["t"] | "";
  if (strcmp(type, "hello") == 0) return handleHello(client, msg);
  if (strncmp(type, "ttt.", 4) == 0) return ttt_table::handle(client, type + 4, msg);
  if (strncmp(type, "chat.", 5) == 0) return chat::handle(client, type + 5, msg);
  if (strncmp(type, "px.", 3) == 0) return canvas::handle(client, type + 3, msg);
  if (strncmp(type, "c4.", 3) == 0) return c4_table::handle(client, type + 3, msg);
  if (strncmp(type, "alert.", 6) == 0) return alerts::handle(client, type + 6, msg);
  if (strncmp(type, "tools.", 6) == 0) return camp_tools::handle(client, type + 6, msg);
  if (strncmp(type, "dg.", 3) == 0) return draw_guess::handle(client, type + 3, msg);
  if (strncmp(type, "snl.", 4) == 0) return snl_table::handle(client, type + 4, msg);
  if (strncmp(type, "hp.", 3) == 0) return hp_table::handle(client, type + 3, msg);
  hub::sendError(client, "Unknown message");
}

void onEvent(AsyncWebSocket*, AsyncWebSocketClient* client, AwsEventType type, void* arg,
             uint8_t* data, size_t len) {
  switch (type) {
    case WS_EVT_CONNECT:
      break;  // nothing to send until the page says hello
    case WS_EVT_DISCONNECT:
      {
        std::lock_guard<std::mutex> guard(subsLock);
        subscriptions.erase(client->id());
      }
      presenceChanged(client->id());
      break;
    case WS_EVT_DATA: {
      auto* info = static_cast<AwsFrameInfo*>(arg);
      // Our messages are small, so only accept complete single-frame text.
      if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT) {
        handleMessage(client, data, len);
      }
      break;
    }
    default:
      break;
  }
}

}  // namespace

namespace hub {

// No cleanupClients() in loop(): this library version already frees a client
// when it disconnects (AsyncWebSocket::_handleDisconnect), and calling it
// from loop() did harm twice over - its default cap of 8 clients kept
// closing the oldest page once 9+ were open, and a client it removed fired
// its disconnect event on the loop task instead of the web task.
void begin(AsyncWebServer& server) {
  ws.onEvent(onEvent);
  server.addHandler(&ws);
}

void send(AsyncWebSocketClient* client, const JsonDocument& doc) {
  String out;
  serializeJson(doc, out);
  noteSent(out.length(), client->text(out));
}

void sendError(AsyncWebSocketClient* client, const char* msg) {
  JsonDocument doc;
  doc["t"] = "error";
  doc["msg"] = msg;
  send(client, doc);
}

bool isConnected(IPAddress ip, uint32_t skipId) {
  const uint32_t want = static_cast<uint32_t>(ip);
  std::lock_guard<std::mutex> guard(subsLock);
  for (const auto& kv : subscriptions)
    if (kv.first != skipId && kv.second.ip == want) return true;
  return false;
}

void closePhone(IPAddress ip) {
  // Copy under our lock, close outside it: closing takes the library's lock,
  // and the library calls back into us (disconnect) while holding that.
  const uint32_t want = static_cast<uint32_t>(ip);
  std::vector<uint32_t> ids;
  {
    std::lock_guard<std::mutex> guard(subsLock);
    for (const auto& kv : subscriptions)
      if (kv.second.ip == want) ids.push_back(kv.first);
  }
  for (uint32_t id : ids) ws.close(id);
}

void send(uint32_t clientId, const JsonDocument& doc) {
  String out;
  serializeJson(doc, out);
  sendText(clientId, out);
}

void Outbox::flush() {
  for (const Item& m : items_) {
    if (m.clientId) sendText(m.clientId, m.text);
    else broadcast(m.topic, m.text, m.skipId);
  }
  items_.clear();
}

void forEachSubscriber(uint16_t topic, const std::function<void(uint32_t, uint32_t)>& fn,
                       uint32_t skipId) {
  // Copy under the lock, call outside it: fn may send, or take other locks.
  std::vector<std::pair<uint32_t, uint32_t>> targets;
  {
    std::lock_guard<std::mutex> guard(subsLock);
    for (const auto& kv : subscriptions) {
      if (kv.first == skipId) continue;
      if (topic != TOPIC_ANY && !(kv.second.topics & topic)) continue;
      targets.emplace_back(kv.first, kv.second.ip);
    }
  }
  for (const auto& t : targets) fn(t.first, t.second);
}

void sendText(uint32_t clientId, const String& text) {
  noteSent(text.length(), ws.text(clientId, text));
}

void broadcast(uint16_t topic, const String& text, uint32_t skipId) {
  forEachSubscriber(
      topic, [&](uint32_t id, uint32_t) { noteSent(text.length(), ws.text(id, text)); }, skipId);
}

void broadcast(uint16_t topic, const JsonDocument& doc, uint32_t skipId) {
  String out;
  serializeJson(doc, out);
  broadcast(topic, out, skipId);
}

void noteSent(size_t bytes, bool queued) {
  if (!queued) dropped.fetch_add(1, std::memory_order_relaxed);
  // Keep the maximum: retry if another task raised it in between.
  uint32_t seen = biggestSent.load(std::memory_order_relaxed);
  const uint32_t b = static_cast<uint32_t>(bytes);
  while (b > seen && !biggestSent.compare_exchange_weak(seen, b, std::memory_order_relaxed)) {
  }
}

size_t pageCount() {
  std::lock_guard<std::mutex> guard(subsLock);
  return subscriptions.size();
}

uint32_t biggestMessage() { return biggestSent.load(std::memory_order_relaxed); }
uint32_t droppedMessages() { return dropped.load(std::memory_order_relaxed); }

}  // namespace hub
