#include "draw_guess.h"

#include <chat_text.h>
#include <esp_random.h>
#include <guess_words.h>

#include <algorithm>
#include <map>
#include <mutex>
#include <string>
#include <vector>

#include "guests.h"
#include "hub.h"

namespace {

constexpr uint32_t kChooseMs = 15000;
constexpr uint32_t kDrawMs = 80000;
constexpr uint32_t kRevealMs = 6000;
constexpr uint32_t kTickMs = 200;
constexpr uint32_t kGuessGapMs = 600;      // one guess per 0.6 s per phone
constexpr size_t kMaxStoredValues = 6000;  // 3000 points kept for late arrivals
constexpr size_t kMaxChunkValues = 128;
constexpr int kColors = 8;
constexpr int kWidths = 3;
constexpr size_t kChoices = 3;
// A reload or a Wi-Fi blip shouldn't cost the drawer their turn: someone
// has to be gone this long before the game moves on without them.
constexpr uint32_t kGraceMs = 8000;

enum class Phase { Lobby, Choosing, Drawing, Reveal, Results };

const char* phaseName(Phase p) {
  switch (p) {
    case Phase::Choosing: return "choosing";
    case Phase::Drawing:  return "drawing";
    case Phase::Reveal:   return "reveal";
    case Phase::Results:  return "results";
    default:              return "lobby";
  }
}

struct Player {
  explicit Player(uint32_t phoneIp) : ip(phoneIp) {}
  uint32_t ip;
  int score = 0;
  int turnPoints = 0;  // earned this turn, shown on the reveal screen
  bool guessed = false;
};

struct Stroke {
  uint8_t c, w;
  std::vector<int16_t> p;
};

// Guesses and drawing arrive on the web task, the turn clock runs in loop():
// one lock guards everything below. Nothing is sent while holding it (see
// the hub's LOCKING RULE): messages go into `outbox` and are sent by
// underLock() afterwards.
std::mutex dgLock;
hub::Outbox outbox;

Phase phase = Phase::Lobby;
std::vector<Player> players;         // this game, in join order
std::vector<uint32_t> drawOrder;     // phone IPs, one turn each
size_t turn = 0;
uint32_t drawerIp = 0;
std::map<uint32_t, String> nicks;    // names cached on the web task, read anywhere

std::vector<std::string> choices;
std::string word;
std::vector<bool> revealed;
int hintsGiven = 0;
std::vector<uint32_t> usedWords;  // indices into guess::kWords

uint32_t phaseStartMs = 0;
uint32_t phaseLenMs = 0;
int correct = 0;
// Phones that could guess this turn: everyone but the drawer when drawing
// started, plus anyone who arrives and guesses mid-turn - so the scoring
// rules always get correct <= guessers.
std::vector<uint32_t> turnGuessers;
int guessersThisTurn = 0;

std::vector<Stroke> strokes;
size_t storedValues = 0;
std::map<uint32_t, uint32_t> lastGuessMs;
uint32_t lastTickMs = 0;
uint32_t drawerAwaySinceMs = 0;  // 0 = drawer is here
uint32_t shortSinceMs = 0;       // 0 = enough players here

// ---------- helpers (all called with dgLock held) ----------

uint32_t msLeft() {
  const uint32_t elapsed = millis() - phaseStartMs;
  return elapsed >= phaseLenMs ? 0 : phaseLenMs - elapsed;
}

void setPhase(Phase p, uint32_t lenMs) {
  phase = p;
  phaseStartMs = millis();
  phaseLenMs = lenMs;
}

bool inGame() { return phase != Phase::Lobby && phase != Phase::Results; }

std::vector<uint32_t> presentIps() {
  std::vector<uint32_t> ips;
  hub::forEachSubscriber(hub::TOPIC_DG, [&](uint32_t, uint32_t ip) {
    if (std::find(ips.begin(), ips.end(), ip) == ips.end()) ips.push_back(ip);
  });
  return ips;
}

bool contains(const std::vector<uint32_t>& v, uint32_t ip) {
  return std::find(v.begin(), v.end(), ip) != v.end();
}

Player* findPlayer(uint32_t ip) {
  for (Player& p : players)
    if (p.ip == ip) return &p;
  return nullptr;
}

String nickOf(uint32_t ip) {
  auto it = nicks.find(ip);
  return it == nicks.end() ? String("?") : it->second;
}

void sendToPhone(uint32_t ip, const String& text) {
  hub::forEachSubscriber(hub::TOPIC_DG, [&](uint32_t id, uint32_t pageIp) {
    if (pageIp == ip) outbox.to(id, text);
  });
}

String feedJson(const char* kind, const String& nick, const String& text, int pts = 0) {
  JsonDocument doc;
  doc["t"] = "dg.feed";
  doc["kind"] = kind;
  doc["nick"] = nick;
  doc["text"] = text;
  if (pts) doc["pts"] = pts;
  String out;
  serializeJson(doc, out);
  return out;
}

void feedAll(const char* kind, const String& nick, const String& text, int pts = 0) {
  outbox.all(hub::TOPIC_DG, feedJson(kind, nick, text, pts));
}

// What one phone sees: the drawer gets the word, everyone else the hint.
void buildState(JsonDocument& doc, uint32_t viewer, const std::vector<uint32_t>& present) {
  const bool turnShown = phase == Phase::Choosing || phase == Phase::Drawing || phase == Phase::Reveal;
  const bool youDraw = turnShown && viewer == drawerIp;
  doc["t"] = "dg.state";
  doc["phase"] = phaseName(phase);
  doc["left"] = msLeft();
  doc["total"] = phaseLenMs;
  doc["turn"] = turn + 1;
  doc["turns"] = drawOrder.size();
  if (turnShown) {
    doc["drawer"] = nickOf(drawerIp);
  } else {
    doc["drawer"] = nullptr;
  }
  doc["youDraw"] = youDraw;
  if (phase == Phase::Choosing && youDraw) {
    JsonArray c = doc["choices"].to<JsonArray>();
    for (const std::string& w : choices) c.add(w.c_str());
  }
  if ((phase == Phase::Drawing && youDraw) || phase == Phase::Reveal) doc["word"] = word.c_str();
  if (phase == Phase::Drawing && !youDraw) doc["hint"] = guess::mask(word, revealed).c_str();
  const Player* me = findPlayer(viewer);
  doc["youGuessed"] = phase == Phase::Drawing && me && me->guessed;
  doc["here"] = present.size();
  doc["canStart"] = !inGame() && present.size() >= 2;

  // Everyone in the game (even if they've wandered off), then anyone else here.
  JsonArray rows = doc["players"].to<JsonArray>();
  auto addRow = [&](uint32_t ip, const Player* p) {
    JsonObject r = rows.add<JsonObject>();
    r["nick"] = nickOf(ip);
    r["score"] = p ? p->score : 0;
    r["pts"] = p ? p->turnPoints : 0;
    r["guessed"] = p && p->guessed;
    r["drawing"] = turnShown && ip == drawerIp;
    r["here"] = contains(present, ip);
    r["you"] = ip == viewer;
  };
  for (const Player& p : players) addRow(p.ip, &p);
  for (uint32_t ip : present)
    if (!findPlayer(ip)) addRow(ip, nullptr);
}

void broadcastState() {
  const std::vector<uint32_t> present = presentIps();
  hub::forEachSubscriber(hub::TOPIC_DG, [&](uint32_t id, uint32_t ip) {
    JsonDocument doc;
    buildState(doc, ip, present);
    String out;
    serializeJson(doc, out);
    outbox.to(id, out);
  });
}

// Runs `work` with dgLock held, then sends whatever it queued - unlocked.
template <typename F>
void underLock(F&& work) {
  hub::Outbox toSend;
  {
    std::lock_guard<std::mutex> guard(dgLock);
    work();
    toSend.swap(outbox);
  }
  toSend.flush();
}

void clearDrawing() {
  strokes.clear();
  storedValues = 0;
  outbox.all(hub::TOPIC_DG, String("{\"t\":\"dg.clear\"}"));
}

void toLobby(const String& why) {
  setPhase(Phase::Lobby, 0);
  drawerIp = 0;
  for (Player& p : players) p.guessed = false;
  feedAll("info", "", why);
  broadcastState();
}

void pickWords() {
  if (usedWords.size() + kChoices > guess::kWordCount) usedWords.clear();
  choices.clear();
  std::vector<uint32_t> picked;
  while (picked.size() < kChoices) {
    const uint32_t i = esp_random() % guess::kWordCount;
    if (contains(usedWords, i) || contains(picked, i)) continue;
    picked.push_back(i);
  }
  for (uint32_t i : picked) choices.push_back(guess::kWords[i]);
}

void beginTurn() {
  const std::vector<uint32_t> present = presentIps();
  if (present.size() < 2) return toLobby("Not enough players - the game needs 2 people on this page");
  while (turn < drawOrder.size() && !contains(present, drawOrder[turn])) turn++;
  if (turn >= drawOrder.size()) {
    setPhase(Phase::Results, 0);
    drawerIp = 0;
    const Player* best = nullptr;
    for (const Player& p : players)
      if (!best || p.score > best->score) best = &p;
    if (best) feedAll("info", "", "🏆 " + nickOf(best->ip) + " wins with " + String(best->score) + " points!");
    broadcastState();
    return;
  }
  drawerIp = drawOrder[turn];
  for (Player& p : players) {
    p.guessed = false;
    p.turnPoints = 0;
  }
  clearDrawing();
  pickWords();
  setPhase(Phase::Choosing, kChooseMs);
  broadcastState();
}

void startDrawing(size_t choice) {
  word = choices[choice < choices.size() ? choice : 0];
  for (uint32_t i = 0; i < guess::kWordCount; i++)
    if (word == guess::kWords[i]) usedWords.push_back(i);
  revealed.assign(word.size(), false);
  hintsGiven = 0;
  correct = 0;
  turnGuessers.clear();
  for (uint32_t ip : presentIps())
    if (ip != drawerIp) turnGuessers.push_back(ip);
  guessersThisTurn = static_cast<int>(turnGuessers.size());
  setPhase(Phase::Drawing, kDrawMs);
  broadcastState();
}

void endTurn(const String& why) {
  if (Player* d = findPlayer(drawerIp)) {
    const int pts = std::max(0, draw_guess::drawerPoints(correct, guessersThisTurn));
    d->score += pts;
    d->turnPoints = pts;
  }
  feedAll("info", "", why);
  setPhase(Phase::Reveal, kRevealMs);
  broadcastState();
}

// One more letter for the guessers - but always leave at least 2 hidden.
void revealLetter() {
  std::vector<size_t> hidden;
  for (size_t i = 0; i < word.size(); i++)
    if (word[i] != ' ' && !revealed[i]) hidden.push_back(i);
  if (hidden.size() <= 2) return;
  revealed[hidden[esp_random() % hidden.size()]] = true;
  broadcastState();
}

bool everyoneGuessed() {
  const std::vector<uint32_t> present = presentIps();
  int waiting = 0;
  for (uint32_t ip : present) {
    if (ip == drawerIp) continue;
    const Player* p = findPlayer(ip);
    if (!p || !p->guessed) waiting++;
  }
  return waiting == 0;
}

void addPlayerIfNew(uint32_t ip) {
  if (findPlayer(ip)) return;
  players.push_back(Player{ip});
  drawOrder.push_back(ip);  // late arrivals draw at the end
}

// ---------- actions (web task) ----------

const char* start() {
  if (inGame()) return "A game is already going";
  std::vector<uint32_t> present = presentIps();
  if (present.size() < 2) return "Need at least 2 people on this page to play";
  for (size_t i = present.size() - 1; i > 0; i--) {  // shuffle who draws first
    std::swap(present[i], present[esp_random() % (i + 1)]);
  }
  players.clear();
  for (uint32_t ip : present) players.push_back(Player{ip});
  drawOrder = present;
  turn = 0;
  usedWords.clear();
  feedAll("info", "", "New game! Everyone draws once.");
  beginTurn();
  return nullptr;
}

const char* line(AsyncWebSocketClient* client, JsonDocument& msg) {
  if (phase != Phase::Drawing) return nullptr;  // late packets after time's up: ignore
  const int c = msg["c"] | -1;
  const int w = msg["w"] | -1;
  JsonArray p = msg["p"].as<JsonArray>();
  if (c < 0 || c >= kColors || w < 0 || w >= kWidths) return "Bad brush";
  if (p.size() < 2 || p.size() % 2 || p.size() > kMaxChunkValues) return "Bad line";
  Stroke s{static_cast<uint8_t>(c), static_cast<uint8_t>(w), {}};
  s.p.reserve(p.size());
  for (JsonVariant v : p) {
    const int x = v | -1;
    if (x < 0 || x > 1000) return "Bad line";
    s.p.push_back(static_cast<int16_t>(x));
  }
  // Pass it on to everyone else straight away...
  JsonDocument out;
  out["t"] = "dg.line";
  out["c"] = c;
  out["w"] = w;
  JsonArray op = out["p"].to<JsonArray>();
  for (int16_t x : s.p) op.add(x);
  String text;
  serializeJson(out, text);
  outbox.all(hub::TOPIC_DG, text, client->id());
  // ...and keep it for anyone who opens the page mid-drawing, while there's room.
  if (storedValues + s.p.size() <= kMaxStoredValues) {
    storedValues += s.p.size();
    strokes.push_back(std::move(s));
  }
  return nullptr;
}

const char* guessWord(uint32_t ip, JsonDocument& msg) {
  if (phase != Phase::Drawing) return nullptr;
  if (ip == drawerIp) return "You're drawing - no typing the answer!";
  const std::string text = chattext::cleanMessage(msg["text"] | "", 40);
  if (text.empty()) return nullptr;
  auto last = lastGuessMs.find(ip);
  if (last != lastGuessMs.end() && millis() - last->second < kGuessGapMs) return "Slow down a little";
  lastGuessMs[ip] = millis();

  addPlayerIfNew(ip);
  Player* me = findPlayer(ip);
  if (me->guessed) return "You've got it - no spoilers!";
  if (!contains(turnGuessers, ip)) {  // arrived mid-turn: they're a guesser now too
    turnGuessers.push_back(ip);
    guessersThisTurn = static_cast<int>(turnGuessers.size());
  }

  if (guess::isCorrect(text, word)) {
    const int pts = std::max(0, draw_guess::guesserPoints(correct, guessersThisTurn, msLeft(), kDrawMs));
    me->guessed = true;
    me->score += pts;
    me->turnPoints = pts;
    correct++;
    feedAll("correct", nickOf(ip), "", pts);
    if (everyoneGuessed()) endTurn("Everyone got it!");
    else broadcastState();
    return nullptr;
  }
  feedAll("guess", nickOf(ip), String(text.c_str()));
  if (guess::isClose(text, word)) sendToPhone(ip, feedJson("close", "", String(text.c_str())));
  return nullptr;
}

// The turn clock and hints (called with dgLock held).
void tick() {
  if (inGame()) {
    const std::vector<uint32_t> present = presentIps();
    const uint32_t now = millis();
    shortSinceMs = present.size() >= 2 ? 0 : (shortSinceMs ? shortSinceMs : now);
    if (shortSinceMs && now - shortSinceMs > kGraceMs) {
      shortSinceMs = 0;
      return toLobby("Not enough players - the game needs 2 people on this page");
    }
    const bool drawerTurn = phase == Phase::Choosing || phase == Phase::Drawing;
    drawerAwaySinceMs = !drawerTurn || contains(present, drawerIp) ? 0 : (drawerAwaySinceMs ? drawerAwaySinceMs : now);
    if (drawerAwaySinceMs && now - drawerAwaySinceMs > kGraceMs) {
      drawerAwaySinceMs = 0;
      if (phase == Phase::Choosing) {
        turn++;
        return beginTurn();
      }
      return endTurn(nickOf(drawerIp) + " left - on to the next turn");
    }
  }

  switch (phase) {
    case Phase::Choosing:
      if (msLeft() == 0) startDrawing(esp_random() % kChoices);  // drawer dawdled: pick for them
      break;
    case Phase::Drawing: {
      const uint32_t elapsed = millis() - phaseStartMs;
      if (hintsGiven == 0 && elapsed >= kDrawMs / 2) {
        hintsGiven = 1;
        revealLetter();
      } else if (hintsGiven == 1 && elapsed >= kDrawMs * 3 / 4) {
        hintsGiven = 2;
        revealLetter();
      }
      if (msLeft() == 0) endTurn("Time's up!");
      break;
    }
    case Phase::Reveal:
      if (msLeft() == 0) {
        turn++;
        beginTurn();
      }
      break;
    default:
      break;
  }
}

}  // namespace

namespace draw_guess {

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
    } else if (strcmp(action, "pick") == 0) {
      if (phase == Phase::Choosing && ip == drawerIp) startDrawing(msg["i"] | 0u);
    } else if (strcmp(action, "line") == 0) {
      if (ip == drawerIp) error = line(client, msg);
    } else if (strcmp(action, "clear") == 0) {
      if (ip == drawerIp && phase == Phase::Drawing) clearDrawing();
    } else if (strcmp(action, "guess") == 0) {
      error = guessWord(ip, msg);
    } else {
      error = "Unknown draw & guess action";
    }
  });
  if (error) hub::sendError(client, error);
}

void onPresenceChanged(uint32_t) {
  // The hub has already dropped a leaving page from its list, so
  // presentIps() is up to date. Someone leaving mid-game is handled in
  // loop() after a grace period, in case they're just reloading.
  underLock([] {
    for (uint32_t ip : presentIps()) {
      if (const guests::Guest* g = guests::find(IPAddress(ip))) nicks[ip] = g->nick;
      if (inGame()) addPlayerIfNew(ip);
    }
    broadcastState();
  });
}

void sendStrokes(AsyncWebSocketClient* client) {
  // Built by hand: a few thousand numbers would take a lot of RAM as a
  // JsonDocument, but only ~20 KB as text.
  String out = "{\"t\":\"dg.strokes\",\"s\":[";
  {
    std::lock_guard<std::mutex> guard(dgLock);
    out.reserve(storedValues * 4 + strokes.size() * 24 + 32);
    for (size_t i = 0; i < strokes.size(); i++) {
      const Stroke& s = strokes[i];
      out += i ? ",{\"c\":" : "{\"c\":";
      out += s.c;
      out += ",\"w\":";
      out += s.w;
      out += ",\"p\":[";
      for (size_t k = 0; k < s.p.size(); k++) {
        if (k) out += ',';
        out += s.p[k];
      }
      out += "]}";
    }
  }
  out += "]}";
  hub::sendText(client->id(), out);
}

}  // namespace draw_guess
