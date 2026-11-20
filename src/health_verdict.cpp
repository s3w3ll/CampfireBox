#include "health.h"

namespace health {

// Turn the numbers into OK / TIGHT / DANGER - the word in the serial log and
// the colour of the banner on /health.html.
//
// What actually breaks an ESP32 is rarely "out of memory" overall. It's not
// finding ONE piece big enough: sending a message needs a single block about
// its own size, sometimes for several phones at once (a late joiner in
// draw & guess gets every stroke so far in one ~25 KB message). So
// largestBlock vs biggestMessage is probably the heart of it.
//
// Other signals you might weigh:
//   - dropped > 0       a phone fell behind and missed messages (or was
//                       disconnected) - the box is already struggling
//   - pages vs connectionLimit   each open page holds a connection; near the
//                       limit, new pages fail to load
//   - lowestLargest     the worst moment so far, not just now
//
// Placeholder: plain thresholds on the largest block.
Level verdict(const Sample& s) {
  // TODO(you): your rule (about 5-8 lines).
  if (s.largestBlock < 20 * 1024) return Level::Danger;
  if (s.largestBlock < 40 * 1024) return Level::Tight;
  return Level::Ok;
}

}  // namespace health
