#include "camp_tools.h"

namespace camp_tools {

// Should an open poll close by itself right now?
//
// Asked about every open poll twice a second and straight after each vote.
// The person who asked can always close it by hand, so this is only about
// when the box should save them the trouble. Ideas:
//
//   - Never:               the asker decides (return false).
//   - Everyone's voted:    facts.votes >= facts.peopleHere. Snappy, but
//                          one person who wandered off holds it open.
//   - It's decided:        the leader is ahead by more votes than are
//                          still possible (peopleHere - votes) - nobody
//                          left could change the result.
//   - Time limit:          facts.openForMs > 5 * 60 * 1000.
//   - A mix:               "everyone's voted OR 10 minutes have passed".
//
// Careful with peopleHere: it counts phones with ANY Campfire page open,
// which includes the asker, and can drop to 0 for a moment late at night.
bool pollShouldClose(const PollFacts& facts) {
  // TODO(you): your auto-close rule (about 3-8 lines). Placeholder: never.
  (void)facts;
  return false;
}

}  // namespace camp_tools
