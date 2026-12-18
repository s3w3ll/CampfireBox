#include "admin.h"

#include <ArduinoJson.h>
#include <WiFi.h>
#include <admin_gate.h>
#include <chat_text.h>
#include <esp_netif_sta_list.h>
#include <esp_random.h>
#include <esp_wifi.h>

#include <mutex>
#include <vector>

#include "canvas.h"
#include "chat.h"
#include "config.h"
#include "guests.h"
#include "hub.h"

namespace {

constexpr uint32_t kIdleLimitMs = 30UL * 60 * 1000;  // half an hour of quiet signs you out
constexpr size_t kMaxNoticeBytes = 200;
constexpr size_t kMaxBlocked = 32;

// Only touched from web-server callbacks (all on one task) - no lock needed.
admingate::Gate gate(cfg::ADMIN_PIN, admin::lockoutMs, kIdleLimitMs);

// Phones the grown-ups sent away, by Wi-Fi (MAC) address. Written on the web
// task, but read on the Wi-Fi event task when a phone connects - so locked.
struct Blocked {
  uint8_t mac[6];
  String nick;  // the name it had, so the list means something to a person
};
std::vector<Blocked> blocked;
std::mutex blockedLock;

bool isBlocked(const uint8_t mac[6]) {  // call with blockedLock held
  for (const Blocked& b : blocked)
    if (memcmp(b.mac, mac, 6) == 0) return true;
  return false;
}

String macText(const uint8_t mac[6]) {
  char s[18];
  snprintf(s, sizeof s, "%02x:%02x:%02x:%02x:%02x:%02x", mac[0], mac[1], mac[2], mac[3], mac[4],
           mac[5]);
  return s;
}

int hexDigit(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  c |= 0x20;  // 'A'-'F' -> 'a'-'f'
  return c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
}

// "aa:bb:cc:dd:ee:ff" -> 6 bytes. By hand rather than sscanf, which would
// drag the C library's whole number-reading machinery into flash for this.
bool parseMac(const String& text, uint8_t mac[6]) {
  if (text.length() != 17) return false;
  for (int i = 0; i < 6; i++) {
    const int hi = hexDigit(text[i * 3]);
    const int lo = hexDigit(text[i * 3 + 1]);
    if (hi < 0 || lo < 0 || (i < 5 && text[i * 3 + 2] != ':')) return false;
    mac[i] = static_cast<uint8_t>(hi << 4 | lo);
  }
  return true;
}

// Throw a phone off the Wi-Fi. Careful: deauthenticating "association id 0"
// means EVERY phone, so a lookup that fails must never fall through to that.
void deauth(uint16_t aid) {
  if (aid != 0) esp_wifi_deauth_sta(aid);
}

// A phone just joined the Wi-Fi. Runs on the Arduino event task.
void onStationConnected(arduino_event_id_t, arduino_event_info_t info) {
  const wifi_event_ap_staconnected_t& sta = info.wifi_ap_staconnected;
  bool refuse;
  {
    std::lock_guard<std::mutex> guard(blockedLock);
    refuse = isBlocked(sta.mac);
  }
  if (!refuse) return;
  deauth(sta.aid);
  Serial.printf("[admin] turned away %s\n", macText(sta.mac).c_str());
}

struct Phone {
  uint8_t mac[6];
  uint32_t ip;  // 0 while it's still waiting for an address
  int8_t rssi;  // signal strength: about -40 is next to the box, -80 is the edge
};

// Everything on the Wi-Fi right now, from the radio's own list, with the
// address the box's DHCP server gave each one.
std::vector<Phone> phonesOnWifi() {
  std::vector<Phone> out;
  wifi_sta_list_t radio;
  if (esp_wifi_ap_get_sta_list(&radio) != ESP_OK) return out;
  esp_netif_sta_list_t addresses;
  const bool haveIps = esp_netif_get_sta_list(&radio, &addresses) == ESP_OK;
  for (int i = 0; i < radio.num; i++) {
    Phone p;
    memcpy(p.mac, radio.sta[i].mac, 6);
    p.ip = haveIps ? addresses.sta[i].ip.addr : 0;  // same order as the radio's list
    p.rssi = radio.sta[i].rssi;
    out.push_back(p);
  }
  return out;
}

void reply(AsyncWebServerRequest* req, int code, const JsonDocument& doc) {
  String body;
  serializeJson(doc, body);
  AsyncWebServerResponse* res = req->beginResponse(code, "application/json", body);
  res->addHeader("Cache-Control", "no-store");
  req->send(res);
}

void replyError(AsyncWebServerRequest* req, int code, const char* msg) {
  JsonDocument doc;
  doc["error"] = msg;
  reply(req, code, doc);
}

void replyOk(AsyncWebServerRequest* req) {
  JsonDocument doc;
  doc["ok"] = true;
  reply(req, 200, doc);
}

String param(AsyncWebServerRequest* req, const char* name) {
  return req->hasParam(name, true) ? req->getParam(name, true)->value() : String();
}

String who(AsyncWebServerRequest* req) { return req->client()->remoteIP().toString(); }

bool signedIn(AsyncWebServerRequest* req) {
  const AsyncWebHeader* token = req->getHeader("X-Admin-Token");
  if (token && gate.check(token->value().c_str(), millis())) return true;
  replyError(req, 401, "Signed out - enter the PIN again");
  return false;
}

void login(AsyncWebServerRequest* req) {
  uint8_t random16[16];
  esp_fill_random(random16, sizeof random16);  // true randomness while the radio is on
  const admingate::Login in = gate.login(param(req, "pin").c_str(),
                                         static_cast<uint32_t>(req->client()->remoteIP()),
                                         millis(), random16);
  JsonDocument doc;
  switch (in.result) {
    case admingate::Login::Ok:
      Serial.printf("[admin] signed in from %s\n", who(req).c_str());
      doc["token"] = in.token.c_str();
      return reply(req, 200, doc);
    case admingate::Login::WrongPin:
      Serial.printf("[admin] wrong PIN from %s\n", who(req).c_str());
      doc["error"] = "That's not the PIN";
      doc["waitMs"] = in.waitMs;
      return reply(req, 403, doc);
    case admingate::Login::LockedOut:
      doc["error"] = "Too many wrong guesses - wait a moment";
      doc["waitMs"] = in.waitMs;
      return reply(req, 429, doc);
    default:
      return replyError(req, 403, "The console is switched off (no PIN in src/config_local.h)");
  }
}

void state(AsyncWebServerRequest* req) {
  if (!signedIn(req)) return;
  const uint32_t me = static_cast<uint32_t>(req->client()->remoteIP());
  JsonDocument doc;
  JsonArray phones = doc["phones"].to<JsonArray>();
  for (const Phone& p : phonesOnWifi()) {
    JsonObject o = phones.add<JsonObject>();
    const guests::Guest* g = p.ip ? guests::find(IPAddress(p.ip)) : nullptr;
    o["mac"] = macText(p.mac);
    if (p.ip) o["ip"] = IPAddress(p.ip).toString();
    if (g) o["nick"] = g->nick;
    else o["nick"] = nullptr;
    o["here"] = p.ip && hub::isConnected(IPAddress(p.ip));  // has a Campfire page open
    o["rssi"] = p.rssi;
    // A "private" address the phone made up for this network. It can make up
    // another, which is why sending a phone away isn't a lock.
    o["private"] = (p.mac[0] & 0x02) != 0;
    o["you"] = p.ip != 0 && p.ip == me;
  }
  JsonArray away = doc["blocked"].to<JsonArray>();
  {
    std::lock_guard<std::mutex> guard(blockedLock);
    for (const Blocked& b : blocked) {
      JsonObject o = away.add<JsonObject>();
      o["mac"] = macText(b.mac);
      o["nick"] = b.nick;
    }
  }
  doc["maxPhones"] = cfg::MAX_GUESTS;
  reply(req, 200, doc);
}

void kick(AsyncWebServerRequest* req) {
  if (!signedIn(req)) return;
  uint8_t mac[6];
  if (!parseMac(param(req, "mac"), mac)) return replyError(req, 400, "Which phone?");

  uint32_t ip = 0;  // look the phone up ourselves rather than trusting the page
  for (const Phone& p : phonesOnWifi())
    if (memcmp(p.mac, mac, 6) == 0) ip = p.ip;
  if (ip != 0 && ip == static_cast<uint32_t>(req->client()->remoteIP())) {
    return replyError(req, 400, "That's the phone you're holding");
  }
  const guests::Guest* g = ip ? guests::find(IPAddress(ip)) : nullptr;
  const String nick = g ? g->nick : String();

  // Block first, so the phone can't slip back in between the steps below.
  {
    std::lock_guard<std::mutex> guard(blockedLock);
    if (!isBlocked(mac)) {
      if (blocked.size() >= kMaxBlocked) blocked.erase(blocked.begin());  // forget the oldest
      Blocked b;
      memcpy(b.mac, mac, 6);
      b.nick = nick;
      blocked.push_back(b);
    }
  }
  if (ip) {
    hub::closePhone(IPAddress(ip));  // its open pages go dark...
    guests::forget(IPAddress(ip));   // ...and anything still in flight is refused
  }
  uint16_t aid = 0;
  if (esp_wifi_ap_get_sta_aid(mac, &aid) == ESP_OK) deauth(aid);
  Serial.printf("[admin] %s sent away %s (%s)\n", who(req).c_str(), macText(mac).c_str(),
                nick.length() ? nick.c_str() : "no name yet");
  replyOk(req);
}

void unblock(AsyncWebServerRequest* req) {
  if (!signedIn(req)) return;
  uint8_t mac[6];
  if (!parseMac(param(req, "mac"), mac)) return replyError(req, 400, "Which phone?");
  {
    std::lock_guard<std::mutex> guard(blockedLock);
    for (size_t i = 0; i < blocked.size(); i++) {
      if (memcmp(blocked[i].mac, mac, 6) == 0) {
        blocked.erase(blocked.begin() + i);
        break;
      }
    }
  }
  Serial.printf("[admin] %s let %s back\n", who(req).c_str(), macText(mac).c_str());
  replyOk(req);
}

void announce(AsyncWebServerRequest* req) {
  if (!signedIn(req)) return;
  const std::string text = chattext::cleanMessage(param(req, "text").c_str(), kMaxNoticeBytes);
  if (text.empty()) return replyError(req, 400, "Write something first");
  chat::postSystem(String("📣 ") + text.c_str());
  replyOk(req);
}

}  // namespace

namespace admin {

void begin(AsyncWebServer& server) {
  WiFi.onEvent(onStationConnected, ARDUINO_EVENT_WIFI_AP_STACONNECTED);
  if (!gate.enabled()) Serial.println("[admin] no PIN in src/config_local.h - the grown-ups' console is off");

  server.on("/api/admin/login", HTTP_POST, login);
  server.on("/api/admin/logout", HTTP_POST, [](AsyncWebServerRequest* req) {
    const AsyncWebHeader* token = req->getHeader("X-Admin-Token");
    if (token) gate.logout(token->value().c_str());
    replyOk(req);
  });
  server.on("/api/admin/state", HTTP_GET, state);
  server.on("/api/admin/kick", HTTP_POST, kick);
  server.on("/api/admin/unblock", HTTP_POST, unblock);
  server.on("/api/admin/announce", HTTP_POST, announce);
  server.on("/api/admin/clear-chat", HTTP_POST, [](AsyncWebServerRequest* req) {
    if (!signedIn(req)) return;
    chat::clear();
    chat::postSystem("🧹 A grown-up cleared the chat");
    Serial.printf("[admin] %s cleared the chat\n", who(req).c_str());
    replyOk(req);
  });
  server.on("/api/admin/wipe-board", HTTP_POST, [](AsyncWebServerRequest* req) {
    if (!signedIn(req)) return;
    canvas::wipeByGrownUp();
    Serial.printf("[admin] %s wiped the pixel board\n", who(req).c_str());
    replyOk(req);
  });
}

}  // namespace admin
