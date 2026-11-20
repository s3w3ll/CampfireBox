#include "canvas.h"

namespace canvas {

// Does the vote to wipe the pixel board pass?
//
// A wipe destroys everyone's work AND the time-lapse, and can't be undone.
// But a board that can never be cleared fills up with scribbles by day two.
// Things to weigh:
//
//   - Anyone, instantly (votes >= 1): no friction, but one bored kid can
//     erase the masterpiece everyone spent an hour on.
//   - Simple majority (votes * 2 > viewers): fair, but if only two people
//     have the board open, one vote is never enough and two always are.
//   - Everyone (votes == viewers): safest, but one person who left the
//     page open in their pocket blocks it forever... except the box drops
//     votes and viewers as phones close the page, so it's less bad than it
//     sounds.
//   - Mix: e.g. majority AND at least 2 votes, so nobody can wipe alone.
//
// `votes` >= 1 and `viewers` >= 1 whenever this is called.
bool wipeVotePasses(int votes, int viewers) {
  // Simple majority of the phones that have the board open: more than half.
  // 3 viewers need 2 votes, 4 need 3. Ties fail, so 1 of 2 isn't enough.
  return votes * 2 > viewers;
}

}  // namespace canvas
