#include "canvas.h"

#include <LittleFS.h>
#include <pixel_board.h>

#include <algorithm>
#include <iterator>
#include <map>
#include <mutex>
#include <vector>

#include "chat.h"
#include "guests.h"
#include "hub.h"

namespace {

// One pixel per person every 2 s. Without a cooldown the fastest thumb
// paints the whole board; with one, people have to cooperate (or scheme).
constexpr uint32_t kCooldownMs = 2000;
constexpr uint32_t kSaveEveryMs = 30000;
constexpr const char* kFile = "/pixels.bin";

// How long a wipe vote stays live. Votes have to overlap in time to count, so
// a vote someone forgot about at lunchtime can't team up with one cast after
// dark to erase the board.
constexpr uint32_t kVoteLivesForMs = 120000;  // 2 minutes

pixels::Board board;
std::mutex boardLock;  // painting happens on the web task, saving in loop()
bool dirty = false;
uint32_t lastSaveMs = 0;

// Each phone's most recent pixel, so it can take it back.
struct LastPixel {
  int index;
  uint8_t before;  // colour to put back
  uint8_t after;   // colour this phone painted
};

std::map<uint32_t, uint32_t> lastPaintMs;  // phone IP -> millis() of last pixel
std::map<uint32_t, LastPixel> lastPixel;   // phone IP -> pixel it can undo
std::map<uint32_t, uint32_t> wipeVotes;    // phone IP -> millis() when it voted

uint32_t waitFor(uint32_t ip) {
  auto it = lastPaintMs.find(ip);
  if (it == lastPaintMs.end()) return 0;
  const uint32_t elapsed = millis() - it->second;
  return elapsed >= kCooldownMs ? 0 : kCooldownMs - elapsed;
}

// Which pixel this phone may undo, or -1. paint() drops the entry as soon as
// anyone else paints that square; the colour check here is a second guard.
int undoIndex(uint32_t ip) {
  auto it = lastPixel.find(ip);
  if (it == lastPixel.end()) return -1;
  std::lock_guard<std::mutex> guard(boardLock);
  return board.get(it->second.index) == it->second.after ? it->second.index : -1;
}

// The phone's own status: how long until it can paint, and what it can undo.
void sendWait(AsyncWebSocketClient* client, uint32_t ms) {
  JsonDocument doc;
  doc["t"] = "px.wait";
  doc["ms"] = ms;
  doc["undo"] = undoIndex(static_cast<uint32_t>(client->remoteIP()));
  hub::send(client, doc);
}

void broadcastText(const String& out) { hub::broadcast(hub::TOPIC_PX, out); }

void sendBoardTo(uint32_t clientId, uint32_t ip) {
  JsonDocument doc;
  doc["t"] = "px.board";
  {
    std::lock_guard<std::mutex> guard(boardLock);
    doc["pixels"] = board.pixelsHex();
  }
  doc["w"] = pixels::kWidth;
  doc["h"] = pixels::kHeight;
  doc["cooldown"] = kCooldownMs;
  doc["wait"] = waitFor(ip);
  doc["undo"] = undoIndex(ip);
  hub::send(clientId, doc);
}

// Tell everyone with the board open that a pixel changed.
void announce(AsyncWebSocketClient* client, int index, int color, bool undo) {
  const guests::Guest* me = guests::find(client->remoteIP());
  JsonDocument doc;
  doc["t"] = "px.set";
  doc["i"] = index;
  doc["c"] = color;
  doc["by"] = me ? me->nick : String("?");
  if (undo) doc["undo"] = true;
  String out;
  serializeJson(doc, out);
  broadcastText(out);
}

// Distinct phones that currently have the board open.
std::vector<uint32_t> viewers(uint32_t leavingId) {
  std::vector<uint32_t> ips;
  hub::forEachSubscriber(
      hub::TOPIC_PX,
      [&](uint32_t, uint32_t ip) {
        if (std::find(ips.begin(), ips.end(), ip) == ips.end()) ips.push_back(ip);
      },
      leavingId);
  return ips;
}

// Web task only: lastPixel and wipeVotes aren't locked, because painting,
// voting and the grown-ups' console all run there.
void wipe(const String& announcement) {
  {
    std::lock_guard<std::mutex> guard(boardLock);
    board.clear();
    dirty = true;
  }
  lastPixel.clear();  // nothing left to take back
  wipeVotes.clear();
  chat::postSystem(announcement);
  hub::forEachSubscriber(hub::TOPIC_PX, [](uint32_t id, uint32_t ip) { sendBoardTo(id, ip); });
}

// Drop votes from phones that closed the board or whose vote went stale, then
// tell everyone the tally. Each phone gets its own "mine" flag.
//
// `fromVote` is true only when a phone has just voted, and the wipe is checked
// then and only then. Checking it on a presence change instead would hand the
// board to anyone who walks away: a phone leaving lowers the viewer count
// without lowering the votes, so a *non-voter* closing their tab (or just
// locking their screen) could push an already-failed vote over the line.
void updateVotes(uint32_t leavingId, bool fromVote) {
  const std::vector<uint32_t> here = viewers(leavingId);
  const uint32_t nowMs = millis();
  for (auto it = wipeVotes.begin(); it != wipeVotes.end();) {
    const bool left = std::find(here.begin(), here.end(), it->first) == here.end();
    const bool stale = nowMs - it->second >= kVoteLivesForMs;
    it = left || stale ? wipeVotes.erase(it) : std::next(it);
  }

  const int votes = static_cast<int>(wipeVotes.size());
  const int viewerCount = static_cast<int>(here.size());
  if (fromVote && votes > 0 && viewerCount > 0 && canvas::wipeVotePasses(votes, viewerCount)) {
    // Clears wipeVotes; the tally below resets every phone.
    wipe("🧹 The pixel board was wiped clean (" + String(votes) + " of " +
         String(viewerCount) + " voted)");
  }

  hub::forEachSubscriber(
      hub::TOPIC_PX,
      [&](uint32_t id, uint32_t ip) {
        JsonDocument doc;
        doc["t"] = "px.votes";
        doc["votes"] = wipeVotes.size();
        doc["viewers"] = viewerCount;
        doc["mine"] = wipeVotes.count(ip) > 0;
        hub::send(id, doc);
      },
      leavingId);
}

void paint(AsyncWebSocketClient* client, JsonDocument& msg) {
  const uint32_t ip = static_cast<uint32_t>(client->remoteIP());
  const uint32_t wait = waitFor(ip);
  if (wait > 0) return sendWait(client, wait);

  const int index = msg["i"] | -1;
  const int color = msg["c"] | -1;
  if (color < 0 || color >= pixels::kColors) return hub::sendError(client, "Bad colour");
  bool changed;
  uint8_t before = 0;
  {
    std::lock_guard<std::mutex> guard(boardLock);
    if (index >= 0 && index < pixels::kPixels) before = board.get(index);
    changed = board.set(index, static_cast<uint8_t>(color));
    dirty |= changed;
  }
  if (!changed) return;  // same colour already there (or off the board): no charge

  lastPaintMs[ip] = millis();
  // Painting over someone's pixel makes it yours: they can't undo it any more,
  // even if a later paint happens to bring their colour back.
  for (auto it = lastPixel.begin(); it != lastPixel.end();) {
    it = it->first != ip && it->second.index == index ? lastPixel.erase(it) : std::next(it);
  }
  lastPixel[ip] = {index, before, static_cast<uint8_t>(color)};
  announce(client, index, color, false);
  // After the broadcast, so the phone hears about its own pixel first and
  // then learns it can undo it.
  sendWait(client, kCooldownMs);
}

// Take back this phone's last pixel and recharge it straight away. Safe to
// give for free: the pixel comes off the board, so it never nets more than
// one pixel per cooldown.
void undo(AsyncWebSocketClient* client) {
  const uint32_t ip = static_cast<uint32_t>(client->remoteIP());
  auto it = lastPixel.find(ip);
  if (it == lastPixel.end()) return hub::sendError(client, "Nothing to undo");
  const LastPixel last = it->second;
  lastPixel.erase(it);  // one undo per pixel

  bool undone = false;
  {
    std::lock_guard<std::mutex> guard(boardLock);
    if (board.get(last.index) == last.after) undone = board.set(last.index, last.before);
    dirty |= undone;
  }
  if (!undone) {
    sendWait(client, waitFor(ip));  // turns the phone's Undo button off
    return hub::sendError(client, "Someone painted over that pixel - it's theirs now.");
  }

  lastPaintMs.erase(ip);  // recharged
  announce(client, last.index, last.before, true);
  sendWait(client, 0);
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
  if (on) wipeVotes[ip] = millis();  // re-voting also refreshes it
  else wipeVotes.erase(ip);
  updateVotes(0, /*fromVote=*/true);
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
  if (strcmp(action, "undo") == 0) return undo(client);
  if (strcmp(action, "replay") == 0) return sendReplay(client);
  if (strcmp(action, "vote") == 0) return vote(client, msg);
  hub::sendError(client, "Unknown pixel board action");
}

void sendBoard(AsyncWebSocketClient* client) {
  sendBoardTo(client->id(), static_cast<uint32_t>(client->remoteIP()));
}

void onPresenceChanged(uint32_t leavingClientId) {
  updateVotes(leavingClientId, /*fromVote=*/false);
}

void wipeByGrownUp() {
  wipe("🧹 A grown-up wiped the pixel board clean");
  updateVotes(0, /*fromVote=*/false);  // every phone's "vote to wipe" box resets
}

}  // namespace canvas
