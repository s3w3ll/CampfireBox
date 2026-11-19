// Run on the PC, no board needed:  pio test -e native

#include <guess_words.h>
#include <unity.h>

#include <set>
#include <string>

using namespace guess;

void setUp() {}
void tearDown() {}

void test_normalize() {
  TEST_ASSERT_EQUAL_STRING("sleeping bag", normalize("  Sleeping-Bag!! ").c_str());
  TEST_ASSERT_EQUAL_STRING("hot dog", normalize("HOT   dog").c_str());
  TEST_ASSERT_EQUAL_STRING("", normalize("?!  ").c_str());
  TEST_ASSERT_EQUAL_STRING("caf", normalize("caf\xc3\xa9").c_str());  // non-ASCII dropped
}

void test_correct_ignores_case_spacing_and_punctuation() {
  TEST_ASSERT_TRUE(isCorrect("Canoe", "canoe"));
  TEST_ASSERT_TRUE(isCorrect("  canoe! ", "canoe"));
  TEST_ASSERT_TRUE(isCorrect("sleepingbag", "sleeping bag"));
  TEST_ASSERT_TRUE(isCorrect("Sleeping-Bag", "sleeping bag"));
  TEST_ASSERT_FALSE(isCorrect("canoes", "canoe"));
  TEST_ASSERT_FALSE(isCorrect("", "canoe"));
  TEST_ASSERT_FALSE(isCorrect("!!!", "canoe"));
}

void test_close_guesses() {
  TEST_ASSERT_TRUE(isClose("tents", "tent"));             // one extra letter
  TEST_ASSERT_TRUE(isClose("canoo", "canoe"));            // one wrong letter
  TEST_ASSERT_TRUE(isClose("marshmalow", "marshmallow")); // long word: 1 of 2 allowed
  TEST_ASSERT_TRUE(isClose("marshmelow", "marshmallow")); // long word: 2 typos
  TEST_ASSERT_FALSE(isClose("marsh", "marshmallow"));
  TEST_ASSERT_FALSE(isClose("car", "cat"));               // short words never "close"
  TEST_ASSERT_FALSE(isClose("canoe", "canoe"));           // correct isn't "close"
  TEST_ASSERT_FALSE(isClose("kayak", "canoe"));
}

void test_edit_distance_caps() {
  TEST_ASSERT_EQUAL_INT(0, editDistance("abc", "abc", 2));
  TEST_ASSERT_EQUAL_INT(1, editDistance("abc", "abd", 2));
  TEST_ASSERT_EQUAL_INT(3, editDistance("kitten", "sitting", 2));  // real 3, capped at cap+1
  TEST_ASSERT_EQUAL_INT(2, editDistance("a", "abcdef", 1));        // length gap alone exceeds cap
}

void test_mask_keeps_spaces_and_revealed_letters() {
  TEST_ASSERT_EQUAL_STRING("_______", mask("lantern", {}).c_str());
  std::vector<bool> r(7, false);
  r[0] = true;
  r[4] = true;
  TEST_ASSERT_EQUAL_STRING("h__ d__", mask("hot dog", r).c_str());
}

void test_word_list_is_clean() {
  std::set<std::string> seen;
  for (size_t i = 0; i < kWordCount; i++) {
    const std::string w = kWords[i];
    TEST_ASSERT_EQUAL_STRING_MESSAGE(normalize(w).c_str(), w.c_str(), "word must be normalized");
    TEST_ASSERT_TRUE_MESSAGE(w.size() >= 3 && w.size() <= 14, w.c_str());
    TEST_ASSERT_TRUE_MESSAGE(seen.insert(w).second, ("duplicate: " + w).c_str());
  }
  TEST_ASSERT_TRUE(kWordCount >= 100);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_normalize);
  RUN_TEST(test_correct_ignores_case_spacing_and_punctuation);
  RUN_TEST(test_close_guesses);
  RUN_TEST(test_edit_distance_caps);
  RUN_TEST(test_mask_keeps_spaces_and_revealed_letters);
  RUN_TEST(test_word_list_is_clean);
  return UNITY_END();
}
