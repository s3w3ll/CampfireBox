#include "admin_gate.h"

namespace admingate {

namespace {

// millis() wraps every ~49 days; unsigned subtraction gets "how long since"
// right across the wrap, and the cast gets "how long until" right too.
bool stillAhead(uint32_t when, uint32_t nowMs) { return static_cast<int32_t>(when - nowMs) > 0; }

std::string hex(const uint8_t* bytes, size_t n) {
  static const char digits[] = "0123456789abcdef";
  std::string out;
  for (size_t i = 0; i < n; i++) {
    out += digits[bytes[i] >> 4];
    out += digits[bytes[i] & 0x0F];
  }
  return out;
}

}  // namespace

bool sameSecret(const std::string& a, const std::string& b) {
  unsigned char diff = a.size() != b.size() ? 1 : 0;
  const size_t n = a.size() > b.size() ? a.size() : b.size();
  for (size_t i = 0; i < n; i++) {
    const unsigned char x = i < a.size() ? static_cast<unsigned char>(a[i]) : 0;
    const unsigned char y = i < b.size() ? static_cast<unsigned char>(b[i]) : 0;
    diff |= x ^ y;
  }
  return diff == 0;
}

Gate::Gate(const std::string& pin, LockoutFn lockout, uint32_t idleLimitMs)
    : pin_(pin), lockout_(lockout), idleLimitMs_(idleLimitMs) {}

void Gate::forgetOld(uint32_t nowMs) {
  for (size_t i = 0; i < sessions_.size();) {
    if (nowMs - sessions_[i].lastUsedMs >= idleLimitMs_) sessions_.erase(sessions_.begin() + i);
    else i++;
  }
  for (std::map<uint32_t, Tries>::iterator it = tries_.begin(); it != tries_.end();) {
    const Tries& t = it->second;
    const bool lockedNow = t.locked && stillAhead(t.lockedUntilMs, nowMs);
    if (!lockedNow && nowMs - t.lastMs >= kForgetTriesAfterMs) tries_.erase(it++);
    else ++it;
  }
}

Gate::Tries& Gate::tracked(uint32_t who, uint32_t nowMs) {
  std::map<uint32_t, Tries>::iterator it = tries_.find(who);
  if (it != tries_.end()) return it->second;
  if (tries_.size() >= kMaxTracked) {
    // Make room by forgetting the phone we heard from longest ago.
    std::map<uint32_t, Tries>::iterator oldest = tries_.begin();
    for (it = tries_.begin(); it != tries_.end(); ++it)
      if (nowMs - it->second.lastMs > nowMs - oldest->second.lastMs) oldest = it;
    tries_.erase(oldest);
  }
  Tries fresh = {0, false, 0, nowMs};
  return tries_[who] = fresh;
}

Login Gate::login(const std::string& attempt, uint32_t who, uint32_t nowMs,
                  const uint8_t random16[16]) {
  Login out = {Login::Disabled, std::string(), 0};
  if (!enabled()) return out;
  forgetOld(nowMs);

  Tries& t = tracked(who, nowMs);
  t.lastMs = nowMs;
  if (t.locked && stillAhead(t.lockedUntilMs, nowMs)) {
    out.result = Login::LockedOut;
    out.waitMs = t.lockedUntilMs - nowMs;
    return out;  // not even looked at: guessing faster doesn't help
  }
  t.locked = false;

  if (!sameSecret(attempt, pin_)) {
    t.wrongInARow++;
    const uint32_t wait = lockout_ ? lockout_(t.wrongInARow) : 0;
    if (wait > 0) {
      t.locked = true;
      t.lockedUntilMs = nowMs + wait;
    }
    out.result = Login::WrongPin;
    out.waitMs = wait;
    return out;
  }

  tries_.erase(who);  // the right PIN clears the slate
  if (sessions_.size() >= kMaxSessions) {
    size_t idle = 0;  // make room by signing out whoever's been quiet longest
    for (size_t i = 1; i < sessions_.size(); i++)
      if (nowMs - sessions_[i].lastUsedMs > nowMs - sessions_[idle].lastUsedMs) idle = i;
    sessions_.erase(sessions_.begin() + idle);
  }
  Session s = {hex(random16, 16), nowMs};
  sessions_.push_back(s);
  out.result = Login::Ok;
  out.token = s.token;
  return out;
}

bool Gate::check(const std::string& token, uint32_t nowMs) {
  if (token.empty()) return false;
  forgetOld(nowMs);
  for (size_t i = 0; i < sessions_.size(); i++) {
    if (sameSecret(token, sessions_[i].token)) {
      sessions_[i].lastUsedMs = nowMs;
      return true;
    }
  }
  return false;
}

void Gate::logout(const std::string& token) {
  for (size_t i = 0; i < sessions_.size(); i++) {
    if (sameSecret(token, sessions_[i].token)) {
      sessions_.erase(sessions_.begin() + i);
      return;
    }
  }
}

}  // namespace admingate
