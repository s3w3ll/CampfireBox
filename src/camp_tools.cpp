#include "camp_tools.h"

#include <chat_text.h>

#include <algorithm>
#include <map>
#include <mutex>
#include <vector>

#include "alerts.h"
#include "chat.h"
#include "guests.h"
#include "hub.h"

namespace {

constexpr size_t kMaxTimers = 8;
constexpr uint32_t kMaxTimerSecs = 24 * 3600;
constexpr size_t kMaxOpenPolls = 3;
constexpr size_t kMaxPolls = 6;  // open + recently closed
constexpr size_t kMaxOptions = 6;
constexpr uint32_t kTickMs = 500;

struct Timer {
  uint32_t id;
  String label;
  String by;
  uint32_t endMs;    // millis() when it goes off
  uint32_t totalMs;  // for the progress bar
};

struct Poll {
  uint32_t id;
  String question;
  String by;
  uint32_t byIp;
  std::vector<String> options;
  std::map<uint32_t, uint8_t> votes;  // phone IP -> option index
  bool open;
  uint32_t openedMs;
};

// Buttons are pressed on the web task, timers run out in loop(): one lock
// guards everything below. Never call out to other modules while holding it.
std::mutex toolsLock;
std::vector<Timer> timers;
std::vector<Poll> polls;
uint32_t nextId = 1;
uint32_t lastTickMs = 0;

// Milliseconds until `endMs`, 0 if already passed (wrap-safe).
uint32_t msUntil(uint32_t endMs) {
  const int32_t left = static_cast<int32_t>(endMs - millis());
  return left > 0 ? static_cast<uint32_t>(left) : 0;
}

String clean(JsonVariantConst v, size_t maxBytes) {
  return String(chattext::cleanMessage(v | "", maxBytes).c_str());
}

std::vector<int> tally(const Poll& p) {
  std::vector<int> counts(p.options.size(), 0);
  for (const auto& kv : p.votes) {
    if (kv.second < counts.size()) counts[kv.second]++;
  }
  return counts;
}

// The chat line posted when a poll closes, e.g. "Dinner? -> Chili (3 of 5 votes)".
String resultLine(const Poll& p) {
  const std::vector<int> counts = tally(p);
  const int best = counts.empty() ? 0 : *std::max_element(counts.begin(), counts.end());
  String line = "📊 " + p.question + " → ";
  if (best == 0) return line + "no votes";
  std::vector<String> winners;
  for (size_t i = 0; i < counts.size(); i++)
    if (counts[i] == best) winners.push_back(p.options[i]);
  if (winners.size() == 1) {
    line += winners[0];
  } else {
    line += "tie: ";
    for (size_t i = 0; i < winners.size(); i++) line += (i ? " / " : "") + winners[i];
  }
  return line + " (" + String(best) + " of " + String(p.votes.size()) + " votes)";
}

void closePoll(Poll& p, std::vector<String>& chatLines) {
  p.open = false;
  chatLines.push_back(resultLine(p));
}

// Keeps the list short: drop the oldest closed polls first.
void trimPolls() {
  while (polls.size() > kMaxPolls) {
    auto closed = std::find_if(polls.begin(), polls.end(), [](const Poll& p) { return !p.open; });
    polls.erase(closed != polls.end() ? closed : polls.begin());
  }
}

int peopleHere() {
  std::vector<uint32_t> ips;
  hub::forEachSubscriber(hub::TOPIC_ANY, [&](uint32_t, uint32_t ip) {
    if (std::find(ips.begin(), ips.end(), ip) == ips.end()) ips.push_back(ip);
  });
  return static_cast<int>(ips.size());
}

// Asks the auto-close rule about every open poll. Caller holds toolsLock.
void checkAutoClose(int here, std::vector<String>& chatLines) {
  for (Poll& p : polls) {
    if (!p.open) continue;
    std::vector<int> counts = tally(p);
    std::sort(counts.begin(), counts.end(), std::greater<int>());
    camp_tools::PollFacts f{};
    f.votes = static_cast<int>(p.votes.size());
    f.peopleHere = here;
    f.options = static_cast<int>(p.options.size());
    f.leaderVotes = counts.size() > 0 ? counts[0] : 0;
    f.runnerUpVotes = counts.size() > 1 ? counts[1] : 0;
    f.openForMs = millis() - p.openedMs;
    if (camp_tools::pollShouldClose(f)) closePoll(p, chatLines);
  }
}

void buildState(JsonDocument& doc, uint32_t viewerIp) {
  doc["t"] = "tools.state";
  JsonArray ts = doc["timers"].to<JsonArray>();
  for (const Timer& t : timers) {
    JsonObject o = ts.add<JsonObject>();
    o["id"] = t.id;
    o["label"] = t.label;
    o["by"] = t.by;
    o["left"] = msUntil(t.endMs);  // the page counts down from here by itself
    o["total"] = t.totalMs;
  }
  JsonArray ps = doc["polls"].to<JsonArray>();
  for (const Poll& p : polls) {
    JsonObject o = ps.add<JsonObject>();
    o["id"] = p.id;
    o["q"] = p.question;
    o["by"] = p.by;
    o["open"] = p.open;
    o["yours"] = p.byIp == viewerIp;
    o["total"] = p.votes.size();
    auto mine = p.votes.find(viewerIp);
    o["mine"] = mine == p.votes.end() ? -1 : mine->second;
    const std::vector<int> counts = tally(p);
    JsonArray opts = o["options"].to<JsonArray>();
    for (size_t i = 0; i < p.options.size(); i++) {
      JsonObject a = opts.add<JsonObject>();
      a["text"] = p.options[i];
      a["votes"] = counts[i];
    }
  }
}

void broadcastState(uint32_t leavingId) {
  hub::forEachSubscriber(
      hub::TOPIC_TOOLS,
      [&](uint32_t id, uint32_t ip) {
        JsonDocument doc;
        {
          std::lock_guard<std::mutex> guard(toolsLock);
          buildState(doc, ip);
        }
        String out;
        serializeJson(doc, out);
        hub::sendText(id, out);
      },
      leavingId);
}

Timer* findTimer(uint32_t id) {
  for (Timer& t : timers)
    if (t.id == id) return &t;
  return nullptr;
}

Poll* findPoll(uint32_t id) {
  for (Poll& p : polls)
    if (p.id == id) return &p;
  return nullptr;
}

// Runs one action under the lock. Returns an error message, or nullptr.
const char* apply(const char* action, JsonDocument& msg, uint32_t ip, const String& nick,
                  std::vector<String>& chatLines) {
  const uint32_t id = msg["id"] | 0u;

  if (strcmp(action, "timer.add") == 0) {
    const String label = clean(msg["label"], 40);
    const uint32_t secs = msg["secs"] | 0u;
    if (label.isEmpty()) return "Give the timer a name";
    if (secs < 1 || secs > kMaxTimerSecs) return "Timers run from 1 second to 24 hours";
    if (timers.size() >= kMaxTimers) return "That's plenty of timers - cancel one first";
    timers.push_back(Timer{nextId++, label, nick, millis() + secs * 1000, secs * 1000});

  } else if (strcmp(action, "timer.extend") == 0) {
    Timer* t = findTimer(id);
    const uint32_t secs = msg["secs"] | 60u;
    if (!t) return "That timer has finished";
    if (secs > 3600) return "Add up to an hour at a time";
    const uint32_t left = msUntil(t->endMs) + secs * 1000;
    if (left > kMaxTimerSecs * 1000) return "Timers run up to 24 hours";
    t->endMs = millis() + left;
    t->totalMs = std::max(t->totalMs, left);

  } else if (strcmp(action, "timer.cancel") == 0) {
    timers.erase(std::remove_if(timers.begin(), timers.end(),
                                [&](const Timer& t) { return t.id == id; }),
                 timers.end());

  } else if (strcmp(action, "poll.add") == 0) {
    const String q = clean(msg["q"], 100);
    if (q.isEmpty()) return "Ask a question";
    std::vector<String> options;
    for (JsonVariant v : msg["options"].as<JsonArray>()) {
      const String o = clean(v, 40);
      if (!o.isEmpty() && options.size() < kMaxOptions) options.push_back(o);
    }
    if (options.size() < 2) return "A poll needs at least 2 answers";
    const size_t open = std::count_if(polls.begin(), polls.end(), [](const Poll& p) { return p.open; });
    if (open >= kMaxOpenPolls) return "Close a poll before starting another";
    polls.push_back(Poll{nextId++, q, nick, ip, options, {}, true, millis()});
    trimPolls();

  } else if (strcmp(action, "poll.vote") == 0) {
    Poll* p = findPoll(id);
    const int choice = msg["choice"] | -1;
    if (!p || !p->open) return "That poll has closed";
    if (choice < 0 || choice >= static_cast<int>(p->options.size())) return "Pick an answer";
    p->votes[ip] = static_cast<uint8_t>(choice);

  } else if (strcmp(action, "poll.close") == 0) {
    Poll* p = findPoll(id);
    if (!p || !p->open) return nullptr;
    if (p->byIp != ip) return "Only the person who asked can close it";
    closePoll(*p, chatLines);

  } else if (strcmp(action, "poll.remove") == 0) {
    Poll* p = findPoll(id);
    if (!p) return nullptr;
    if (p->byIp != ip) return "Only the person who asked can remove it";
    polls.erase(polls.begin() + (p - polls.data()));

  } else {
    return "Unknown timers & polls action";
  }
  return nullptr;
}

}  // namespace

namespace camp_tools {

void loop() {
  if (millis() - lastTickMs < kTickMs) return;
  lastTickMs = millis();

  std::vector<Timer> done;
  std::vector<String> chatLines;
  bool changed = false;
  const int here = peopleHere();
  {
    std::lock_guard<std::mutex> guard(toolsLock);
    for (auto it = timers.begin(); it != timers.end();) {
      if (msUntil(it->endMs) == 0) {
        done.push_back(*it);
        it = timers.erase(it);
      } else {
        ++it;
      }
    }
    checkAutoClose(here, chatLines);
    changed = !done.empty() || !chatLines.empty();
  }
  // Tell everyone outside the lock.
  for (const Timer& t : done) {
    alerts::announce("timer", t.by, t.label + " is done!");
    chat::postSystem("⏰ " + t.label + " is done (set by " + t.by + ")");
  }
  for (const String& line : chatLines) chat::postSystem(line);
  if (changed) broadcastState(0);
}

void handle(AsyncWebSocketClient* client, const char* action, JsonDocument& msg) {
  const guests::Guest* me = guests::find(client->remoteIP());  // hub checked we joined
  const uint32_t ip = static_cast<uint32_t>(client->remoteIP());
  std::vector<String> chatLines;
  const int here = peopleHere();  // before locking: it takes the hub's lock
  const char* error;
  {
    std::lock_guard<std::mutex> guard(toolsLock);
    error = apply(action, msg, ip, me->nick, chatLines);
    // A vote may be the one that settles it - don't wait for the next tick.
    if (!error && strcmp(action, "poll.vote") == 0) checkAutoClose(here, chatLines);
  }
  if (error) return hub::sendError(client, error);
  for (const String& line : chatLines) chat::postSystem(line);
  if (strcmp(action, "poll.add") == 0) {
    chat::postSystem("📊 " + me->nick + " started a poll: " + clean(msg["q"], 100));
  }
  broadcastState(0);
}

void onPresenceChanged(uint32_t leavingClientId) { broadcastState(leavingClientId); }

}  // namespace camp_tools
