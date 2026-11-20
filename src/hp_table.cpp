#include "hp_table.h"

#include <esp_random.h>
#include <hot_potato.h>

#include <algorithm>
#include <map>
#include <mutex>
#include <vector>

#include "guests.h"
#include "hub.h"

using potato::Phase;

namespace {

constexpr uint32_t kTickMs = 100;
constexpr uint32_t kBoomShowMs = 4000;  // "BOOM" on screen before the next round
constexpr uint32_t kGraceMs = 3000;     // a reload or Wi-Fi blip isn't leaving
constexpr uint32_t kMinFuseMs = 3000;   // whatever fuseMs() says, keep it playable
constexpr uint32_t kMaxFuseMs = 120000;

// Passes arrive on the web task, the fuse burns in loop(): one lock guards
// everything below. Nothing is sent while holding it (see the hub's LOCKING
// RULE): messages go into `outbox` and are sent by underLock() afterwards.
std::mutex hpLock;
hub::Outbox outbox;

potato::Game game;
std::vector<uint32_t> seatIps;     // player number -> phone IP, for this game
std::map<uint32_t, String> nicks;  // cached on the web task, read anywhere
String note;                       // last thing that happened, for everyone
int lastHeat = 0;
uint32_t boomAtMs = 0;
uint32_t holderAwaySinceMs = 0;  // 0 = holder is here
uint32_t shortSinceMs = 0;       // 0 = enough players here
uint32_t lastTickMs = 0;

// ---------- helpers (all called with hpLock held) ----------

std::vector<uint32_t> presentIps() {
  std::vector<uint32_t> ips;
  hub::forEachSubscriber(hub::TOPIC_HP, [&](uint32_t, uint32_t ip) {
    if (std::find(ips.begin(), ips.end(), ip) == ips.end()) ips.push_back(ip);
  });
  return ips;
}

bool contains(const std::vector<uint32_t>& v, uint32_t ip) {
  return std::find(v.begin(), v.end(), ip) != v.end();
}

int playerOf(uint32_t ip) {
  for (size_t i = 0; i < seatIps.size(); i++)
    if (seatIps[i] == ip) return static_cast<int>(i);
  return potato::kNobody;
}

String nickOf(uint32_t ip) {
  auto it = nicks.find(ip);
  return it == nicks.end() ? String("?") : it->second;
}

String nickOfPlayer(int p) {
  return p >= 0 && p < static_cast<int>(seatIps.size()) ? nickOf(seatIps[p]) : String("?");
}

// Players still in who have the page open, other than `except`.
std::vector<int> aliveHere(const std::vector<uint32_t>& present, int except = potato::kNobody) {
  std::vector<int> out;
  for (int p = 0; p < game.players(); p++)
    if (p != except && game.alive(p) && contains(present, seatIps[p])) out.push_back(p);
  return out;
}

uint32_t fuseFor() {
  const uint32_t ms = hp_table::fuseMs(game.aliveCount(), game.round() + 1);
  return std::min(kMaxFuseMs, std::max(kMinFuseMs, ms));
}

const char* phaseName(Phase p) {
  switch (p) {
    case Phase::Live: return "live";
    case Phase::Boom: return "boom";
    case Phase::Over: return "over";
    default:          return "lobby";
  }
}

void buildState(JsonDocument& doc, uint32_t viewer, const std::vector<uint32_t>& present) {
  doc["t"] = "hp.state";
  doc["phase"] = phaseName(game.phase());
  doc["round"] = game.round();
  doc["heat"] = game.heat(millis());
  doc["holder"] = game.holder();
  doc["you"] = playerOf(viewer);
  doc["burned"] = game.burned();
  doc["winner"] = game.winner();
  doc["note"] = note;
  const bool between = game.phase() == Phase::Lobby || game.phase() == Phase::Over;
  doc["canStart"] = between && present.size() >= 2;

  // Everyone in this game (even if they wandered off), then anyone watching.
  JsonArray rows = doc["players"].to<JsonArray>();
  auto addRow = [&](uint32_t ip, int id) {
    JsonObject r = rows.add<JsonObject>();
    r["id"] = id;
    r["nick"] = nickOf(ip);
    r["alive"] = id >= 0 && game.alive(id);
    r["here"] = contains(present, ip);
    r["you"] = ip == viewer;
  };
  for (size_t p = 0; p < seatIps.size(); p++) addRow(seatIps[p], static_cast<int>(p));
  for (uint32_t ip : present)
    if (playerOf(ip) == potato::kNobody) addRow(ip, -1);
}

void broadcastState() {
  const std::vector<uint32_t> present = presentIps();
  hub::forEachSubscriber(hub::TOPIC_HP, [&](uint32_t id, uint32_t ip) {
    JsonDocument doc;
    buildState(doc, ip, present);
    String out;
    serializeJson(doc, out);
    outbox.to(id, out);
  });
}

// Runs `work` with hpLock held, then sends whatever it queued - unlocked.
template <typename F>
void underLock(F&& work) {
  hub::Outbox toSend;
  {
    std::lock_guard<std::mutex> guard(hpLock);
    work();
    toSend.swap(outbox);
  }
  toSend.flush();
}

void toLobby(const String& why) {
  game.reset();
  seatIps.clear();
  note = why;
  lastHeat = 0;
  holderAwaySinceMs = shortSinceMs = 0;
  broadcastState();
}

const char* start() {
  if (game.phase() == Phase::Live || game.phase() == Phase::Boom) return "A game is already going";
  std::vector<uint32_t> present = presentIps();
  if (present.size() < 2) return "Hot potato needs at least 2 people on this page";
  if (present.size() > static_cast<size_t>(potato::kMaxPlayers)) present.resize(potato::kMaxPlayers);
  seatIps = present;
  const int n = static_cast<int>(seatIps.size());
  if (!game.start(n, static_cast<int>(esp_random() % n), millis(),
                  std::min(kMaxFuseMs, std::max(kMinFuseMs, hp_table::fuseMs(n, 1))))) {
    return "Couldn't start the game";
  }
  note = nickOfPlayer(game.holder()) + " starts with the potato!";
  lastHeat = game.heat(millis());
  holderAwaySinceMs = shortSinceMs = 0;
  broadcastState();
  return nullptr;
}

const char* passTo(uint32_t ip, JsonDocument& msg) {
  const int from = playerOf(ip);
  const int to = msg["to"] | potato::kNobody;
  if (game.phase() == Phase::Lobby) return "No game running - tap Start game";
  if (from == potato::kNobody) return "You're watching this game - join the next one";
  if (to >= 0 && to < game.players() && game.alive(to) && !contains(presentIps(), seatIps[to])) {
    return "They're not on this page right now - pick someone else";
  }
  switch (game.pass(from, to, millis())) {
    case potato::PassResult::Ok: break;
    case potato::PassResult::NotLive: return "Too late!";
    case potato::PassResult::NotHolding: return "You don't have the potato";
    default: return "You can't pass to them";
  }
  note = nickOfPlayer(from) + " → " + nickOfPlayer(to);
  holderAwaySinceMs = 0;
  broadcastState();
  return nullptr;
}

void onBoom() {
  const String who = nickOfPlayer(game.burned());
  if (game.phase() == Phase::Over) {
    note = "💥 " + who + " got burned! " + nickOfPlayer(game.winner()) + " wins! 🏆";
  } else {
    note = "💥 " + who + " got burned!";
  }
  boomAtMs = millis();
  lastHeat = 0;
  broadcastState();
}

// The fuse clock (called with hpLock held).
void tick() {
  const uint32_t now = millis();

  if (game.phase() == Phase::Live) {
    if (game.tick(now)) return onBoom();

    const std::vector<uint32_t> present = presentIps();
    // Too few players still here to pass between: back to the lobby.
    const bool tooFew = aliveHere(present).size() < 2;
    shortSinceMs = tooFew ? (shortSinceMs ? shortSinceMs : now) : 0;
    if (shortSinceMs && now - shortSinceMs > kGraceMs) {
      return toLobby("Not enough players left on the page - game over");
    }
    // The holder wandered off: the potato jumps to someone who's here.
    const int holder = game.holder();
    const bool holderAway = !contains(present, seatIps[holder]);
    holderAwaySinceMs = holderAway ? (holderAwaySinceMs ? holderAwaySinceMs : now) : 0;
    if (holderAwaySinceMs && now - holderAwaySinceMs > kGraceMs) {
      const std::vector<int> others = aliveHere(present, holder);
      if (!others.empty()) {
        const int to = others[esp_random() % others.size()];
        if (game.pass(holder, to, now) == potato::PassResult::Ok) {
          note = nickOfPlayer(holder) + " wandered off - the potato jumped to " + nickOfPlayer(to);
          holderAwaySinceMs = 0;
          lastHeat = game.heat(now);
          return broadcastState();
        }
      }
    }
    // Hotter: tell everyone (the holder's phone ticks faster).
    const int heat = game.heat(now);
    if (heat != lastHeat) {
      lastHeat = heat;
      broadcastState();
    }
    return;
  }

  if (game.phase() == Phase::Boom && now - boomAtMs >= kBoomShowMs) {
    const std::vector<int> here = aliveHere(presentIps());
    if (here.size() < 2) return toLobby("Not enough players left on the page - game over");
    game.nextRound(here[esp_random() % here.size()], now, fuseFor());
    note = "Round " + String(game.round()) + " - " + nickOfPlayer(game.holder()) + " has the potato!";
    lastHeat = game.heat(now);
    broadcastState();
  }
}

}  // namespace

namespace hp_table {

void loop() {
  if (millis() - lastTickMs < kTickMs) return;
  lastTickMs = millis();
  underLock(tick);
}

void handle(AsyncWebSocketClient* client, const char* action, JsonDocument& msg) {
  const uint32_t ip = static_cast<uint32_t>(client->remoteIP());
  const char* error = nullptr;
  underLock([&] {
    if (const guests::Guest* g = guests::find(client->remoteIP())) nicks[ip] = g->nick;
    if (strcmp(action, "start") == 0) {
      error = start();
    } else if (strcmp(action, "pass") == 0) {
      error = passTo(ip, msg);
    } else {
      error = "Unknown hot potato action";
    }
  });
  if (error) hub::sendError(client, error);
}

void onPresenceChanged(uint32_t) {
  // The hub has already dropped a leaving page, so presentIps() is current.
  // Someone leaving mid-game is handled in loop(), after a grace period.
  underLock([] {
    for (uint32_t ip : presentIps())
      if (const guests::Guest* g = guests::find(IPAddress(ip))) nicks[ip] = g->nick;
    broadcastState();
  });
}

}  // namespace hp_table
