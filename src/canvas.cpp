#include "canvas.h"

#include <LittleFS.h>
#include <pixel_board.h>

#include <algorithm>
#include <map>
#include <mutex>
#include <vector>

#include "chat.h"
#include "guests.h"
#include "hub.h"

namespace {

// One pixel per person every 5 s. Without a cooldown the fastest thumb
// paints the whole board; with one, people have to cooperate (or scheme).
constexpr uint32_t kCooldownMs = 5000;
constexpr uint32_t kSaveEveryMs = 30000;
constexpr const char* kFile = "/pixels.bin";

pixels::Board board;
std::mutex boardLock;  // painting happens on the web task, saving in loop()
bool dirty = false;
uint32_t lastSaveMs = 0;

std::map<uint32_t, uint32_t> lastPaintMs;  // phone IP -> millis() of last pixel
std::vector<uint32_t> wipeVotes;           // phone IPs

uint32_t waitFor(uint32_t ip) {
  auto it = lastPaintMs.find(ip);
  if (it == lastPaintMs.end()) return 0;
  const uint32_t elapsed = millis() - it->second;
  return elapsed >= kCooldownMs ? 0 : kCooldownMs - elapsed;
}

void sendWait(AsyncWebSocketClient* client, uint32_t ms) {
  JsonDocument doc;
  doc["t"] = "px.wait";
  doc["ms"] = ms;
  hub::send(client, doc);
}

void broadcastText(const String& out) {
  hub::forEachClient([&](AsyncWebSocketClient& c) { c.text(out); }, 0, hub::TOPIC_PX);
}

// Distinct phones that currently have the board open.
std::vector<uint32_t> viewers(uint32_t leavingId) {
  std::vector<uint32_t> ips;
  hub::forEachClient(
      [&](AsyncWebSocketClient& c) {
        const uint32_t ip = static_cast<uint32_t>(c.remoteIP());
        if (std::find(ips.begin(), ips.end(), ip) == ips.end()) ips.push_back(ip);
      },
      leavingId, hub::TOPIC_PX);
  return ips;
}

void wipe(int votes, int viewerCount) {
  {
    std::lock_guard<std::mutex> guard(boardLock);
    board.clear();
    dirty = true;
  }
  wipeVotes.clear();
  chat::postSystem("🧹 The pixel board was wiped clean (" + String(votes) + " of " +
                   String(viewerCount) + " voted)");
  hub::forEachClient([](AsyncWebSocketClient& c) { canvas::sendBoard(&c); }, 0, hub::TOPIC_PX);
}

// Drop votes from phones that closed the board, check the vote, and tell
// everyone the tally. Each phone gets its own "mine" flag.
void updateVotes(uint32_t leavingId) {
  const std::vector<uint32_t> here = viewers(leavingId);
  wipeVotes.erase(std::remove_if(wipeVotes.begin(), wipeVotes.end(),
                                 [&](uint32_t ip) {
                                   return std::find(here.begin(), here.end(), ip) == here.end();
                                 }),
                  wipeVotes.end());

  const int votes = static_cast<int>(wipeVotes.size());
  const int viewerCount = static_cast<int>(here.size());
  if (votes > 0 && viewerCount > 0 && canvas::wipeVotePasses(votes, viewerCount)) {
    wipe(votes, viewerCount);
  }

  hub::forEachClient(
      [&](AsyncWebSocketClient& c) {
        const uint32_t ip = static_cast<uint32_t>(c.remoteIP());
        JsonDocument doc;
        doc["t"] = "px.votes";
        doc["votes"] = wipeVotes.size();
        doc["viewers"] = viewerCount;
        doc["mine"] = std::find(wipeVotes.begin(), wipeVotes.end(), ip) != wipeVotes.end();
        hub::send(&c, doc);
      },
      leavingId, hub::TOPIC_PX);
}

void paint(AsyncWebSocketClient* client, JsonDocument& msg) {
  const uint32_t ip = static_cast<uint32_t>(client->remoteIP());
  const uint32_t wait = waitFor(ip);
  if (wait > 0) return sendWait(client, wait);

  const int index = msg["i"] | -1;
  const int color = msg["c"] | -1;
  if (color < 0 || color >= pixels::kColors) return hub::sendError(client, "Bad colour");
  bool changed;
  {
    std::lock_guard<std::mutex> guard(boardLock);
    changed = board.set(index, static_cast<uint8_t>(color));
    dirty |= changed;
  }
  if (!changed) return;  // same colour already there (or off the board): no charge

  lastPaintMs[ip] = millis();
  sendWait(client, kCooldownMs);

  const guests::Guest* me = guests::find(client->remoteIP());
  JsonDocument doc;
  doc["t"] = "px.set";
  doc["i"] = index;
  doc["c"] = color;
  doc["by"] = me ? me->nick : String("?");
  String out;
  serializeJson(doc, out);
  broadcastText(out);
}

void sendReplay(AsyncWebSocketClient* client) {
  JsonDocument doc;
  doc["t"] = "px.replay";
  {
    std::lock_guard<std::mutex> guard(boardLock);
    doc["base"] = board.baseHex();
    doc["log"] = board.logHex();  // up to 16 KB of hex - fine for one phone
  }
  hub::send(client, doc);
}

void vote(AsyncWebSocketClient* client, JsonDocument& msg) {
  const uint32_t ip = static_cast<uint32_t>(client->remoteIP());
  const bool on = msg["on"] | false;
  auto it = std::find(wipeVotes.begin(), wipeVotes.end(), ip);
  if (on && it == wipeVotes.end()) wipeVotes.push_back(ip);
  if (!on && it != wipeVotes.end()) wipeVotes.erase(it);
  updateVotes(0);
}

void load() {
  File f = LittleFS.open(kFile, "r");
  if (!f) return;
  std::vector<uint8_t> bytes(f.size());
  const size_t got = f.read(bytes.data(), bytes.size());
  f.close();
  std::lock_guard<std::mutex> guard(boardLock);
  if (got != bytes.size() || !board.deserialize(bytes.data(), bytes.size())) {
    Serial.printf("[pixels] %s damaged, starting with a blank board\n", kFile);
    return;
  }
  Serial.printf("[pixels] restored board (%u changes in time-lapse)\n",
                static_cast<unsigned>(board.logSize()));
}

void save() {
  std::vector<uint8_t> bytes;
  {
    std::lock_guard<std::mutex> guard(boardLock);
    if (!dirty) return;
    bytes = board.serialize();
    dirty = false;
  }
  File f = LittleFS.open(kFile, "w");
  if (!f || f.write(bytes.data(), bytes.size()) != bytes.size()) {
    Serial.println("[pixels] save failed, will retry");
    std::lock_guard<std::mutex> guard(boardLock);
    dirty = true;
  }
  if (f) f.close();
}

}  // namespace

namespace canvas {

void begin() { load(); }

void loop() {
  if (millis() - lastSaveMs >= kSaveEveryMs) {
    lastSaveMs = millis();
    save();
  }
}

void handle(AsyncWebSocketClient* client, const char* action, JsonDocument& msg) {
  if (strcmp(action, "set") == 0) return paint(client, msg);
  if (strcmp(action, "replay") == 0) return sendReplay(client);
  if (strcmp(action, "vote") == 0) return vote(client, msg);
  hub::sendError(client, "Unknown pixel board action");
}

void sendBoard(AsyncWebSocketClient* client) {
  JsonDocument doc;
  doc["t"] = "px.board";
  {
    std::lock_guard<std::mutex> guard(boardLock);
    doc["pixels"] = board.pixelsHex();
  }
  doc["w"] = pixels::kWidth;
  doc["h"] = pixels::kHeight;
  doc["cooldown"] = kCooldownMs;
  doc["wait"] = waitFor(static_cast<uint32_t>(client->remoteIP()));
  hub::send(client, doc);
}

void onPresenceChanged(uint32_t leavingClientId) { updateVotes(leavingClientId); }

}  // namespace canvas
