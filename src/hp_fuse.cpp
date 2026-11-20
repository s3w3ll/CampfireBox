#include <esp_random.h>

#include "hp_table.h"

namespace hp_table {

// How long does this round's fuse burn? This is the game's whole feel.
//
// Things to weigh:
//   - Too short and the first holder is doomed before anyone can pass;
//     too long and the circle gets bored. Passing takes 1-2 s around a fire.
//   - Spread: a narrow range (say 20-25 s) lets people count; a wide one
//     (10-45 s) keeps everyone guessing.
//   - Players left: with 9 people a long fuse means more passes each; in
//     the final duel a short, punchy fuse can feel better (or worse!).
//   - Round: should it speed up as the night goes on?
//   - Phones show warm/hot/scorching at half and four-fifths of the fuse,
//     so a longer fuse also means a longer "scorching" panic.
//
// esp_random() gives a random 32-bit number. Whatever you return is kept
// between 3 and 120 seconds by the table, so you can't break the game.
uint32_t fuseMs(int playersLeft, int round) {
  // TODO(you): your fuse rule (about 3-8 lines). Placeholder: 15-40 s, always.
  (void)playersLeft;
  (void)round;
  return 15000 + esp_random() % 25001;
}

}  // namespace hp_table
