#pragma once

// Connect-4 - pure game rules, no Arduino or network code, so it can be
// unit-tested on the PC (pio test -e native).
//
// Board: 7 columns x 6 rows. Cells are numbered row * 7 + column with
// row 0 at the BOTTOM, so a disc dropped into an empty column lands in
// row 0. Four in a row (across, up, or either diagonal) wins; a full
// board with no four is a draw.

#include <stdint.h>

namespace c4 {

enum class Disc : uint8_t { None = 0, Red = 1, Yellow = 2 };

enum class MoveResult : uint8_t {
  Ok,
  GameOver,     // someone won, or the board is full
  NotYourTurn,
  OutOfRange,   // column not 0..6
  ColumnFull,
};

constexpr int kCols = 7;
constexpr int kRows = 6;
constexpr int kCells = kCols * kRows;
constexpr int kConnect = 4;

Disc other(Disc d);
inline int cellOf(int col, int row) { return row * kCols + col; }

class Game {
 public:
  explicit Game(Disc starter = Disc::Red) { reset(starter); }

  void reset(Disc starter);
  MoveResult drop(Disc who, int col);

  Disc at(int cell) const { return (cell >= 0 && cell < kCells) ? cells_[cell] : Disc::None; }
  Disc at(int col, int row) const { return at(cellOf(col, row)); }
  int height(int col) const { return (col >= 0 && col < kCols) ? heights_[col] : kRows; }
  bool columnFull(int col) const { return height(col) >= kRows; }

  Disc turn() const { return over() ? Disc::None : turn_; }
  Disc winner() const { return winner_; }
  bool isDraw() const { return winner_ == Disc::None && moves_ == kCells; }
  bool over() const { return winner_ != Disc::None || moves_ == kCells; }
  Disc starter() const { return starter_; }
  int moveCount() const { return moves_; }

  // Cell of the most recent disc, or -1 before the first move.
  int lastCell() const { return last_; }

  // Every cell that is part of a winning line. One disc can finish two
  // lines at once (say across AND diagonal), and a line can be longer
  // than four - all of them are marked.
  bool isWinCell(int cell) const { return cell >= 0 && cell < kCells && (winMask_ >> cell) & 1; }

 private:
  // Counts same-coloured discs from `cell` stepping (dc, dr), not
  // including `cell` itself.
  int run(int col, int row, int dc, int dr, Disc who) const;
  void markRun(int col, int row, int dc, int dr, int back, int fwd);

  Disc cells_[kCells];
  uint8_t heights_[kCols];
  Disc turn_ = Disc::Red;
  Disc starter_ = Disc::Red;
  Disc winner_ = Disc::None;
  uint64_t winMask_ = 0;  // bit n set = cell n is in a winning line
  int last_ = -1;
  int moves_ = 0;
};

}  // namespace c4
