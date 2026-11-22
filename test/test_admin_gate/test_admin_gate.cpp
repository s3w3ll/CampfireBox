// Run on the PC, no board needed:  pio test -e native

#include <admin_gate.h>
#include <unity.h>

using admingate::Gate;
using admingate::Login;
using admingate::sameSecret;

namespace {

const uint8_t kRandA[16] = {0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
                            0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF};
const uint32_t kIdle = 30000;  // sessions end after 30 s of quiet, in these tests
const uint32_t kPhoneA = 0x0204A8C0;  // 192.168.4.2, as the box stores it
const uint32_t kPhoneB = 0x0304A8C0;

// Tests get a lockout they can reason about: two free slips, then the
// number of wrong guesses in seconds (3 s after the 3rd, 4 s after the 4th...).
uint32_t lockoutForTests(int wrongInARow) { return wrongInARow < 3 ? 0 : wrongInARow * 1000u; }

uint8_t fresh[16];
const uint8_t* rnd(uint8_t seed) {  // distinct "random" bytes per call site
  for (int i = 0; i < 16; i++) fresh[i] = static_cast<uint8_t>(seed * 31 + i);
  return fresh;
}

}  // namespace

void setUp() {}
void tearDown() {}

void test_same_secret_compares_whole_strings() {
  TEST_ASSERT_TRUE(sameSecret("481736", "481736"));
  TEST_ASSERT_FALSE(sameSecret("481736", "481737"));
  TEST_ASSERT_FALSE(sameSecret("481736", "48173"));   // a prefix isn't enough
  TEST_ASSERT_FALSE(sameSecret("48173", "481736"));
  TEST_ASSERT_FALSE(sameSecret("", "481736"));
  TEST_ASSERT_TRUE(sameSecret("", ""));
}

void test_no_pin_means_switched_off() {
  Gate gate("", lockoutForTests, kIdle);
  TEST_ASSERT_FALSE(gate.enabled());
  TEST_ASSERT_EQUAL(Login::Disabled, gate.login("", kPhoneA, 1000, kRandA).result);
  TEST_ASSERT_FALSE(gate.check("", 1000));
}

void test_right_pin_opens_a_session() {
  Gate gate("481736", lockoutForTests, kIdle);
  const Login in = gate.login("481736", kPhoneA, 1000, kRandA);
  TEST_ASSERT_EQUAL(Login::Ok, in.result);
  TEST_ASSERT_EQUAL_STRING("00112233445566778899aabbccddeeff", in.token.c_str());
  TEST_ASSERT_TRUE(gate.check(in.token, 2000));
  TEST_ASSERT_FALSE(gate.check("00112233445566778899aabbccddeefe", 2000));  // one digit off
  TEST_ASSERT_FALSE(gate.check("", 2000));
}

void test_wrong_pin_gives_nothing() {
  Gate gate("481736", lockoutForTests, kIdle);
  const Login in = gate.login("123456", kPhoneA, 1000, kRandA);
  TEST_ASSERT_EQUAL(Login::WrongPin, in.result);
  TEST_ASSERT_TRUE(in.token.empty());
  TEST_ASSERT_EQUAL_UINT32(0, in.waitMs);  // a first slip is free
}

void test_lockout_ignores_even_the_right_pin_until_it_ends() {
  Gate gate("481736", lockoutForTests, kIdle);
  gate.login("1", kPhoneA, 1000, rnd(1));
  gate.login("2", kPhoneA, 1100, rnd(2));
  const Login third = gate.login("3", kPhoneA, 1200, rnd(3));
  TEST_ASSERT_EQUAL(Login::WrongPin, third.result);
  TEST_ASSERT_EQUAL_UINT32(3000, third.waitMs);

  // Locked: the right PIN isn't even looked at, so guessing faster can't help.
  const Login locked = gate.login("481736", kPhoneA, 2200, rnd(4));
  TEST_ASSERT_EQUAL(Login::LockedOut, locked.result);
  TEST_ASSERT_EQUAL_UINT32(2000, locked.waitMs);
  TEST_ASSERT_TRUE(locked.token.empty());

  TEST_ASSERT_EQUAL(Login::Ok, gate.login("481736", kPhoneA, 4200, rnd(5)).result);
}

void test_guesses_while_locked_dont_count() {
  Gate gate("481736", lockoutForTests, kIdle);
  gate.login("1", kPhoneA, 0, rnd(1));
  gate.login("2", kPhoneA, 0, rnd(2));
  gate.login("3", kPhoneA, 0, rnd(3));       // 3rd wrong: locked for 3 s
  for (int i = 0; i < 20; i++) gate.login("x", kPhoneA, 100 + i, rnd(4));  // hammering
  // Had those counted, the next wait would be 24 s. It's the 4th wrong guess.
  TEST_ASSERT_EQUAL_UINT32(4000, gate.login("4", kPhoneA, 3000, rnd(5)).waitMs);
}

void test_right_pin_resets_the_count() {
  Gate gate("481736", lockoutForTests, kIdle);
  gate.login("1", kPhoneA, 0, rnd(1));
  gate.login("2", kPhoneA, 0, rnd(2));
  TEST_ASSERT_EQUAL(Login::Ok, gate.login("481736", kPhoneA, 0, rnd(3)).result);
  TEST_ASSERT_EQUAL_UINT32(0, gate.login("1", kPhoneA, 0, rnd(4)).waitMs);  // free again
}

void test_lockout_is_per_phone() {
  Gate gate("481736", lockoutForTests, kIdle);
  for (int i = 0; i < 3; i++) gate.login("nope", kPhoneA, 0, rnd(i));
  TEST_ASSERT_EQUAL(Login::LockedOut, gate.login("481736", kPhoneA, 10, rnd(7)).result);
  // A kid hammering on one phone can't lock the grown-up out of theirs.
  TEST_ASSERT_EQUAL(Login::Ok, gate.login("481736", kPhoneB, 10, rnd(8)).result);
}

void test_session_slides_while_used_then_ends_when_idle() {
  Gate gate("481736", lockoutForTests, kIdle);
  const std::string token = gate.login("481736", kPhoneA, 0, kRandA).token;
  TEST_ASSERT_TRUE(gate.check(token, 29000));   // still open, and refreshed
  TEST_ASSERT_TRUE(gate.check(token, 58000));   // 29 s after the last use
  TEST_ASSERT_FALSE(gate.check(token, 88000));  // 30 s of quiet: over
  TEST_ASSERT_FALSE(gate.check(token, 88001));  // and it stays over
}

void test_session_survives_millis_wrapping_round() {
  Gate gate("481736", lockoutForTests, kIdle);
  const std::string token = gate.login("481736", kPhoneA, 0xFFFFF000u, kRandA).token;
  TEST_ASSERT_TRUE(gate.check(token, 0x00000100u));  // 4.3 s later, past the wrap
}

void test_lockout_survives_millis_wrapping_round() {
  Gate gate("481736", lockoutForTests, kIdle);
  for (int i = 0; i < 3; i++) gate.login("nope", kPhoneA, 0xFFFFFF00u, rnd(i));  // 3 s lock
  TEST_ASSERT_EQUAL(Login::LockedOut, gate.login("481736", kPhoneA, 0x00000100u, rnd(5)).result);
  TEST_ASSERT_EQUAL(Login::Ok, gate.login("481736", kPhoneA, 0x00000C00u, rnd(6)).result);
}

void test_fifth_session_signs_out_the_quietest() {
  Gate gate("481736", lockoutForTests, kIdle);
  std::string t[5];
  for (int i = 0; i < 4; i++) t[i] = gate.login("481736", kPhoneA, i * 100, rnd(i)).token;
  gate.check(t[0], 500);                        // t[0] used recently; t[1] is now quietest
  t[4] = gate.login("481736", kPhoneA, 600, rnd(9)).token;
  TEST_ASSERT_TRUE(gate.check(t[0], 700));
  TEST_ASSERT_FALSE(gate.check(t[1], 700));
  TEST_ASSERT_TRUE(gate.check(t[2], 700));
  TEST_ASSERT_TRUE(gate.check(t[3], 700));
  TEST_ASSERT_TRUE(gate.check(t[4], 700));
}

void test_logout_ends_only_that_session() {
  Gate gate("481736", lockoutForTests, kIdle);
  const std::string a = gate.login("481736", kPhoneA, 0, rnd(1)).token;
  const std::string b = gate.login("481736", kPhoneB, 0, rnd(2)).token;
  gate.logout(a);
  TEST_ASSERT_FALSE(gate.check(a, 10));
  TEST_ASSERT_TRUE(gate.check(b, 10));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_same_secret_compares_whole_strings);
  RUN_TEST(test_no_pin_means_switched_off);
  RUN_TEST(test_right_pin_opens_a_session);
  RUN_TEST(test_wrong_pin_gives_nothing);
  RUN_TEST(test_lockout_ignores_even_the_right_pin_until_it_ends);
  RUN_TEST(test_guesses_while_locked_dont_count);
  RUN_TEST(test_right_pin_resets_the_count);
  RUN_TEST(test_lockout_is_per_phone);
  RUN_TEST(test_session_slides_while_used_then_ends_when_idle);
  RUN_TEST(test_session_survives_millis_wrapping_round);
  RUN_TEST(test_lockout_survives_millis_wrapping_round);
  RUN_TEST(test_fifth_session_signs_out_the_quietest);
  RUN_TEST(test_logout_ends_only_that_session);
  return UNITY_END();
}
