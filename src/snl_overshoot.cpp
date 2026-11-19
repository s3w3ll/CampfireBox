#include "snl_table.h"

#include <snakes_ladders.h>

namespace snl_table {

// A player on `pos` rolls `roll`, and pos + roll is past 100. Where do they
// land? Return a square from pos (didn't move) to 100 (won).
//
// Families argue about this one:
//   - Just finish:   any roll that reaches 100 wins. Quickest games.
//   - Exact roll:    you must hit 100 exactly, otherwise stay put
//                    (return pos). Builds tension, but on 99 you need
//                    exactly a 1, so it can drag on for little ones.
//   - Bounce back:   count up to 100 and back down with what's left -
//                    from 98, a 5 goes 99, 100, 99, 98, 97. Watch out:
//                    there's a snake on 99 and one on 95!
//
// The table animates whatever you choose: if you return a square below
// 100, the token visibly walks up to 100 and back to where it lands.
int overshoot(int pos, int roll) {
  // TODO(you): your house rule (about 1-4 lines). Placeholder: just finish.
  (void)pos;
  (void)roll;
  return snl::kLast;
}

}  // namespace snl_table
