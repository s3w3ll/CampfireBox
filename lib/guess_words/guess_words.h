#pragma once

// Draw & guess word helpers - pure C++ (std::string), unit-tested on the PC.

#include <stddef.h>

#include <string>
#include <vector>

namespace guess {

// Lowercase ASCII letters and digits only; any run of other characters
// becomes one space; trimmed. "  Sleeping-Bag!! " -> "sleeping bag".
std::string normalize(const std::string& s);

// Right answer? Case, punctuation and spacing don't matter, so
// "Sleeping bag", "sleepingbag" and "SLEEPING-BAG" all count.
bool isCorrect(const std::string& guess, const std::string& word);

// Wrong, but nearly: within 1 typo for words of 4+ letters, 2 typos for
// 8+ letters ("tents" for "tent", "marshmalow"). Short words never count,
// otherwise "cat" would be "close" to "car", "hat", "bat"...
bool isClose(const std::string& guess, const std::string& word);

// Levenshtein distance (insert / delete / change one character), but stops
// counting at `cap` - we only care whether it's small.
int editDistance(const std::string& a, const std::string& b, int cap);

// What guessers see: letters hidden as '_' unless revealed[i], spaces kept.
// "hot dog" with h and d revealed -> "h__ d__".
std::string mask(const std::string& word, const std::vector<bool>& revealed);

// The built-in word list: lowercase, easy to draw, camp-flavoured.
extern const char* const kWords[];
extern const size_t kWordCount;

}  // namespace guess
