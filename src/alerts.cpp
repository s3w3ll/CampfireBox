#include "alerts.h"

#include <chat_text.h>

#include <algorithm>
#include <map>
#include <vector>

#include "chat.h"
#include "guests.h"
#include "hub.h"

namespace {

constexpr size_t kMaxShoutBytes = 80;
// A shout interrupts everyone, so it's rationed; a ring only bothers one phone.
constexpr uint32_t kShoutCooldownMs = 20000;
constexpr uint32_t kRingCooldownMs = 4000;

// Only touched from web-server callbacks.
std::map<uint32_t, uint32_t> lastShoutMs;  // phone IP -> millis()
std::map<uint32_t, uint32_t> lastRingMs;

// Seconds left before this phone may go again, or 0.
uint32_t cooldownLeft(std::map<uint32_t, uint32_t>& last, uint32_t ip, uint32_t cooldownMs) {
  auto it = last.find(ip);
  if (it == last.end()) return 0;
  const uint32_t elapsed = millis() - it->second;
  return elapsed >= cooldownMs ? 0 : (cooldownMs - elapsed + 999) / 1000;
}

String alertJson(const char* kind, const String& from, const String& text) {
  JsonDocument doc;
  doc["t"] = "alert";
  doc["kind"] = kind;
  doc["from"] = from;
  doc["text"] = text;
  String out;
  serializeJson(doc, out);
  return out;
}

void replySent(AsyncWebSocketClient* client, int pages) {
  JsonDocument doc;
  doc["t"] = "alert.sent";
  doc["n"] = pages;
  hub::send(client, doc);
}

void shout(AsyncWebSocketClient* client, const guests::Guest& me, JsonDocument& msg) {
  const uint32_t ip = static_cast<uint32_t>(client->remoteIP());
  const std::string text = chattext::cleanMessage(msg["text"] | "", kMaxShoutBytes);
  if (text.empty()) return hub::sendError(client, "Type something to shout");
  if (uint32_t wait = cooldownLeft(lastShoutMs, ip, kShoutCooldownMs)) {
    return hub::sendError(client, ("Shouted recently - try again in " + String(wait) + "s").c_str());
  }
  lastShoutMs[ip] = millis();

  // Everyone's pages except the shouter's own phone.
  const String out = alertJson("shout", me.nick, String(text.c_str()));
  int pages = 0;
  hub::forEachSubscriber(hub::TOPIC_ANY, [&](uint32_t id, uint32_t pageIp) {
    if (pageIp == ip) return;
    hub::sendText(id, out);
    pages++;
  });
  chat::postSystem("📣 " + me.nick + ": " + String(text.c_str()));
  replySent(client, pages);
}

void ring(AsyncWebSocketClient* client, const guests::Guest& me, JsonDocument& msg) {
  const uint32_t ip = static_cast<uint32_t>(client->remoteIP());
  const String target = msg["nick"] | "";
  if (uint32_t wait = cooldownLeft(lastRingMs, ip, kRingCooldownMs)) {
    return hub::sendError(client, ("Give it " + String(wait) + "s before ringing again").c_str());
  }

  const String out = alertJson("ring", me.nick, me.nick + " is looking for this phone");
  int pages = 0;
  hub::forEachSubscriber(hub::TOPIC_ANY, [&](uint32_t id, uint32_t pageIp) {
    const guests::Guest* g = guests::find(IPAddress(pageIp));
    if (!g || !g->nick.equalsIgnoreCase(target)) return;
    hub::sendText(id, out);
    pages++;
  });
  if (pages == 0) {
    return hub::sendError(client, (target + " has no Campfire page open, so their phone can't ring").c_str());
  }
  lastRingMs[ip] = millis();
  replySent(client, pages);
}

}  // namespace

namespace alerts {

void handle(AsyncWebSocketClient* client, const char* action, JsonDocument& msg) {
  const guests::Guest* me = guests::find(client->remoteIP());  // hub checked we joined
  if (strcmp(action, "shout") == 0) return shout(client, *me, msg);
  if (strcmp(action, "ring") == 0) return ring(client, *me, msg);
  hub::sendError(client, "Unknown alert action");
}

void onPresenceChanged(uint32_t leavingClientId) {
  // Names of everyone with a Campfire page open, once per phone.
  std::vector<uint32_t> seen;
  JsonDocument doc;
  doc["t"] = "alert.people";
  JsonArray names = doc["names"].to<JsonArray>();
  hub::forEachSubscriber(
      hub::TOPIC_ANY,
      [&](uint32_t, uint32_t ip) {
        if (std::find(seen.begin(), seen.end(), ip) != seen.end()) return;
        seen.push_back(ip);
        if (const guests::Guest* g = guests::find(IPAddress(ip))) names.add(g->nick);
      },
      leavingClientId);
  hub::broadcast(hub::TOPIC_ALERT, doc, leavingClientId);
}

void announce(const char* kind, const String& from, const String& text) {
  hub::broadcast(hub::TOPIC_ANY, alertJson(kind, from, text));
}

}  // namespace alerts
