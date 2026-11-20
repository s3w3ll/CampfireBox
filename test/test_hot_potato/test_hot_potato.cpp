// Run on the PC, no board needed:  pio test -e native

#include <hot_potato.h>
#include <unity.h>

using potato::Game;
using potato::kNobody;
using potato::PassResult;
using potato::Phase;

void setUp() {}
void tearDown() {}

void test_start_needs_two_players_and_a_real_first_holder() {
  Game g;
  TEST_ASSERT_FALSE(g.start(1, 0, 0, 1000));
  TEST_ASSERT_FALSE(g.start(3, 3, 0, 1000));
  TEST_ASSERT_FALSE(g.start(3, 0, 0, 0));
  TEST_ASSERT_EQUAL((int)Phase::Lobby, (int)g.phase());
  TEST_ASSERT_TRUE(g.start(3, 2, 0, 1000));
  TEST_ASSERT_EQUAL((int)Phase::Live, (int)g.phase());
  TEST_ASSERT_EQUAL_INT(2, g.holder());
  TEST_ASSERT_EQUAL_INT(1, g.round());
  TEST_ASSERT_EQUAL_INT(3, g.aliveCount());
  TEST_ASSERT_FALSE(g.start(3, 0, 0, 1000));  // already running
}

void test_only_the_holder_passes_and_only_to_someone_still_in() {
  Game g;
  g.start(3, 0, 0, 10000);
  TEST_ASSERT_EQUAL((int)PassResult::NotHolding, (int)g.pass(1, 2, 10));
  TEST_ASSERT_EQUAL((int)PassResult::BadTarget, (int)g.pass(0, 0, 10));
  TEST_ASSERT_EQUAL((int)PassResult::BadTarget, (int)g.pass(0, 3, 10));
  TEST_ASSERT_EQUAL((int)PassResult::BadTarget, (int)g.pass(0, -1, 10));
  TEST_ASSERT_EQUAL((int)PassResult::Ok, (int)g.pass(0, 2, 10));
  TEST_ASSERT_EQUAL_INT(2, g.holder());
  TEST_ASSERT_EQUAL((int)PassResult::Ok, (int)g.pass(2, 0, 20));  // passing straight back is fine
  TEST_ASSERT_EQUAL_INT(2, g.passes());
}

void test_fuse_burns_the_holder() {
  Game g;
  g.start(3, 0, 1000, 5000);
  g.pass(0, 1, 2000);
  TEST_ASSERT_FALSE(g.tick(5999));
  TEST_ASSERT_TRUE(g.tick(6000));
  TEST_ASSERT_EQUAL((int)Phase::Boom, (int)g.phase());
  TEST_ASSERT_EQUAL_INT(1, g.burned());
  TEST_ASSERT_FALSE(g.alive(1));
  TEST_ASSERT_EQUAL_INT(kNobody, g.holder());
  TEST_ASSERT_FALSE(g.tick(7000));  // only once
}

void test_a_pass_after_the_fuse_ran_out_is_too_late() {
  Game g;
  g.start(2, 0, 0, 3000);
  // tick() hasn't run yet, but the box's clock says it's over.
  TEST_ASSERT_EQUAL((int)PassResult::NotLive, (int)g.pass(0, 1, 3000));
  TEST_ASSERT_TRUE(g.tick(3000));
  TEST_ASSERT_EQUAL_INT(0, g.burned());
}

void test_burned_players_cant_be_passed_to_and_last_one_left_wins() {
  Game g;
  g.start(3, 0, 0, 1000);
  g.tick(1000);  // player 0 burned
  TEST_ASSERT_FALSE(g.nextRound(0, 2000, 1000));  // can't start with someone who's out
  TEST_ASSERT_TRUE(g.nextRound(1, 2000, 1000));
  TEST_ASSERT_EQUAL_INT(2, g.round());
  TEST_ASSERT_EQUAL((int)PassResult::BadTarget, (int)g.pass(1, 0, 2100));
  TEST_ASSERT_EQUAL((int)PassResult::Ok, (int)g.pass(1, 2, 2100));
  TEST_ASSERT_TRUE(g.tick(3000));  // player 2 burned
  TEST_ASSERT_EQUAL((int)Phase::Over, (int)g.phase());
  TEST_ASSERT_EQUAL_INT(1, g.winner());
  TEST_ASSERT_FALSE(g.nextRound(1, 4000, 1000));
}

void test_heat_rises_at_half_and_four_fifths() {
  Game g;
  TEST_ASSERT_EQUAL_INT(0, g.heat(0));
  g.start(2, 0, 100, 1000);
  TEST_ASSERT_EQUAL_INT(1, g.heat(100));
  TEST_ASSERT_EQUAL_INT(1, g.heat(599));
  TEST_ASSERT_EQUAL_INT(2, g.heat(600));
  TEST_ASSERT_EQUAL_INT(2, g.heat(899));
  TEST_ASSERT_EQUAL_INT(3, g.heat(900));
  g.tick(1100);
  TEST_ASSERT_EQUAL_INT(0, g.heat(1100));
}

void test_clock_wrapping_around_does_not_set_it_off_early() {
  Game g;
  const uint32_t nearWrap = 0xFFFFFF00u;
  g.start(2, 0, nearWrap, 1000);
  TEST_ASSERT_FALSE(g.tick(nearWrap + 500));  // wraps past zero
  TEST_ASSERT_EQUAL_INT(1, g.heat(nearWrap + 100));
  TEST_ASSERT_TRUE(g.tick(nearWrap + 1000));
}

void test_play_again_after_a_win_starts_fresh() {
  Game g;
  g.start(2, 0, 0, 1000);
  g.tick(1000);
  TEST_ASSERT_EQUAL((int)Phase::Over, (int)g.phase());
  TEST_ASSERT_TRUE(g.start(4, 3, 5000, 1000));
  TEST_ASSERT_EQUAL_INT(4, g.aliveCount());
  TEST_ASSERT_EQUAL_INT(1, g.round());
  TEST_ASSERT_EQUAL_INT(kNobody, g.winner());
  TEST_ASSERT_EQUAL_INT(kNobody, g.burned());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_start_needs_two_players_and_a_real_first_holder);
  RUN_TEST(test_only_the_holder_passes_and_only_to_someone_still_in);
  RUN_TEST(test_fuse_burns_the_holder);
  RUN_TEST(test_a_pass_after_the_fuse_ran_out_is_too_late);
  RUN_TEST(test_burned_players_cant_be_passed_to_and_last_one_left_wins);
  RUN_TEST(test_heat_rises_at_half_and_four_fifths);
  RUN_TEST(test_clock_wrapping_around_does_not_set_it_off_early);
  RUN_TEST(test_play_again_after_a_win_starts_fresh);
  return UNITY_END();
}
