// Run on the PC, no board needed:  pio test -e native

#include <fading_ttt.h>
#include <unity.h>

#include <initializer_list>

using fttt::Game;
using fttt::Mark;
using fttt::MoveResult;

// Plays cells alternately starting with X; fails the test on any rejected move.
static void playAll(Game& g, std::initializer_list<int> cells) {
  for (int c : cells) {
    TEST_ASSERT_EQUAL_INT((int)MoveResult::Ok, (int)g.play(g.turn(), c));
  }
}

void setUp() {}
void tearDown() {}

void test_turns_and_basic_rejections() {
  Game g;
  TEST_ASSERT_EQUAL((int)MoveResult::Ok, (int)g.play(Mark::X, 0));
  TEST_ASSERT_EQUAL((int)MoveResult::NotYourTurn, (int)g.play(Mark::X, 1));
  TEST_ASSERT_EQUAL((int)MoveResult::Occupied, (int)g.play(Mark::O, 0));
  TEST_ASSERT_EQUAL((int)MoveResult::OutOfRange, (int)g.play(Mark::O, 9));
  TEST_ASSERT_EQUAL((int)Mark::O, (int)g.turn());
}

void test_fading_cell_is_oldest_once_three_down() {
  Game g;
  playAll(g, {0, 8, 1, 7});
  TEST_ASSERT_EQUAL_INT(-1, g.fadingCell(Mark::X));  // only 2 tokens
  playAll(g, {5, 3});
  TEST_ASSERT_EQUAL_INT(0, g.fadingCell(Mark::X));
  TEST_ASSERT_EQUAL_INT(8, g.fadingCell(Mark::O));
}

void test_fourth_token_removes_oldest() {
  Game g;
  playAll(g, {0, 8, 1, 7, 5, 3});  // X: 0,1,5   O: 8,7,3
  playAll(g, {6});                 // X: 1,5,6
  TEST_ASSERT_EQUAL((int)Mark::None, (int)g.at(0));
  TEST_ASSERT_EQUAL_INT(3, g.tokenCount(Mark::X));
  TEST_ASSERT_EQUAL_INT(1, g.token(Mark::X, 0));
  TEST_ASSERT_EQUAL_INT(6, g.token(Mark::X, 2));
  TEST_ASSERT_EQUAL_INT(1, g.fadingCell(Mark::X));
}

void test_cannot_play_on_own_fading_token() {
  Game g;
  playAll(g, {0, 8, 1, 7, 5, 3});  // X fading = 0
  TEST_ASSERT_EQUAL((int)MoveResult::Occupied, (int)g.play(Mark::X, 0));
}

void test_cannot_play_on_opponents_fading_token() {
  Game g;
  playAll(g, {0, 8, 1, 7, 5, 3});  // O fading = 8
  TEST_ASSERT_EQUAL((int)MoveResult::Occupied, (int)g.play(Mark::X, 8));
}

void test_win_completed_after_oldest_disappears() {
  Game g;
  playAll(g, {3, 8, 0, 6, 1, 5});  // X: 3,0,1   O: 8,6,5
  playAll(g, {2});                 // X: 0,1,2 (3 vanished) -> top row
  TEST_ASSERT_EQUAL((int)Mark::X, (int)g.winner());
  TEST_ASSERT_EQUAL((int)Mark::None, (int)g.turn());
  TEST_ASSERT_EQUAL_INT(0, g.winLine()[0]);
  TEST_ASSERT_EQUAL_INT(2, g.winLine()[2]);
}

void test_nothing_fades_once_game_is_won() {
  Game g;
  playAll(g, {3, 8, 0, 6, 1, 5, 2});  // X wins with 0,1,2; both have 3 down
  TEST_ASSERT_EQUAL_INT(-1, g.fadingCell(Mark::X));
  TEST_ASSERT_EQUAL_INT(-1, g.fadingCell(Mark::O));
}

void test_vanished_token_does_not_count_toward_a_line() {
  Game g;
  playAll(g, {0, 8, 1, 7, 5, 3});  // X: 0,1,5
  playAll(g, {2});                 // X: 1,5,2 - 0 is gone, so no top row
  TEST_ASSERT_EQUAL((int)Mark::None, (int)g.winner());
  TEST_ASSERT_EQUAL((int)Mark::O, (int)g.turn());
}

void test_no_moves_after_game_over() {
  Game g;
  playAll(g, {0, 3, 1, 4, 2});  // X top row
  TEST_ASSERT_EQUAL((int)Mark::X, (int)g.winner());
  TEST_ASSERT_EQUAL((int)MoveResult::GameOver, (int)g.play(Mark::O, 8));
}

void test_reset_clears_board_and_sets_starter() {
  Game g;
  playAll(g, {0, 3, 1, 4, 2});
  g.reset(Mark::O);
  TEST_ASSERT_EQUAL((int)Mark::None, (int)g.winner());
  TEST_ASSERT_EQUAL((int)Mark::O, (int)g.turn());
  TEST_ASSERT_EQUAL_INT(0, g.tokenCount(Mark::X));
  TEST_ASSERT_EQUAL_INT(0, g.moveCount());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_turns_and_basic_rejections);
  RUN_TEST(test_fading_cell_is_oldest_once_three_down);
  RUN_TEST(test_fourth_token_removes_oldest);
  RUN_TEST(test_cannot_play_on_own_fading_token);
  RUN_TEST(test_cannot_play_on_opponents_fading_token);
  RUN_TEST(test_win_completed_after_oldest_disappears);
  RUN_TEST(test_nothing_fades_once_game_is_won);
  RUN_TEST(test_vanished_token_does_not_count_toward_a_line);
  RUN_TEST(test_no_moves_after_game_over);
  RUN_TEST(test_reset_clears_board_and_sets_starter);
  return UNITY_END();
}
