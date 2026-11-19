// Run on the PC, no board needed:  pio test -e native

#include <snakes_ladders.h>
#include <unity.h>

using snl::Game;
using snl::Move;
using snl::MoveKind;

static int stayPut(int pos, int) { return pos; }
static int bounceBack(int pos, int roll) { return snl::kLast - (pos + roll - snl::kLast); }
static int wayOff(int, int) { return 500; }

void setUp() {}
void tearDown() {}

void test_board_layout_is_sane() {
  for (int i = 0; i < snl::kJumpCount; i++) {
    const snl::Jump& j = snl::kJumps[i];
    TEST_ASSERT_TRUE(j.from > 1 && j.from < snl::kLast);
    TEST_ASSERT_TRUE(j.to >= 1 && j.to <= snl::kLast);
    TEST_ASSERT_NOT_EQUAL(j.from, j.to);
    // No chains: a jump never lands on the start of another jump.
    TEST_ASSERT_EQUAL_INT(j.to, snl::jumpFrom(j.to));
    for (int k = i + 1; k < snl::kJumpCount; k++) TEST_ASSERT_NOT_EQUAL(j.from, snl::kJumps[k].from);
  }
}

void test_first_roll_from_off_the_board() {
  Game g(stayPut, false);
  g.reset(2);
  const Move m = g.roll(3);
  TEST_ASSERT_EQUAL_INT(0, m.from);
  TEST_ASSERT_EQUAL_INT(3, m.to);
  TEST_ASSERT_EQUAL((int)MoveKind::Normal, (int)m.kind);
  TEST_ASSERT_EQUAL_INT(1, g.turn());
}

void test_ladder_climbs_and_snake_slides() {
  Game g(stayPut, false);
  g.reset(2);
  Move m = g.roll(4);  // player 0: 0 -> 4, ladder to 25
  TEST_ASSERT_EQUAL((int)MoveKind::Ladder, (int)m.kind);
  TEST_ASSERT_EQUAL_INT(4, m.landed);
  TEST_ASSERT_EQUAL_INT(25, m.to);
  g.roll(1);            // player 1: 0 -> 1
  m = g.roll(2);        // player 0: 25 -> 27, snake to 5
  TEST_ASSERT_EQUAL((int)MoveKind::Snake, (int)m.kind);
  TEST_ASSERT_EQUAL_INT(27, m.landed);
  TEST_ASSERT_EQUAL_INT(5, m.to);
  TEST_ASSERT_EQUAL_INT(5, g.position(0));
}

// Walks player 0 to `square` in a one-player game, stepping around any
// ladder or snake so it arrives exactly.
static void walkTo(Game& g, int square) {
  g.reset(1);
  while (g.position(0) < square) {
    const int left = square - g.position(0);
    int step = left >= 6 ? 6 : left;
    while (step > 1 && snl::jumpFrom(g.position(0) + step) != g.position(0) + step) step--;
    g.roll(step);
    TEST_ASSERT_TRUE_MESSAGE(g.position(0) <= square, "walkTo overshot");
  }
}

void test_overshoot_uses_the_rule() {
  Game stay(stayPut, false);
  walkTo(stay, 98);
  TEST_ASSERT_EQUAL_INT(98, stay.position(0));
  Move m = stay.roll(5);
  TEST_ASSERT_TRUE(m.overshot);
  TEST_ASSERT_EQUAL_INT(98, m.to);
  TEST_ASSERT_FALSE(m.won);

  Game bounce(bounceBack, false);
  walkTo(bounce, 98);
  m = bounce.roll(4);  // 98 + 4 = 102 -> back to 98
  TEST_ASSERT_TRUE(m.overshot);
  TEST_ASSERT_EQUAL_INT(98, m.landed);
  m = bounce.roll(3);  // 98 + 3 = 101 -> back to 99, which is a snake to 41
  TEST_ASSERT_EQUAL_INT(99, m.landed);
  TEST_ASSERT_EQUAL((int)MoveKind::Snake, (int)m.kind);
  TEST_ASSERT_EQUAL_INT(41, m.to);
}

void test_rule_result_is_clamped() {
  Game g(wayOff, false);
  walkTo(g, 97);
  const Move m = g.roll(6);
  TEST_ASSERT_EQUAL_INT(100, m.to);
  TEST_ASSERT_TRUE(m.won);
}

void test_exact_roll_wins_and_game_ends() {
  Game g(stayPut, false);
  walkTo(g, 98);
  const Move m = g.roll(2);
  TEST_ASSERT_TRUE(m.won);
  TEST_ASSERT_EQUAL_INT(0, g.winner());
  TEST_ASSERT_TRUE(g.over());
}

void test_six_rolls_again_only_when_enabled() {
  Game plain(stayPut, false);
  plain.reset(2);
  TEST_ASSERT_FALSE(plain.roll(6).again);
  TEST_ASSERT_EQUAL_INT(1, plain.turn());

  Game six(stayPut, true);
  six.reset(2);
  TEST_ASSERT_TRUE(six.roll(6).again);
  TEST_ASSERT_EQUAL_INT(0, six.turn());
  TEST_ASSERT_FALSE(six.roll(3).again);
  TEST_ASSERT_EQUAL_INT(1, six.turn());
}

void test_remove_player_keeps_turn_order() {
  Game g(stayPut, false);
  g.reset(4);
  g.roll(1);  // 0
  g.roll(2);  // 1 -> now player 2's turn
  TEST_ASSERT_EQUAL_INT(2, g.turn());
  g.removePlayer(0);  // everyone shifts down; the same person (was 2) is up
  TEST_ASSERT_EQUAL_INT(3, g.playerCount());
  TEST_ASSERT_EQUAL_INT(1, g.turn());
  TEST_ASSERT_EQUAL_INT(2, g.position(0));  // old player 1
  g.removePlayer(2);  // the last player; still player 1's turn
  TEST_ASSERT_EQUAL_INT(1, g.turn());
  g.removePlayer(1);  // the current player leaves: the next one is up
  TEST_ASSERT_EQUAL_INT(1, g.playerCount());
  TEST_ASSERT_EQUAL_INT(0, g.turn());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_board_layout_is_sane);
  RUN_TEST(test_first_roll_from_off_the_board);
  RUN_TEST(test_ladder_climbs_and_snake_slides);
  RUN_TEST(test_overshoot_uses_the_rule);
  RUN_TEST(test_rule_result_is_clamped);
  RUN_TEST(test_exact_roll_wins_and_game_ends);
  RUN_TEST(test_six_rolls_again_only_when_enabled);
  RUN_TEST(test_remove_player_keeps_turn_order);
  return UNITY_END();
}
