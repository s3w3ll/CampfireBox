#pragma once

// Hot potato - pure C++, unit-tested on the PC.
//
// Players pass a potato with a hidden fuse. When the fuse runs out, whoever
// is holding it is burned and out. Rounds continue until one player is left.
//
// Players are numbered 0..count-1 for the whole game. Time is always passed
// in (milliseconds, wrapping like millis()), and so is every random choice,
// so tests can drive the game exactly.

#include <stdint.h>

namespace potato {

constexpr int kMaxPlayers = 16;
constexpr int kNobody = -1;

enum class Phase : uint8_t {
  Lobby,  // not started
  Live,   // fuse burning
  Boom,   // someone was just burned; more than one player left
  Over,   // one player left: the winner
};

enum class PassResult : uint8_t {
  Ok,
  NotLive,      // no round running
  NotHolding,   // `from` doesn't have the potato
  BadTarget,    // out of range, already out, or yourself
};

class Game {
 public:
  Game() { reset(); }

  void reset();  // back to the lobby

  // Lobby/Over -> Live with `players` players (2..kMaxPlayers), `first`
  // holding. False (and nothing changes) if the numbers make no sense.
  bool start(int players, int first, uint32_t now, uint32_t fuseMs);

  PassResult pass(int from, int to, uint32_t now);

  // Call regularly. Returns true at the moment the fuse runs out: the
  // holder is burned, and the phase becomes Boom (or Over if one is left).
  bool tick(uint32_t now);

  // Boom -> Live: next round among the survivors. False if not in Boom or
  // `first` isn't a survivor.
  bool nextRound(int first, uint32_t now, uint32_t fuseMs);

  // 0 outside a round, then 1 (warm), 2 (hot), 3 (scorching) as the fuse
  // burns down: at half and four-fifths of the fuse.
  int heat(uint32_t now) const;

  Phase phase() const { return phase_; }
  int players() const { return players_; }
  int holder() const { return holder_; }      // kNobody outside a round
  int burned() const { return burned_; }      // last player burned, or kNobody
  int winner() const { return winner_; }      // kNobody until Over
  int round() const { return round_; }        // 1 for the first round
  int passes() const { return passes_; }      // passes this round
  bool alive(int player) const;
  int aliveCount() const;

 private:
  bool beginRound(int first, uint32_t now, uint32_t fuseMs);

  Phase phase_;
  int players_;
  bool out_[kMaxPlayers];
  int holder_;
  int burned_;
  int winner_;
  int round_;
  int passes_;
  uint32_t lit_;   // when this round's fuse was lit
  uint32_t fuse_;  // its length
};

}  // namespace potato
