#include "chat.h"

namespace chat {

// Should this phone's message go through right now?
//
// Around a campfire, flooding is usually a kid (or a friend) mashing Send,
// not a real attack. But every message goes to every phone and fills the
// 100-message history, so one enthusiastic thumb can push everyone's
// conversation off the top. Options:
//
//   - Minimum gap:   e.g. 1 message per 700 ms. Simple, but blocks a quick
//                    "ha" + "nice one" double-send.
//   - Burst bucket:  allow ~5 quick messages, then slow down; the bucket
//                    refills over time. Feels natural, stops mashing.
//                    (`state.burst` is there for this.)
//   - None:          trust the campers.
//
// /roll goes through here too, so this also limits dice spam.
// `nowMs` is millis(); `state` is per phone and starts zeroed.
bool allowMessage(FloodState& state, uint32_t nowMs) {
  // TODO(you): pick a policy (about 5-10 lines). Placeholder: allow everything.
  state.lastMs = nowMs;
  return true;
}

}  // namespace chat
