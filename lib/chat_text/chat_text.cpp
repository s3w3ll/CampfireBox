#include "chat_text.h"

namespace chattext {

namespace {

std::string trimSpaces(const std::string& s) {
  const size_t b = s.find_first_not_of(' ');
  if (b == std::string::npos) return "";
  const size_t e = s.find_last_not_of(' ');
  return s.substr(b, e - b + 1);
}

bool isContinuationByte(char c) { return (static_cast<unsigned char>(c) & 0xC0) == 0x80; }

bool parseSmallNumber(const std::string& s, int& out) {
  if (s.empty() || s.size() > 4) return false;
  int v = 0;
  for (char c : s) {
    if (c < '0' || c > '9') return false;
    v = v * 10 + (c - '0');
  }
  out = v;
  return true;
}

}  // namespace

std::string cleanMessage(const std::string& raw, size_t maxBytes) {
  std::string out;
  out.reserve(raw.size());
  for (char c : raw) {
    const unsigned char u = static_cast<unsigned char>(c);
    out.push_back(u < 0x20 || u == 0x7F ? ' ' : c);
  }
  out = trimSpaces(out);
  if (out.size() > maxBytes) {
    // If the first byte we'd drop is the middle of a character, back up to
    // that character's first byte and drop the whole character.
    size_t cut = maxBytes;
    while (cut > 0 && isContinuationByte(out[cut])) cut--;
    out = trimSpaces(out.substr(0, cut));
  }
  return out;
}

bool parseDice(const std::string& arg, int& count, int& sides) {
  std::string s = trimSpaces(arg);
  for (char& c : s) {
    if (c == 'D') c = 'd';
  }
  if (s.empty()) {
    count = 1;
    sides = 6;
    return true;
  }
  const size_t d = s.find('d');
  if (d == std::string::npos) return false;

  int n = 1;
  int m = 0;
  const std::string before = s.substr(0, d);
  if (!before.empty() && !parseSmallNumber(before, n)) return false;
  if (!parseSmallNumber(s.substr(d + 1), m)) return false;
  if (n < 1 || n > kMaxDice || m < 2 || m > kMaxSides) return false;

  count = n;
  sides = m;
  return true;
}

}  // namespace chattext
