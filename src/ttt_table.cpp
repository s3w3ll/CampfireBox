#include "ttt_table.h"

#include "guests.h"
#include "hub.h"

using fttt::Mark;
using fttt::MoveResult;

namespace {

// A phone that locks its screen closes its WebSocket within seconds, so "no
// page open" on its own doesn't mean "gone". Hold the seat this long first,
// the way hot potato holds the potato and draw & guess holds the pen.
constexpr uint32_t kSeatGraceMs = 15000;

fttt::Game game;
// Seats are held by the phone's IP (as a number), so a page reload or a
// brief Wi-Fi drop doesn't cost you your seat. 0 = empty.
uint32_t seatX = 0;
uint32_t seatO = 0;
// millis() since that seat's phone last had a page open; 0 = it's here.
uint32_t awayX = 0;
uint32_t awayO = 0;

uint32_t& seatOf(Mark m) { return m == Mark::X ? seatX : seatO; }
uint32_t& awaySinceOf(Mark m) { return m == Mark::X ? awayX : awayO; }

Mark seatFor(uint32_t ip) {
  if (ip != 0 && ip == seatX) return Mark::X;
  if (ip != 0 && ip == seatO) return Mark::O;
  return Mark::None;
}

const char* markName(Mark m) {
  if (m == Mark::X) return "x";
  if (m == Mark::O) return "o";
  return nullptr;  // serialises as JSON null
}

Mark parseMark(const char* s) {
  if (strcmp(s, "x") == 0) return Mark::X;
  if (strcmp(s, "o") == 0) return Mark::O;
  return Mark::None;
}

bool bothSeated() { return seatX != 0 && seatO != 0; }

// A seat can be taken if it's empty, or its player has been gone for longer
// than the grace period. The away stamps are refreshed by every broadcast,
// and a phone going quiet always causes one, so they are up to date here.
bool seatIsFree(Mark m) {
  if (seatOf(m) == 0) return true;
  const uint32_t since = awaySinceOf(m);
  return since != 0 && millis() - since > kSeatGraceMs;
}

// Remember since when this seat's phone has had nothing open.
void noteAway(Mark m, uint32_t leavingId, uint32_t now) {
  const uint32_t ip = seatOf(m);
  uint32_t& since = awaySinceOf(m);
  if (ip == 0 || hub::isConnected(IPAddress(ip), leavingId)) since = 0;
  else if (since == 0) since = now;
}

void newGame() { game.reset(ttt_table::chooseStarter(game.starter(), game.winner())); }

void writeSeat(JsonDocument& doc, const char* key, Mark m, uint32_t leavingId) {
  uint32_t ip = seatOf(m);
  if (ip == 0) {
    doc["seats"][key] = nullptr;
    return;
  }
  const guests::Guest* g = guests::find(IPAddress(ip));
  JsonObject seat = doc["seats"][key].to<JsonObject>();
  seat["nick"] = g ? g->nick : String("?");
  seat["away"] = !hub::isConnected(IPAddress(ip), leavingId);
}

// State as seen by one phone ("you" differs per phone).
void buildState(JsonDocument& doc, uint32_t viewerIp, uint32_t leavingId) {
  doc["t"] = "ttt.state";
  JsonArray xs = doc["xs"].to<JsonArray>();
  JsonArray os = doc["os"].to<JsonArray>();
  for (int i = 0; i < game.tokenCount(Mark::X); i++) xs.add(game.token(Mark::X, i));
  for (int i = 0; i < game.tokenCount(Mark::O); i++) os.add(game.token(Mark::O, i));
  doc["fadeX"] = game.fadingCell(Mark::X);
  doc["fadeO"] = game.fadingCell(Mark::O);
  doc["turn"] = markName(game.turn());
  doc["winner"] = markName(game.winner());
  JsonArray line = doc["line"].to<JsonArray>();
  if (game.winner() != Mark::None) {
    for (int i = 0; i < 3; i++) line.add(game.winLine()[i]);
  }
  writeSeat(doc, "x", Mark::X, leavingId);
  writeSeat(doc, "o", Mark::O, leavingId);
  doc["you"] = markName(seatFor(viewerIp));
  doc["ready"] = bothSeated();
}

void broadcast(uint32_t leavingId) {
  const uint32_t now = millis();
  noteAway(Mark::X, leavingId, now);
  noteAway(Mark::O, leavingId, now);
  hub::forEachSubscriber(
      hub::TOPIC_TTT,
      [&](uint32_t id, uint32_t ip) {
        JsonDocument doc;
        buildState(doc, ip, leavingId);
        hub::send(id, doc);
      },
      leavingId);
}

const char* moveError(MoveResult r) {
  switch (r) {
    case MoveResult::GameOver:    return "The game's over - tap Play again";
    case MoveResult::NotYourTurn: return "Not your turn";
    case MoveResult::OutOfRange:  return "That's not a square";
    case MoveResult::Occupied:    return "That square's taken";
    default:                      return "Can't play there";
  }
}

}  // namespace

namespace ttt_table {

void handle(AsyncWebSocketClient* client, const char* action, JsonDocument& msg) {
  const uint32_t ip = static_cast<uint32_t>(client->remoteIP());
  const Mark mine = seatFor(ip);

  if (strcmp(action, "sit") == 0) {
    const Mark want = parseMark(msg["seat"] | "");
    if (want == Mark::None) return hub::sendError(client, "Pick X or O");
    if (mine != Mark::None) return hub::sendError(client, "You're already playing");
    if (!seatIsFree(want)) {
      return hub::sendError(client, awaySinceOf(want) != 0
                                        ? "They just went quiet - give them a moment"
                                        : "That seat is taken");
    }
    // Taking over an away player's seat keeps the game going from where it was.
    seatOf(want) = ip;

  } else if (strcmp(action, "leave") == 0) {
    if (mine == Mark::None) return;
    seatOf(mine) = 0;
    newGame();

  } else if (strcmp(action, "move") == 0) {
    if (mine == Mark::None) return hub::sendError(client, "Take a seat to play");
    if (!bothSeated()) return hub::sendError(client, "Waiting for an opponent");
    const MoveResult r = game.play(mine, msg["cell"] | -1);
    if (r != MoveResult::Ok) return hub::sendError(client, moveError(r));

  } else if (strcmp(action, "again") == 0) {
    if (mine == Mark::None || game.winner() == Mark::None) return;
    newGame();

  } else {
    return hub::sendError(client, "Unknown tic-tac-toe action");
  }

  broadcast(0);
}

void onPresenceChanged(uint32_t leavingClientId) { broadcast(leavingClientId); }

}  // namespace ttt_table
