#include "c4_table.h"

#include "guests.h"
#include "hub.h"

using c4::Disc;
using c4::MoveResult;

namespace {

// As in tic-tac-toe: a locked screen drops the WebSocket within seconds, so a
// seat only comes up for grabs once its player has really been gone a while.
constexpr uint32_t kSeatGraceMs = 15000;

c4::Game game;
// Seats are held by the phone's IP, like tic-tac-toe: a reload or a short
// Wi-Fi drop doesn't cost you your seat. 0 = empty.
uint32_t seatRed = 0;
uint32_t seatYellow = 0;
// millis() since that seat's phone last had a page open; 0 = it's here.
uint32_t awayRed = 0;
uint32_t awayYellow = 0;
// Games won by whoever is in each seat right now. Cleared when a seat
// changes hands, so it's always "this pair's" score.
uint8_t winsRed = 0;
uint8_t winsYellow = 0;

uint32_t& seatOf(Disc d) { return d == Disc::Red ? seatRed : seatYellow; }
uint32_t& awaySinceOf(Disc d) { return d == Disc::Red ? awayRed : awayYellow; }

Disc seatFor(uint32_t ip) {
  if (ip != 0 && ip == seatRed) return Disc::Red;
  if (ip != 0 && ip == seatYellow) return Disc::Yellow;
  return Disc::None;
}

const char* discName(Disc d) {
  if (d == Disc::Red) return "r";
  if (d == Disc::Yellow) return "y";
  return nullptr;  // serialises as JSON null
}

Disc parseDisc(const char* s) {
  if (strcmp(s, "r") == 0) return Disc::Red;
  if (strcmp(s, "y") == 0) return Disc::Yellow;
  return Disc::None;
}

bool bothSeated() { return seatRed != 0 && seatYellow != 0; }

// Empty, or its player has been gone longer than the grace period. As in
// ttt_table.cpp, the away stamps are kept current by broadcast().
bool seatIsFree(Disc d) {
  if (seatOf(d) == 0) return true;
  const uint32_t since = awaySinceOf(d);
  return since != 0 && millis() - since > kSeatGraceMs;
}

// Remember since when this seat's phone has had nothing open.
void noteAway(Disc d, uint32_t leavingId, uint32_t now) {
  const uint32_t ip = seatOf(d);
  uint32_t& since = awaySinceOf(d);
  if (ip == 0 || hub::isConnected(IPAddress(ip), leavingId)) since = 0;
  else if (since == 0) since = now;
}

void clearScore() { winsRed = winsYellow = 0; }

// Starting is a big advantage in Connect-4, so it simply alternates.
void newGame() { game.reset(c4::other(game.starter())); }

// Columns the player to move may use, as a bit mask. The house rule is
// asked about every open column - but if it would forbid ALL of them, it's
// ignored, so a rule can never leave someone with no legal move.
uint8_t allowedColumns() {
  if (game.over()) return 0;
  uint8_t open = 0, allowed = 0;
  for (int c = 0; c < c4::kCols; c++) {
    if (game.columnFull(c)) continue;
    open |= 1 << c;
    if (c4_table::moveAllowed(game, c)) allowed |= 1 << c;
  }
  return allowed ? allowed : open;
}

void writeSeat(JsonDocument& doc, const char* key, Disc d, uint32_t leavingId) {
  uint32_t ip = seatOf(d);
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
void buildState(JsonDocument& doc, uint32_t viewerIp, uint32_t leavingId, uint8_t allowed) {
  doc["t"] = "c4.state";
  // 42 characters, cell 0 (bottom-left) first: '0' empty, '1' red, '2' yellow.
  char cells[c4::kCells + 1];
  for (int i = 0; i < c4::kCells; i++) cells[i] = char('0' + int(game.at(i)));
  cells[c4::kCells] = '\0';
  doc["cells"] = cells;
  doc["last"] = game.lastCell();
  JsonArray win = doc["win"].to<JsonArray>();
  for (int i = 0; i < c4::kCells; i++)
    if (game.isWinCell(i)) win.add(i);
  JsonArray cols = doc["cols"].to<JsonArray>();  // columns the mover may use
  for (int c = 0; c < c4::kCols; c++)
    if (allowed & (1 << c)) cols.add(c);
  doc["turn"] = discName(game.turn());
  doc["winner"] = discName(game.winner());
  doc["draw"] = game.isDraw();
  doc["score"]["r"] = winsRed;
  doc["score"]["y"] = winsYellow;
  writeSeat(doc, "r", Disc::Red, leavingId);
  writeSeat(doc, "y", Disc::Yellow, leavingId);
  doc["you"] = discName(seatFor(viewerIp));
  doc["ready"] = bothSeated();
}

void broadcast(uint32_t leavingId) {
  const uint32_t now = millis();
  noteAway(Disc::Red, leavingId, now);
  noteAway(Disc::Yellow, leavingId, now);
  const uint8_t allowed = allowedColumns();  // ask the house rule once, not per phone
  hub::forEachSubscriber(
      hub::TOPIC_C4,
      [&](uint32_t id, uint32_t ip) {
        JsonDocument doc;
        buildState(doc, ip, leavingId, allowed);
        hub::send(id, doc);
      },
      leavingId);
}

const char* dropError(MoveResult r) {
  switch (r) {
    case MoveResult::GameOver:    return "The game's over - tap Play again";
    case MoveResult::NotYourTurn: return "Not your turn";
    case MoveResult::OutOfRange:  return "That's not a column";
    case MoveResult::ColumnFull:  return "That column is full";
    default:                      return "Can't drop there";
  }
}

}  // namespace

namespace c4_table {

void handle(AsyncWebSocketClient* client, const char* action, JsonDocument& msg) {
  const uint32_t ip = static_cast<uint32_t>(client->remoteIP());
  const Disc mine = seatFor(ip);

  if (strcmp(action, "sit") == 0) {
    const Disc want = parseDisc(msg["seat"] | "");
    if (want == Disc::None) return hub::sendError(client, "Pick red or yellow");
    if (mine != Disc::None) return hub::sendError(client, "You're already playing");
    if (!seatIsFree(want)) {
      return hub::sendError(client, awaySinceOf(want) != 0
                                        ? "They just went quiet - give them a moment"
                                        : "That seat is taken");
    }
    seatOf(want) = ip;  // taking over an away player's seat keeps the game going
    clearScore();

  } else if (strcmp(action, "leave") == 0) {
    if (mine == Disc::None) return;
    seatOf(mine) = 0;
    clearScore();
    newGame();

  } else if (strcmp(action, "drop") == 0) {
    if (mine == Disc::None) return hub::sendError(client, "Take a seat to play");
    if (!bothSeated()) return hub::sendError(client, "Waiting for an opponent");
    const int col = msg["col"] | -1;
    // Only a legal-looking drop on your own turn is put to the house rule;
    // everything else gets the game's own, more specific, error.
    if (mine == game.turn() && col >= 0 && col < c4::kCols && !game.columnFull(col) &&
        !(allowedColumns() & (1 << col))) {
      return hub::sendError(client, "House rule: not that column right now");
    }
    const MoveResult r = game.drop(mine, col);
    if (r != MoveResult::Ok) return hub::sendError(client, dropError(r));
    if (game.winner() == Disc::Red && winsRed < 255) winsRed++;
    if (game.winner() == Disc::Yellow && winsYellow < 255) winsYellow++;

  } else if (strcmp(action, "again") == 0) {
    if (mine == Disc::None || !game.over()) return;
    newGame();

  } else {
    return hub::sendError(client, "Unknown Connect-4 action");
  }

  broadcast(0);
}

void onPresenceChanged(uint32_t leavingClientId) { broadcast(leavingClientId); }

}  // namespace c4_table
