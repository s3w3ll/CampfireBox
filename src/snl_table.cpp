#include "snl_table.h"

#include <chat_text.h>
#include <esp_random.h>
#include <snakes_ladders.h>

#include <vector>

#include "chat.h"
#include "guests.h"
#include "hub.h"

namespace {

// Rolling a 6 gives another go - a common family rule. Set to false to
// play without it.
constexpr bool kSixRollsAgain = true;
constexpr size_t kMaxNameBytes = 20;
constexpr int kColors = 6;  // the page has 6 token colours
// Someone else may roll for a player, or take them off the board, only once
// their phone has really been gone a while. A locked screen closes the
// WebSocket in seconds, and losing your turn to that would be maddening.
constexpr uint32_t kTurnGraceMs = 15000;

struct Player {
  uint32_t pid;      // stable id the page uses (indexes shift when people leave)
  uint32_t ownerIp;  // the device that rolls for this player
  String name;
  uint8_t color;
  uint32_t awaySinceMs;  // millis() since their phone went quiet; 0 = here
};

enum class Phase { Lobby, Playing, Won };

// Only touched from web-server callbacks (all on one task) - no lock needed.
snl::Game game(snl_table::overshoot, kSixRollsAgain);
std::vector<Player> players;  // same order as the game's player indexes
Phase phase = Phase::Lobby;
uint32_t nextPid = 1;
uint32_t busyUntilMs = 0;     // a token is still moving on everyone's screen
uint8_t lastRoll = 0;

const char* phaseName() {
  return phase == Phase::Playing ? "playing" : phase == Phase::Won ? "won" : "lobby";
}

int indexOf(uint32_t pid) {
  for (size_t i = 0; i < players.size(); i++)
    if (players[i].pid == pid) return static_cast<int>(i);
  return -1;
}

uint8_t freeColor() {
  for (uint8_t c = 0; c < kColors; c++) {
    bool used = false;
    for (const Player& p : players) used |= p.color == c;
    if (!used) return c;
  }
  return 0;
}

uint32_t busyLeft() {
  const int32_t left = static_cast<int32_t>(busyUntilMs - millis());
  return left > 0 ? static_cast<uint32_t>(left) : 0;
}

// Has this player's phone been gone long enough for others to act for them?
// The stamps are refreshed by every broadcast, and a phone going quiet always
// causes one, so they are up to date whenever this is asked.
bool longGone(const Player& p) {
  return p.awaySinceMs != 0 && millis() - p.awaySinceMs > kTurnGraceMs;
}

// Remember since when each player's phone has had nothing open.
void notePresence(uint32_t leavingId) {
  const uint32_t now = millis();
  for (Player& p : players) {
    if (hub::isConnected(IPAddress(p.ownerIp), leavingId)) p.awaySinceMs = 0;
    else if (p.awaySinceMs == 0) p.awaySinceMs = now;
  }
}

// May this device roll right now? Its own player's turn - or the current
// player's device wandered off a while ago, so someone can roll for them.
bool mayRoll(uint32_t ip) {
  if (phase != Phase::Playing || players.empty()) return false;
  const Player& up = players[game.turn()];
  return up.ownerIp == ip || longGone(up);
}

void buildState(JsonDocument& doc, uint32_t viewerIp, uint32_t leavingId) {
  doc["t"] = "snl.state";
  doc["phase"] = phaseName();
  doc["busy"] = busyLeft();
  doc["roll"] = lastRoll;
  doc["turn"] = (phase == Phase::Playing && !players.empty()) ? players[game.turn()].pid : 0;
  const int w = game.winner();
  doc["winner"] = (phase == Phase::Won && w >= 0 && w < static_cast<int>(players.size())) ? players[w].pid : 0;
  doc["mayRoll"] = mayRoll(viewerIp);
  doc["full"] = players.size() >= static_cast<size_t>(snl::kMaxPlayers);
  JsonArray ps = doc["players"].to<JsonArray>();
  for (size_t i = 0; i < players.size(); i++) {
    const Player& p = players[i];
    JsonObject o = ps.add<JsonObject>();
    o["pid"] = p.pid;
    o["name"] = p.name;
    o["color"] = p.color;
    o["pos"] = phase == Phase::Lobby ? 0 : game.position(static_cast<int>(i));
    o["mine"] = p.ownerIp == viewerIp;
    o["away"] = !hub::isConnected(IPAddress(p.ownerIp), leavingId);
  }
  // The board layout lives in the library; the page draws whatever we send.
  JsonArray jumps = doc["jumps"].to<JsonArray>();
  for (int i = 0; i < snl::kJumpCount; i++) {
    JsonArray j = jumps.add<JsonArray>();
    j.add(snl::kJumps[i].from);
    j.add(snl::kJumps[i].to);
  }
}

void broadcast(uint32_t leavingId) {
  notePresence(leavingId);
  hub::forEachSubscriber(
      hub::TOPIC_SNL,
      [&](uint32_t id, uint32_t ip) {
        JsonDocument doc;
        buildState(doc, ip, leavingId);
        String out;
        serializeJson(doc, out);
        hub::sendText(id, out);
      },
      leavingId);
}

void announceMove(const snl::Move& m) {
  JsonDocument doc;
  doc["t"] = "snl.move";
  doc["pid"] = players[m.player].pid;
  doc["roll"] = m.roll;
  doc["from"] = m.from;
  doc["landed"] = m.landed;
  doc["to"] = m.to;
  doc["overshot"] = m.overshot;
  doc["kind"] = m.kind == snl::MoveKind::Ladder ? "ladder" : m.kind == snl::MoveKind::Snake ? "snake" : "step";
  doc["won"] = m.won;
  doc["again"] = m.again;
  hub::broadcast(hub::TOPIC_SNL, doc);
}

// Roughly how long the pages take to animate a move (must match snl.js).
uint32_t animationMs(const snl::Move& m) {
  int steps = m.landed - m.from;
  if (m.overshot) steps = (snl::kLast - m.from) + (snl::kLast - m.landed);
  if (steps < 0) steps = 0;
  return 900 /* dice */ + steps * 230 + (m.to != m.landed ? 900 : 0) + 250;
}

const char* addPlayer(AsyncWebSocketClient* client, JsonDocument& msg) {
  if (phase == Phase::Playing) return "Wait for this game to finish to join";
  if (players.size() >= static_cast<size_t>(snl::kMaxPlayers)) return "The board is full (6 players)";
  String name(chattext::cleanMessage(msg["name"] | "", kMaxNameBytes).c_str());
  if (name.isEmpty()) {
    const guests::Guest* g = guests::find(client->remoteIP());
    name = g ? g->nick.substring(0, kMaxNameBytes) : String("Player");
  }
  for (const Player& p : players)
    if (p.name.equalsIgnoreCase(name)) return "Someone's already playing with that name";
  if (phase == Phase::Won) phase = Phase::Lobby;  // joining after a game: fresh start
  players.push_back(
      Player{nextPid++, static_cast<uint32_t>(client->remoteIP()), name, freeColor(), 0});
  return nullptr;
}

const char* removePlayer(uint32_t ip, uint32_t pid) {
  const int i = indexOf(pid);
  if (i < 0) return nullptr;
  if (players[i].ownerIp != ip && !longGone(players[i])) {
    return "Only the device that added them can remove them";
  }
  if (phase == Phase::Playing) game.removePlayer(i);
  players.erase(players.begin() + i);
  // After a win, or with fewer than 2 left, go back to the lobby.
  if (phase == Phase::Won || players.size() < 2) phase = Phase::Lobby;
  return nullptr;
}

const char* roll(uint32_t ip) {
  if (phase != Phase::Playing) return nullptr;
  if (busyLeft() > 0) return "Hang on - still moving";
  if (!mayRoll(ip)) return "Not your turn";
  // esp_random() is a hardware random number generator: a fair die.
  const snl::Move m = game.roll(static_cast<int>(esp_random() % 6) + 1);
  lastRoll = static_cast<uint8_t>(m.roll);
  busyUntilMs = millis() + animationMs(m);
  announceMove(m);
  if (m.won) {
    phase = Phase::Won;
    chat::postSystem("🐍🪜 " + players[m.player].name + " won Snakes & Ladders!");
  }
  return nullptr;
}

}  // namespace

namespace snl_table {

void handle(AsyncWebSocketClient* client, const char* action, JsonDocument& msg) {
  const uint32_t ip = static_cast<uint32_t>(client->remoteIP());
  const char* error = nullptr;

  if (strcmp(action, "add") == 0) {
    error = addPlayer(client, msg);
  } else if (strcmp(action, "remove") == 0) {
    error = removePlayer(ip, msg["pid"] | 0u);
  } else if (strcmp(action, "start") == 0) {
    if (phase == Phase::Playing) return;
    if (players.size() < 2) error = "Add at least 2 players";
    else {
      game.reset(static_cast<int>(players.size()));
      phase = Phase::Playing;
      lastRoll = 0;
    }
  } else if (strcmp(action, "roll") == 0) {
    error = roll(ip);
  } else if (strcmp(action, "again") == 0) {
    if (phase != Phase::Won) return;
    game.reset(static_cast<int>(players.size()));  // same players, back to the start
    phase = Phase::Playing;
    lastRoll = 0;
  } else if (strcmp(action, "reset") == 0) {
    if (phase == Phase::Playing) return hub::sendError(client, "Finish or leave the game first");
    players.clear();
    phase = Phase::Lobby;
  } else {
    error = "Unknown snakes & ladders action";
  }

  if (error) return hub::sendError(client, error);
  broadcast(0);
}

void onPresenceChanged(uint32_t leavingClientId) { broadcast(leavingClientId); }

}  // namespace snl_table
