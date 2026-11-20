#include "hot_potato.h"

namespace potato {

void Game::reset() {
  phase_ = Phase::Lobby;
  players_ = 0;
  for (bool& o : out_) o = false;
  holder_ = burned_ = winner_ = kNobody;
  round_ = passes_ = 0;
  lit_ = fuse_ = 0;
}

bool Game::alive(int player) const {
  return player >= 0 && player < players_ && !out_[player];
}

int Game::aliveCount() const {
  int n = 0;
  for (int i = 0; i < players_; i++) n += out_[i] ? 0 : 1;
  return n;
}

bool Game::beginRound(int first, uint32_t now, uint32_t fuseMs) {
  if (!alive(first) || fuseMs == 0) return false;
  phase_ = Phase::Live;
  holder_ = first;
  round_++;
  passes_ = 0;
  lit_ = now;
  fuse_ = fuseMs;
  return true;
}

bool Game::start(int players, int first, uint32_t now, uint32_t fuseMs) {
  if (phase_ == Phase::Live || phase_ == Phase::Boom) return false;
  if (players < 2 || players > kMaxPlayers || first < 0 || first >= players || fuseMs == 0) {
    return false;
  }
  reset();
  players_ = players;
  return beginRound(first, now, fuseMs);
}

PassResult Game::pass(int from, int to, uint32_t now) {
  if (phase_ != Phase::Live) return PassResult::NotLive;
  // A pass that arrives after the fuse ran out is too late, even if tick()
  // hasn't been called yet.
  if (now - lit_ >= fuse_) return PassResult::NotLive;
  if (from != holder_) return PassResult::NotHolding;
  if (!alive(to) || to == from) return PassResult::BadTarget;
  holder_ = to;
  passes_++;
  return PassResult::Ok;
}

bool Game::tick(uint32_t now) {
  if (phase_ != Phase::Live || now - lit_ < fuse_) return false;
  burned_ = holder_;
  out_[holder_] = true;
  holder_ = kNobody;
  if (aliveCount() == 1) {
    for (int i = 0; i < players_; i++)
      if (!out_[i]) winner_ = i;
    phase_ = Phase::Over;
  } else {
    phase_ = Phase::Boom;
  }
  return true;
}

bool Game::nextRound(int first, uint32_t now, uint32_t fuseMs) {
  if (phase_ != Phase::Boom) return false;
  return beginRound(first, now, fuseMs);
}

int Game::heat(uint32_t now) const {
  if (phase_ != Phase::Live) return 0;
  const uint64_t burnt = now - lit_;  // wraps correctly, like millis()
  if (burnt * 5 >= uint64_t(fuse_) * 4) return 3;
  if (burnt * 2 >= fuse_) return 2;
  return 1;
}

}  // namespace potato
