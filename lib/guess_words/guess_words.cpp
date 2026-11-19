#include "guess_words.h"

#include <algorithm>
#include <cstdlib>

namespace guess {

namespace {

std::string withoutSpaces(const std::string& s) {
  std::string out;
  for (char c : s)
    if (c != ' ') out += c;
  return out;
}

}  // namespace

std::string normalize(const std::string& s) {
  std::string out;
  bool gap = false;
  for (unsigned char c : s) {
    if (c >= 'A' && c <= 'Z') c = static_cast<unsigned char>(c - 'A' + 'a');
    const bool keep = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
    if (!keep) {
      gap = !out.empty();
      continue;
    }
    if (gap) out += ' ';
    gap = false;
    out += static_cast<char>(c);
  }
  return out;
}

bool isCorrect(const std::string& guessText, const std::string& word) {
  const std::string g = withoutSpaces(normalize(guessText));
  return !g.empty() && g == withoutSpaces(normalize(word));
}

int editDistance(const std::string& a, const std::string& b, int cap) {
  const int n = static_cast<int>(a.size()), m = static_cast<int>(b.size());
  if (std::abs(n - m) > cap) return cap + 1;
  // Two rows of the classic table are enough.
  std::vector<int> prev(m + 1), cur(m + 1);
  for (int j = 0; j <= m; j++) prev[j] = j;
  for (int i = 1; i <= n; i++) {
    cur[0] = i;
    int rowBest = cur[0];
    for (int j = 1; j <= m; j++) {
      const int change = prev[j - 1] + (a[i - 1] == b[j - 1] ? 0 : 1);
      cur[j] = std::min({change, prev[j] + 1, cur[j - 1] + 1});
      rowBest = std::min(rowBest, cur[j]);
    }
    if (rowBest > cap) return cap + 1;  // can only get worse from here
    std::swap(prev, cur);
  }
  return std::min(prev[m], cap + 1);
}

bool isClose(const std::string& guessText, const std::string& word) {
  const std::string g = withoutSpaces(normalize(guessText));
  const std::string w = withoutSpaces(normalize(word));
  if (g.empty() || g == w || w.size() < 4) return false;
  const int allowed = w.size() >= 8 ? 2 : 1;
  return editDistance(g, w, allowed) <= allowed;
}

std::string mask(const std::string& word, const std::vector<bool>& revealed) {
  std::string out = word;
  for (size_t i = 0; i < out.size(); i++) {
    if (out[i] == ' ') continue;
    if (i >= revealed.size() || !revealed[i]) out[i] = '_';
  }
  return out;
}

const char* const kWords[] = {
    // camp
    "tent", "campfire", "marshmallow", "canoe", "kayak", "paddle", "lantern", "flashlight",
    "compass", "map", "backpack", "sleeping bag", "hammock", "axe", "rope", "kettle",
    "frying pan", "sausage", "hot dog", "firewood", "log", "pine tree", "pine cone",
    "mountain", "river", "lake", "waterfall", "bridge", "trail", "boot", "binoculars",
    "fishing rod", "worm", "tent peg", "tree house", "picnic", "campervan", "bicycle",
    // night & weather
    "moon", "star", "shooting star", "cloud", "rain", "lightning", "rainbow", "sun",
    "snowman", "umbrella", "tornado", "volcano",
    // animals
    "bear", "owl", "fox", "wolf", "deer", "moose", "squirrel", "raccoon", "hedgehog",
    "rabbit", "frog", "snail", "spider", "bee", "butterfly", "ladybug", "firefly",
    "mosquito", "fish", "duck", "eagle", "bat", "snake", "turtle", "penguin", "whale",
    "shark", "octopus", "crab", "elephant", "giraffe", "lion", "monkey", "cat", "dog",
    "horse", "cow", "pig", "chicken", "dinosaur", "unicorn", "dragon",
    // food
    "pizza", "banana", "apple", "pineapple", "ice cream", "cake", "pancake", "popcorn",
    "egg", "carrot", "mushroom", "cheese", "sandwich", "watermelon", "cookie",
    // things
    "guitar", "drum", "trumpet", "clock", "key", "book", "phone", "camera", "glasses",
    "sunglasses", "hat", "crown", "sock", "glove", "scarf", "kite", "balloon", "rocket",
    "robot", "ghost", "castle", "house", "ladder", "door", "chair", "bed", "toothbrush",
    "bucket", "shovel", "anchor", "boat", "pirate", "treasure", "sword", "shield",
    "island", "beach", "shell", "cactus", "flower", "leaf", "car", "train", "airplane",
    "helicopter", "light bulb", "candle", "magnet", "scissors", "envelope", "gift",
};
const size_t kWordCount = sizeof(kWords) / sizeof(kWords[0]);

}  // namespace guess
