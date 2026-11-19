#pragma once

// Shared pixel board - pure C++, unit-tested on the PC.
//
// 32x32 pixels, 16 colours (the palette itself lives in the web page; the
// board only stores colour numbers 0-15, 0 = blank).
//
// Besides the current picture it keeps a log of every change, so phones can
// replay the night's artwork as a time-lapse. The log is capped: when it
// gets full, the oldest changes are "folded" into a base picture, so
// base + log always rebuilds the current board exactly.

#include <stddef.h>
#include <stdint.h>

#include <string>
#include <vector>

namespace pixels {

constexpr int kWidth = 32;
constexpr int kHeight = 32;
constexpr int kPixels = kWidth * kHeight;  // 1024
constexpr int kColors = 16;
constexpr size_t kMaxLog = 4000;   // changes kept for the time-lapse
constexpr size_t kFoldCount = 1000;  // folded into the base when full

class Board {
 public:
  Board() { clear(); }

  void clear();  // blank picture, empty time-lapse

  uint8_t get(int index) const;
  // false if out of range, bad colour, or already that colour.
  bool set(int index, uint8_t color);

  // One hex digit per pixel, row by row: 1024 chars of '0'-'f'.
  std::string pixelsHex() const;
  std::string baseHex() const;
  // 4 hex digits per change: (index | color << 10) as a 16-bit number.
  std::string logHex() const;
  size_t logSize() const { return log_.size(); }

  // Compact binary for flash: "PXB1", packed base, change count, changes.
  std::vector<uint8_t> serialize() const;
  // Rebuilds the board from serialize() output. Leaves the board unchanged
  // and returns false if the data is damaged.
  bool deserialize(const uint8_t* data, size_t len);

 private:
  uint8_t pixels_[kPixels];
  uint8_t base_[kPixels];
  std::vector<uint16_t> log_;
};

}  // namespace pixels
