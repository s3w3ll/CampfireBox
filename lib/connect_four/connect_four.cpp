#include "connect_four.h"

namespace c4 {

namespace {
// The four line directions. Each is checked both ways from the new disc,
// so (1,0) covers left AND right, (1,1) covers both ends of a diagonal...
const int8_t kDirs[4][2] = {{1, 0}, {0, 1}, {1, 1}, {1, -1}};

bool onBoard(int col, int row) { return col >= 0 && col < kCols && row >= 0 && row < kRows; }
}  // namespace

Disc other(Disc d) {
  if (d == Disc::Red) return Disc::Yellow;
  if (d == Disc::Yellow) return Disc::Red;
  return Disc::None;
}

void Game::reset(Disc starter) {
  for (Disc& c : cells_) c = Disc::None;
  for (uint8_t& h : heights_) h = 0;
  starter_ = starter;
  turn_ = starter;
  winner_ = Disc::None;
  winMask_ = 0;
  last_ = -1;
  moves_ = 0;
}

int Game::run(int col, int row, int dc, int dr, Disc who) const {
  int n = 0;
  for (int c = col + dc, r = row + dr; onBoard(c, r) && at(c, r) == who; c += dc, r += dr) n++;
  return n;
}

void Game::markRun(int col, int row, int dc, int dr, int back, int fwd) {
  for (int k = -back; k <= fwd; k++) {
    winMask_ |= uint64_t(1) << cellOf(col + k * dc, row + k * dr);
  }
}

MoveResult Game::drop(Disc who, int col) {
  if (over()) return MoveResult::GameOver;
  if (who != turn_) return MoveResult::NotYourTurn;
  if (col < 0 || col >= kCols) return MoveResult::OutOfRange;
  if (columnFull(col)) return MoveResult::ColumnFull;

  const int row = heights_[col]++;
  cells_[cellOf(col, row)] = who;
  last_ = cellOf(col, row);
  moves_++;

  // Only lines through the NEW disc can be new wins, so look outward
  // from it instead of scanning the whole board.
  for (const auto& d : kDirs) {
    const int back = run(col, row, -d[0], -d[1], who);
    const int fwd = run(col, row, d[0], d[1], who);
    if (back + 1 + fwd >= kConnect) {
      winner_ = who;
      markRun(col, row, d[0], d[1], back, fwd);
    }
  }

  if (winner_ == Disc::None) turn_ = other(who);
  return MoveResult::Ok;
}

}  // namespace c4
