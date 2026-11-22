#include "chat.h"

#include <LittleFS.h>
#include <chat_text.h>
#include <esp_random.h>

#include <algorithm>
#include <deque>
#include <map>
#include <mutex>
#include <string>
#include <vector>

#include "camptime.h"
#include "guests.h"
#include "hub.h"

namespace {

constexpr size_t kHistory = 100;
constexpr size_t kMaxBytes = 300;
constexpr uint32_t kSaveEveryMs = 30000;
constexpr const char* kFile = "/chat.json";

struct Message {
  uint32_t id;
  uint32_t ts;  // seconds since 1970, 0 if the clock wasn't set yet
  String nick;
  String text;
  bool sys;
};

// Messages arrive on the web-server task but are saved from loop(), which
// runs on a different task - so the history needs a lock.
std::mutex historyLock;
std::deque<Message> history;
uint32_t nextId = 1;
bool dirty = false;
uint32_t lastSaveMs = 0;

std::map<uint32_t, chat::FloodState> flood;  // by phone IP

void toJson(JsonObject o, const Message& m) {
  o["id"] = m.id;
  o["ts"] = m.ts;
  o["nick"] = m.nick;
  o["text"] = m.text;
  if (m.sys) o["sys"] = true;
}

void append(const String& nick, const String& text, bool sys) {
  Message m{0, camptime::now(), nick, text, sys};
  {
    std::lock_guard<std::mutex> guard(historyLock);
    m.id = nextId++;
    history.push_back(m);
    while (history.size() > kHistory) history.pop_front();
    dirty = true;
  }
  JsonDocument doc;
  doc["t"] = "chat.msg";
  toJson(doc["m"].to<JsonObject>(), m);
  // Serialised once, same text to everyone. broadcast() is safe from any
  // task, so postSystem() works from loop() too (e.g. a timer finishing).
  hub::broadcast(hub::TOPIC_CHAT, doc);
}

void runRoll(AsyncWebSocketClient* client, const String& nick, const std::string& arg) {
  int count = 0, sides = 0;
  if (!chattext::parseDice(arg, count, sides)) {
    return hub::sendError(client, "Try /roll, /roll d20 or /roll 2d6 (up to 10 dice)");
  }
  String text = "🎲 " + nick + " rolled ";
  if (count == 1) {
    // esp_random() is a true hardware RNG (fed by radio noise) - fair dice.
    text += "a d" + String(sides) + ": " + String(esp_random() % sides + 1);
  } else {
    text += String(count) + "d" + String(sides) + ": ";
    uint32_t total = 0;
    for (int i = 0; i < count; i++) {
      const uint32_t r = esp_random() % sides + 1;
      total += r;
      text += (i ? " + " : "") + String(r);
    }
    text += " = " + String(total);
  }
  append("", text, true);
}

void runCommand(AsyncWebSocketClient* client, const String& nick, const std::string& text) {
  const size_t space = text.find(' ');
  const std::string cmd = text.substr(1, space == std::string::npos ? std::string::npos : space - 1);
  const std::string arg = space == std::string::npos ? "" : text.substr(space + 1);
  if (cmd == "roll") return runRoll(client, nick, arg);
  hub::sendError(client, "Unknown command - try /roll 2d6");
}

void load() {
  File f = LittleFS.open(kFile, "r");
  if (!f) return;
  JsonDocument doc;
  const DeserializationError err = deserializeJson(doc, f);
  f.close();
  if (err) {
    Serial.printf("[chat] %s unreadable (%s), starting fresh\n", kFile, err.c_str());
    return;
  }
  std::lock_guard<std::mutex> guard(historyLock);
  for (JsonObject o : doc.as<JsonArray>()) {
    Message m{o["id"] | 0u, o["ts"] | 0u, o["nick"] | "", o["text"] | "", o["sys"] | false};
    nextId = std::max(nextId, m.id + 1);
    history.push_back(m);
  }
  Serial.printf("[chat] restored %u messages\n", static_cast<unsigned>(history.size()));
}

void save() {
  String out;
  {
    std::lock_guard<std::mutex> guard(historyLock);
    if (!dirty) return;
    JsonDocument doc;
    JsonArray arr = doc.to<JsonArray>();
    for (const Message& m : history) toJson(arr.add<JsonObject>(), m);
    serializeJson(doc, out);
    dirty = false;
  }
  // Write outside the lock so a slow flash write never stalls the chat.
  File f = LittleFS.open(kFile, "w");
  if (!f || f.print(out) != out.length()) {
    Serial.println("[chat] save failed, will retry");
    std::lock_guard<std::mutex> guard(historyLock);
    dirty = true;
  }
  if (f) f.close();
}

}  // namespace

namespace chat {

void begin() { load(); }

void loop() {
  if (millis() - lastSaveMs >= kSaveEveryMs) {
    lastSaveMs = millis();
    save();
  }
}

void handle(AsyncWebSocketClient* client, const char* action, JsonDocument& msg) {
  if (strcmp(action, "send") != 0) return hub::sendError(client, "Unknown chat action");

  const guests::Guest* me = guests::find(client->remoteIP());  // hub checked we joined
  const std::string text = chattext::cleanMessage(msg["text"] | "", kMaxBytes);
  if (text.empty()) return;

  if (!allowMessage(flood[static_cast<uint32_t>(client->remoteIP())], millis())) {
    return hub::sendError(client, "Easy there - give it a moment");
  }
  if (text[0] == '/') return runCommand(client, me->nick, text);
  append(me->nick, String(text.c_str()), false);
}

void sendHistory(AsyncWebSocketClient* client) {
  JsonDocument doc;
  doc["t"] = "chat.history";
  JsonArray msgs = doc["msgs"].to<JsonArray>();
  {
    std::lock_guard<std::mutex> guard(historyLock);
    for (const Message& m : history) toJson(msgs.add<JsonObject>(), m);
  }
  hub::send(client, doc);
}

void onPresenceChanged(uint32_t leavingClientId) {
  // Everyone with any Campfire Box page open, once per phone.
  std::vector<uint32_t> seen;
  JsonDocument doc;
  doc["t"] = "chat.presence";
  JsonArray names = doc["names"].to<JsonArray>();
  hub::forEachSubscriber(
      hub::TOPIC_ANY,
      [&](uint32_t, uint32_t ip) {
        if (std::find(seen.begin(), seen.end(), ip) != seen.end()) return;
        seen.push_back(ip);
        if (const guests::Guest* g = guests::find(IPAddress(ip))) names.add(g->nick);
      },
      leavingClientId);
  hub::broadcast(hub::TOPIC_CHAT, doc, leavingClientId);
}

void postSystem(const String& text) { append("", text, true); }

void clear() {
  {
    std::lock_guard<std::mutex> guard(historyLock);
    history.clear();
    dirty = true;  // the saved copy goes too, at the next save
  }
  // Sent after unlocking (hub.h's LOCKING RULE). An empty history makes every
  // open chat page empty its log, the same way it does on a fresh connection.
  JsonDocument doc;
  doc["t"] = "chat.history";
  doc["msgs"].to<JsonArray>();
  hub::broadcast(hub::TOPIC_CHAT, doc);
}

}  // namespace chat
