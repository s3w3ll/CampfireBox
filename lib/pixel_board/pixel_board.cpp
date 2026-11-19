#include "pixel_board.h"

#include <string.h>

namespace pixels {

namespace {

const char kHex[] = "0123456789abcdef";
const uint8_t kMagic[4] = {'P', 'X', 'B', '1'};

uint16_t packChange(int index, uint8_t color) {
  return static_cast<uint16_t>(index | (color << 10));
}
int changeIndex(uint16_t change) { return change & 0x3FF; }
uint8_t changeColor(uint16_t change) { return static_cast<uint8_t>(change >> 10); }

std::string toHex(const uint8_t* values, int count) {
  std::string out(count, '0');
  for (int i = 0; i < count; i++) out[i] = kHex[values[i] & 0x0F];
  return out;
}

}  // namespace

void Board::clear() {
  memset(pixels_, 0, sizeof pixels_);
  memset(base_, 0, sizeof base_);
  log_.clear();
}

uint8_t Board::get(int index) const {
  return (index >= 0 && index < kPixels) ? pixels_[index] : 0;
}

bool Board::set(int index, uint8_t color) {
  if (index < 0 || index >= kPixels || color >= kColors) return false;
  if (pixels_[index] == color) return false;
  pixels_[index] = color;
  log_.push_back(packChange(index, color));

  if (log_.size() > kMaxLog) {
    // Fold the oldest changes into the base picture to make room.
    for (size_t i = 0; i < kFoldCount; i++) {
      base_[changeIndex(log_[i])] = changeColor(log_[i]);
    }
    log_.erase(log_.begin(), log_.begin() + kFoldCount);
  }
  return true;
}

std::string Board::pixelsHex() const { return toHex(pixels_, kPixels); }
std::string Board::baseHex() const { return toHex(base_, kPixels); }

std::string Board::logHex() const {
  std::string out;
  out.reserve(log_.size() * 4);
  for (uint16_t c : log_) {
    out += kHex[(c >> 12) & 0xF];
    out += kHex[(c >> 8) & 0xF];
    out += kHex[(c >> 4) & 0xF];
    out += kHex[c & 0xF];
  }
  return out;
}

std::vector<uint8_t> Board::serialize() const {
  std::vector<uint8_t> out(kMagic, kMagic + 4);
  for (int i = 0; i < kPixels; i += 2) {
    out.push_back(static_cast<uint8_t>(base_[i] << 4 | base_[i + 1]));
  }
  const uint16_t n = static_cast<uint16_t>(log_.size());
  out.push_back(n & 0xFF);
  out.push_back(n >> 8);
  for (uint16_t c : log_) {
    out.push_back(c & 0xFF);
    out.push_back(c >> 8);
  }
  return out;
}

bool Board::deserialize(const uint8_t* data, size_t len) {
  const size_t header = 4 + kPixels / 2 + 2;
  if (len < header || memcmp(data, kMagic, 4) != 0) return false;
  const uint8_t* p = data + 4;

  uint8_t base[kPixels];
  for (int i = 0; i < kPixels; i += 2) {
    base[i] = *p >> 4;
    base[i + 1] = *p & 0x0F;
    p++;
  }
  const size_t n = p[0] | (p[1] << 8);
  p += 2;
  if (n > kMaxLog || len != header + n * 2) return false;

  std::vector<uint16_t> log;
  log.reserve(n);
  for (size_t i = 0; i < n; i++, p += 2) {
    const uint16_t c = static_cast<uint16_t>(p[0] | (p[1] << 8));
    if (changeIndex(c) >= kPixels) return false;
    log.push_back(c);
  }

  // All checks passed - rebuild the picture by replaying the log on the base.
  memcpy(base_, base, sizeof base_);
  memcpy(pixels_, base, sizeof pixels_);
  log_ = std::move(log);
  for (uint16_t c : log_) pixels_[changeIndex(c)] = changeColor(c);
  return true;
}

}  // namespace pixels
