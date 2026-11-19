// Run on the PC, no board needed:  pio test -e native

#include <chat_text.h>
#include <unity.h>

using chattext::cleanMessage;
using chattext::parseDice;

void setUp() {}
void tearDown() {}

void test_clean_trims_and_replaces_control_chars() {
  TEST_ASSERT_EQUAL_STRING("hi there", cleanMessage("  hi\nthere\t ", 100).c_str());
  TEST_ASSERT_EQUAL_STRING("", cleanMessage(" \r\n ", 100).c_str());
}

void test_clean_keeps_short_utf8_intact() {
  TEST_ASSERT_EQUAL_STRING("s'mores \xF0\x9F\x94\xA5", cleanMessage("s'mores \xF0\x9F\x94\xA5", 100).c_str());
}

void test_clean_never_splits_an_emoji() {
  // "ab" + fire emoji (4 bytes) = 6 bytes; a 4-byte limit must drop the whole emoji.
  TEST_ASSERT_EQUAL_STRING("ab", cleanMessage("ab\xF0\x9F\x94\xA5", 4).c_str());
  TEST_ASSERT_EQUAL_STRING("ab\xF0\x9F\x94\xA5", cleanMessage("ab\xF0\x9F\x94\xA5" "cd", 6).c_str());
}

void test_clean_truncates_plain_ascii() {
  TEST_ASSERT_EQUAL_STRING("abc", cleanMessage("abcdef", 3).c_str());
}

void test_dice_defaults_and_forms() {
  int n = 0, s = 0;
  TEST_ASSERT_TRUE(parseDice("", n, s));
  TEST_ASSERT_EQUAL_INT(1, n);
  TEST_ASSERT_EQUAL_INT(6, s);
  TEST_ASSERT_TRUE(parseDice("d20", n, s));
  TEST_ASSERT_EQUAL_INT(1, n);
  TEST_ASSERT_EQUAL_INT(20, s);
  TEST_ASSERT_TRUE(parseDice(" 3D6 ", n, s));
  TEST_ASSERT_EQUAL_INT(3, n);
  TEST_ASSERT_EQUAL_INT(6, s);
}

void test_dice_rejects_nonsense_and_limits() {
  int n = 0, s = 0;
  TEST_ASSERT_FALSE(parseDice("banana", n, s));
  TEST_ASSERT_FALSE(parseDice("2d", n, s));
  TEST_ASSERT_FALSE(parseDice("0d6", n, s));
  TEST_ASSERT_FALSE(parseDice("11d6", n, s));
  TEST_ASSERT_FALSE(parseDice("1d1", n, s));
  TEST_ASSERT_FALSE(parseDice("1d1001", n, s));
  TEST_ASSERT_FALSE(parseDice("-1d6", n, s));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_clean_trims_and_replaces_control_chars);
  RUN_TEST(test_clean_keeps_short_utf8_intact);
  RUN_TEST(test_clean_never_splits_an_emoji);
  RUN_TEST(test_clean_truncates_plain_ascii);
  RUN_TEST(test_dice_defaults_and_forms);
  RUN_TEST(test_dice_rejects_nonsense_and_limits);
  return UNITY_END();
}
