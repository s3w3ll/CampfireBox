#pragma once

// Chat text helpers - pure C++ (std::string), unit-tested on the PC.

#include <stddef.h>

#include <string>

namespace chattext {

constexpr int kMaxDice = 10;
constexpr int kMaxSides = 1000;

// Control characters (newlines, tabs, ...) become spaces, ends are trimmed,
// and the result is cut to at most maxBytes WITHOUT splitting a multi-byte
// UTF-8 character (so an emoji is never chopped in half).
std::string cleanMessage(const std::string& raw, size_t maxBytes);

// Dice notation for /roll: ""->1d6, "d20"->1d20, "2d6"->2d6 (case-insensitive).
// Returns false for anything else or out-of-range values.
bool parseDice(const std::string& arg, int& count, int& sides);

}  // namespace chattext
