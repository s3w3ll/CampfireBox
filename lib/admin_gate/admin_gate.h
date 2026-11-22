#pragma once

// The grown-ups' PIN and the sessions it opens - pure C++, unit-tested on the
// PC (pio test -e native). It has no clock of its own: the caller passes
// millis() in, which is what lets the tests step through time.
//
// Must stay C++11: the board compiles with -std=gnu++11 even though the PC
// tests use gnu++17, so a newer feature here would pass the tests and then
// fail to build for the box.

#include <stddef.h>
#include <stdint.h>

#include <map>
#include <string>
#include <vector>

namespace admingate {

constexpr size_t kMaxSessions = 4;   // grown-ups signed in at once
constexpr size_t kMaxTracked = 16;   // phones whose wrong guesses we remember
constexpr uint32_t kForgetTriesAfterMs = 60UL * 60 * 1000;  // an hour of quiet wipes the slate

// How long to refuse PIN attempts after `wrongInARow` wrong ones in a row from
// one phone (1 = the first mistake). 0 = let it try again straight away.
typedef uint32_t (*LockoutFn)(int wrongInARow);

// Same bytes, compared in a time that doesn't depend on where they first
// differ - so how long a wrong guess takes gives nothing away.
bool sameSecret(const std::string& a, const std::string& b);

struct Login {
  enum Result { Ok, WrongPin, LockedOut, Disabled };
  Result result;
  std::string token;  // when Ok
  uint32_t waitMs;    // when LockedOut, or a WrongPin that started a lockout
};

class Gate {
 public:
  // pin "" switches the console off entirely. A session ends after
  // idleLimitMs with no requests.
  Gate(const std::string& pin, LockoutFn lockout, uint32_t idleLimitMs);

  bool enabled() const { return !pin_.empty(); }

  // `who` identifies the phone (its IP). `random16` must be 16 fresh random
  // bytes: the box passes hardware randomness, the tests pass fixed bytes.
  // While a phone is locked out its guess isn't even looked at.
  Login login(const std::string& attempt, uint32_t who, uint32_t nowMs, const uint8_t random16[16]);

  // Is this a live session? A yes also counts as activity and keeps it open.
  bool check(const std::string& token, uint32_t nowMs);
  void logout(const std::string& token);

 private:
  struct Session {
    std::string token;
    uint32_t lastUsedMs;
  };
  struct Tries {
    int wrongInARow;
    bool locked;
    uint32_t lockedUntilMs;
    uint32_t lastMs;
  };

  void forgetOld(uint32_t nowMs);
  Tries& tracked(uint32_t who, uint32_t nowMs);

  std::string pin_;
  LockoutFn lockout_;
  uint32_t idleLimitMs_;
  std::vector<Session> sessions_;
  std::map<uint32_t, Tries> tries_;
};

}  // namespace admingate
