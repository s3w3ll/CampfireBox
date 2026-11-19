#include "c4_table.h"

namespace c4_table {

// The camp's house rule: may the player whose turn it is drop into
// `column` right now?
//
// Connect-4 is a SOLVED game: with perfect play the player who goes first
// always wins, and their best first move is the middle column (3). Around
// a campfire nobody plays perfectly, but the middle is still by far the
// strongest opening, and good players will take it every single time.
//
// Some ideas, from gentle to wild:
//   - No rule:              classic Connect-4 (return true).
//   - No middle opening:    the very first disc of a game can't go in
//                           column 3 (game.moveCount() == 0).
//   - No middle three:      first disc must go in 0, 1, 5 or 6.
//   - No copying:           you can't drop where your opponent just did
//                           (c4::cellOf / game.lastCell() % c4::kCols).
//
// Useful: game.moveCount(), game.lastCell(), game.height(col),
// game.turn() (whose move it is), game.at(col, row).
// Don't worry about locking someone out: if your rule forbids every open
// column, the table ignores it for that turn. The page greys out forbidden
// columns by itself, so whatever you write here shows up automatically.
bool moveAllowed(const c4::Game& game, int column) {
  // TODO(you): your house rule (about 2-6 lines). Placeholder: classic rules.
  (void)game;
  (void)column;
  return true;
}

}  // namespace c4_table
