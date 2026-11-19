#include "ttt_table.h"

namespace ttt_table {

// Who goes first in the next game?
//
// In fading tic-tac-toe, going first is a real advantage: the starter is
// always one token ahead, so they're first to have 3 down and first to
// threaten a line. How you hand that out changes how the evening feels:
//
//   - Alternate:          fair over many games, ignores who won.
//   - Loser starts:       helps the trailing player catch up (comebacks!).
//   - Winner starts:      "king of the hill" - rewards a hot streak.
//
// lastWinner is Mark::None when the previous game was abandoned (a player
// left), and lastStarter is X the very first time.
fttt::Mark chooseStarter(fttt::Mark lastStarter, fttt::Mark lastWinner) {
  // TODO(you): pick a policy (about 3-6 lines). Placeholder: alternate.
  (void)lastWinner;
  return fttt::other(lastStarter);
}

}  // namespace ttt_table
