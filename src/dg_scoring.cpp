#include "draw_guess.h"

namespace draw_guess {

// How many points is a correct guess worth, and what does the drawer earn?
//
// This decides what the game rewards. Some things to weigh:
//   - Speed:   reward fast guesses (msLeft / roundMs), or just being first
//              (order 0)? Pure speed makes the quickest typist win every time.
//   - Drawer:  pay the drawer per person who got it, so a clear drawing pays
//              off - but if EVERYONE gets it instantly it was too easy; some
//              games give the drawer the most when about half get it.
//   - Balance: everyone draws exactly once, so a game is mostly guessing
//              points. If drawing pays too little, nobody tries hard to draw.
//
// Placeholder: 100 per correct guess; the drawer gets 50 if anyone got it.
int guesserPoints(int order, int guessers, uint32_t msLeft, uint32_t roundMs) {
  // TODO(you): guesser scoring (about 3-6 lines).
  (void)order;
  (void)guessers;
  (void)msLeft;
  (void)roundMs;
  return 100;
}

int drawerPoints(int correct, int guessers) {
  // TODO(you): drawer scoring (about 2-5 lines).
  (void)guessers;
  return correct > 0 ? 50 : 0;
}

}  // namespace draw_guess
