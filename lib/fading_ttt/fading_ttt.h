#pragma once

// Fading tic-tac-toe - pure game rules, no Arduino or network code, so it
// can be unit-tested on the PC (pio test -e native).
//
// Rules:
//  - Players alternate placing a token on an empty cell.
//  - Each player keeps at most 3 tokens. Placing a 4th removes that
//    player's OLDEST token.
//  - While a player has 3 tokens, their oldest one is "fading": it's still
//    on the board and still blocks its cell, so it can't be played on.
//    It disappears only after the owner's next token is placed.
//  - Three in a row (after the oldest has gone) wins. The board can never
//    fill up, so there are no draws.

#include <stdint.h>

namespace fttt {

enum class Mark : uint8_t { None = 0, X = 1, O = 2 };

enum class MoveResult : uint8_t {
  Ok,
  GameOver,     // someone already won
  NotYourTurn,
  OutOfRange,   // cell not 0..8
  Occupied,     // includes a fading token's cell
};

constexpr int kCells = 9;
constexpr int kMaxTokens = 3;

Mark other(Mark m);

class Game {
 public:
  explicit Game(Mark starter = Mark::X) { reset(starter); }

  void reset(Mark starter);
  MoveResult play(Mark who, int cell);

  Mark at(int cell) const;
  Mark turn() const { return winner_ == Mark::None ? turn_ : Mark::None; }
  Mark winner() const { return winner_; }
  Mark starter() const { return starter_; }
  int moveCount() const { return moves_; }

  // Cells of a player's tokens, oldest first.
  int tokenCount(Mark who) const;
  int token(Mark who, int i) const;

  // Cell of the token that disappears on `who`'s next move, or -1
  // (fewer than 3 tokens, or the game is over).
  int fadingCell(Mark who) const;

  // The three winning cells (valid only when winner() != None).
  const int8_t* winLine() const { return winLine_; }

 private:
  struct Tokens {
    int8_t cells[kMaxTokens];
    uint8_t count;
  };
  Tokens& tokensOf(Mark who) { return who == Mark::X ? x_ : o_; }
  const Tokens& tokensOf(Mark who) const { return who == Mark::X ? x_ : o_; }
  bool checkWin(Mark who);

  Tokens x_{}, o_{};
  Mark turn_ = Mark::X;
  Mark starter_ = Mark::X;
  Mark winner_ = Mark::None;
  int8_t winLine_[3] = {-1, -1, -1};
  int moves_ = 0;
};

}  // namespace fttt
