#pragma once

// Snakes & ladders - pure game rules, no Arduino or network code, so it can
// be unit-tested on the PC (pio test -e native).
//
// Squares 1..100; everyone starts at 0, just off the board next to square 1.
// Roll a die, move that many squares; landing on the bottom of a ladder
// climbs it, landing on a snake's head slides down to its tail. First to
// land on 100 wins. What happens when a roll would go PAST 100 is a house
// rule, passed in as a function (see OvershootRule).

#include <stdint.h>

namespace snl {

constexpr int kLast = 100;
constexpr int kMaxPlayers = 6;

struct Jump {
  uint8_t from, to;  // to > from: ladder, to < from: snake
};
extern const Jump kJumps[];
extern const int kJumpCount;

// Where you end up after landing on `square` (itself if there's no jump).
int jumpFrom(int square);

// Called only when pos + roll > 100. Returns the square to land on
// (anything outside pos..100 is clamped into that range).
using OvershootRule = int (*)(int pos, int roll);

enum class MoveKind : uint8_t { Normal, Ladder, Snake };

struct Move {
  int player;     // index of the player who moved
  int roll;
  int from;       // where they started
  int landed;     // after counting the roll (and any overshoot rule)
  int to;         // after any ladder or snake
  MoveKind kind;
  bool overshot;  // the roll went past 100
  bool won;
  bool again;     // same player rolls again (six-again rule)
};

class Game {
 public:
  Game(OvershootRule rule, bool sixRollsAgain) : rule_(rule), sixAgain_(sixRollsAgain) {}

  void reset(int players);   // everyone back to 0, player 0 starts
  Move roll(int value);      // the current player moves by `value` (1..6)

  int playerCount() const { return count_; }
  int position(int player) const { return (player >= 0 && player < count_) ? pos_[player] : 0; }
  int turn() const { return turn_; }
  int winner() const { return winner_; }  // -1 while playing
  bool over() const { return winner_ >= 0; }

  // Takes a player out mid-game, keeping everyone else's turn order.
  void removePlayer(int player);

 private:
  OvershootRule rule_;
  bool sixAgain_;
  int pos_[kMaxPlayers] = {};
  int count_ = 0;
  int turn_ = 0;
  int winner_ = -1;
};

}  // namespace snl
