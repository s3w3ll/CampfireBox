#include "snakes_ladders.h"

namespace snl {

// The Campfire Box board. Long ladders and long snakes near the top keep
// it exciting right to the end.
const Jump kJumps[] = {
    // ladders
    {4, 25}, {13, 46}, {21, 39}, {33, 49}, {42, 63}, {50, 69}, {62, 81}, {74, 92},
    // snakes
    {27, 5}, {40, 3}, {43, 18}, {54, 31}, {66, 45}, {76, 58}, {89, 53}, {95, 87}, {99, 82},
};
const int kJumpCount = sizeof(kJumps) / sizeof(kJumps[0]);

int jumpFrom(int square) {
  for (int i = 0; i < kJumpCount; i++)
    if (kJumps[i].from == square) return kJumps[i].to;
  return square;
}

void Game::reset(int players) {
  count_ = players < 0 ? 0 : (players > kMaxPlayers ? kMaxPlayers : players);
  for (int& p : pos_) p = 0;
  turn_ = 0;
  winner_ = -1;
}

Move Game::roll(int value) {
  Move m{turn_, value, pos_[turn_], 0, 0, MoveKind::Normal, false, false, false};
  int landed = m.from + value;
  if (landed > kLast) {
    m.overshot = true;
    landed = rule_ ? rule_(m.from, value) : m.from;
    if (landed < m.from) landed = m.from;
    if (landed > kLast) landed = kLast;
  }
  m.landed = landed;
  m.to = jumpFrom(landed);
  if (m.to > landed) m.kind = MoveKind::Ladder;
  if (m.to < landed) m.kind = MoveKind::Snake;
  pos_[turn_] = m.to;

  m.won = m.to == kLast;
  if (m.won) {
    winner_ = turn_;
    return m;
  }
  m.again = sixAgain_ && value == 6;
  if (!m.again) turn_ = (turn_ + 1) % count_;
  return m;
}

void Game::removePlayer(int player) {
  if (player < 0 || player >= count_) return;
  for (int i = player; i < count_ - 1; i++) pos_[i] = pos_[i + 1];
  pos_[--count_] = 0;
  if (winner_ == player) winner_ = -1;
  else if (winner_ > player) winner_--;
  // Whoever was next in line keeps their turn.
  if (player < turn_) turn_--;
  if (count_ == 0 || turn_ >= count_) turn_ = 0;
}

}  // namespace snl
