#include "fading_ttt.h"

namespace fttt {

namespace {
const int8_t kLines[8][3] = {
    {0, 1, 2}, {3, 4, 5}, {6, 7, 8},  // rows
    {0, 3, 6}, {1, 4, 7}, {2, 5, 8},  // columns
    {0, 4, 8}, {2, 4, 6},             // diagonals
};
}  // namespace

Mark other(Mark m) {
  if (m == Mark::X) return Mark::O;
  if (m == Mark::O) return Mark::X;
  return Mark::None;
}

void Game::reset(Mark starter) {
  x_ = Tokens{};
  o_ = Tokens{};
  starter_ = starter;
  turn_ = starter;
  winner_ = Mark::None;
  winLine_[0] = winLine_[1] = winLine_[2] = -1;
  moves_ = 0;
}

Mark Game::at(int cell) const {
  for (int i = 0; i < x_.count; i++)
    if (x_.cells[i] == cell) return Mark::X;
  for (int i = 0; i < o_.count; i++)
    if (o_.cells[i] == cell) return Mark::O;
  return Mark::None;
}

int Game::tokenCount(Mark who) const {
  return who == Mark::None ? 0 : tokensOf(who).count;
}

int Game::token(Mark who, int i) const {
  if (i < 0 || i >= tokenCount(who)) return -1;
  return tokensOf(who).cells[i];
}

int Game::fadingCell(Mark who) const {
  // No next move once someone has won, so nothing is about to fade.
  if (winner_ != Mark::None) return -1;
  return tokenCount(who) == kMaxTokens ? tokensOf(who).cells[0] : -1;
}

MoveResult Game::play(Mark who, int cell) {
  if (winner_ != Mark::None) return MoveResult::GameOver;
  if (who != turn_) return MoveResult::NotYourTurn;
  if (cell < 0 || cell >= kCells) return MoveResult::OutOfRange;
  // The fading token is still on the board here, so its cell counts as
  // occupied - that's the rule that stops "moving" a token in place.
  if (at(cell) != Mark::None) return MoveResult::Occupied;

  Tokens& t = tokensOf(who);
  if (t.count == kMaxTokens) {
    // Oldest disappears: shift everything down one slot.
    for (int i = 1; i < kMaxTokens; i++) t.cells[i - 1] = t.cells[i];
    t.count--;
  }
  t.cells[t.count++] = static_cast<int8_t>(cell);
  moves_++;

  if (!checkWin(who)) turn_ = other(who);
  return MoveResult::Ok;
}

bool Game::checkWin(Mark who) {
  const Tokens& t = tokensOf(who);
  if (t.count < 3) return false;
  for (const auto& line : kLines) {
    bool all = true;
    for (int8_t c : line) {
      bool found = false;
      for (int i = 0; i < t.count; i++) found |= (t.cells[i] == c);
      all &= found;
    }
    if (all) {
      winner_ = who;
      for (int i = 0; i < 3; i++) winLine_[i] = line[i];
      return true;
    }
  }
  return false;
}

}  // namespace fttt
