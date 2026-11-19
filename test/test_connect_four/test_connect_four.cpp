// Run on the PC, no board needed:  pio test -e native

#include <connect_four.h>
#include <unity.h>

#include <initializer_list>

using c4::Disc;
using c4::Game;
using c4::MoveResult;
using c4::cellOf;

// Drops into the given columns, alternating turns; fails the test on any rejected move.
static void playAll(Game& g, std::initializer_list<int> cols) {
  for (int c : cols) {
    TEST_ASSERT_EQUAL_INT((int)MoveResult::Ok, (int)g.drop(g.turn(), c));
  }
}

void setUp() {}
void tearDown() {}

void test_discs_stack_from_the_bottom() {
  Game g;
  playAll(g, {3, 3, 3});
  TEST_ASSERT_EQUAL((int)Disc::Red, (int)g.at(3, 0));
  TEST_ASSERT_EQUAL((int)Disc::Yellow, (int)g.at(3, 1));
  TEST_ASSERT_EQUAL((int)Disc::Red, (int)g.at(3, 2));
  TEST_ASSERT_EQUAL_INT(3, g.height(3));
  TEST_ASSERT_EQUAL_INT(cellOf(3, 2), g.lastCell());
  TEST_ASSERT_EQUAL((int)Disc::Yellow, (int)g.turn());
}

void test_basic_rejections() {
  Game g;
  TEST_ASSERT_EQUAL((int)MoveResult::NotYourTurn, (int)g.drop(Disc::Yellow, 0));
  TEST_ASSERT_EQUAL((int)MoveResult::OutOfRange, (int)g.drop(Disc::Red, 7));
  TEST_ASSERT_EQUAL((int)MoveResult::OutOfRange, (int)g.drop(Disc::Red, -1));
  playAll(g, {0, 0, 0, 0, 0, 0});
  TEST_ASSERT_TRUE(g.columnFull(0));
  TEST_ASSERT_EQUAL((int)MoveResult::ColumnFull, (int)g.drop(Disc::Red, 0));
  TEST_ASSERT_EQUAL_INT(6, g.moveCount());
}

void test_vertical_win() {
  Game g;
  playAll(g, {0, 1, 0, 1, 0, 1, 0});
  TEST_ASSERT_EQUAL((int)Disc::Red, (int)g.winner());
  TEST_ASSERT_EQUAL((int)Disc::None, (int)g.turn());
  for (int r = 0; r < 4; r++) TEST_ASSERT_TRUE(g.isWinCell(cellOf(0, r)));
  TEST_ASSERT_FALSE(g.isWinCell(cellOf(1, 0)));
}

void test_horizontal_win_found_from_the_middle() {
  // Red's last disc fills a GAP: 0,1,_,3 then 2. The check must look both ways.
  Game g;
  playAll(g, {0, 0, 1, 1, 3, 3, 2});
  TEST_ASSERT_EQUAL((int)Disc::Red, (int)g.winner());
  for (int c = 0; c < 4; c++) TEST_ASSERT_TRUE(g.isWinCell(cellOf(c, 0)));
}

void test_rising_diagonal_win() {
  // Red builds the staircase (0,0) (1,1) (2,2) (3,3); 6 is Yellow's spare column.
  Game g;
  playAll(g, {0, 1, 1, 2, 2, 3, 2, 3, 3, 6, 3});
  TEST_ASSERT_EQUAL((int)Disc::Red, (int)g.winner());
  for (int k = 0; k < 4; k++) TEST_ASSERT_TRUE(g.isWinCell(cellOf(k, k)));
}

void test_falling_diagonal_win() {
  // Mirror image: (6,0) (5,1) (4,2) (3,3).
  Game g;
  playAll(g, {6, 5, 5, 4, 4, 3, 4, 3, 3, 0, 3});
  TEST_ASSERT_EQUAL((int)Disc::Red, (int)g.winner());
  for (int k = 0; k < 4; k++) TEST_ASSERT_TRUE(g.isWinCell(cellOf(6 - k, k)));
}

void test_five_in_a_row_marks_all_five() {
  // Red: 0,1 and 3,4 on the bottom, then 2 joins them into five.
  Game g;
  playAll(g, {0, 0, 1, 1, 3, 3, 4, 6, 2});
  TEST_ASSERT_EQUAL((int)Disc::Red, (int)g.winner());
  for (int c = 0; c < 5; c++) TEST_ASSERT_TRUE(g.isWinCell(cellOf(c, 0)));
}

void test_no_moves_after_a_win() {
  Game g;
  playAll(g, {0, 1, 0, 1, 0, 1, 0});
  TEST_ASSERT_EQUAL((int)MoveResult::GameOver, (int)g.drop(Disc::Yellow, 1));
  TEST_ASSERT_EQUAL((int)MoveResult::GameOver, (int)g.drop(Disc::Red, 2));
}

void test_full_board_without_four_is_a_draw() {
  // Found by a small search: 42 drops, nobody ever gets four.
  Game g;
  playAll(g, {3, 3, 3, 3, 3, 3, 2, 2, 2, 2, 2, 2, 4, 4, 4, 4, 4, 4, 0, 1, 1,
              1, 1, 1, 1, 5, 5, 5, 5, 5, 5, 0, 0, 0, 0, 0, 6, 6, 6, 6, 6, 6});
  TEST_ASSERT_TRUE(g.isDraw());
  TEST_ASSERT_TRUE(g.over());
  TEST_ASSERT_EQUAL((int)Disc::None, (int)g.winner());
  TEST_ASSERT_EQUAL((int)Disc::None, (int)g.turn());
  TEST_ASSERT_EQUAL((int)MoveResult::GameOver, (int)g.drop(Disc::Red, 0));
}

void test_reset_clears_board_and_sets_starter() {
  Game g;
  playAll(g, {0, 1, 0, 1, 0, 1, 0});
  g.reset(Disc::Yellow);
  TEST_ASSERT_EQUAL((int)Disc::Yellow, (int)g.turn());
  TEST_ASSERT_EQUAL((int)Disc::Yellow, (int)g.starter());
  TEST_ASSERT_EQUAL((int)Disc::None, (int)g.winner());
  TEST_ASSERT_EQUAL((int)Disc::None, (int)g.at(0, 0));
  TEST_ASSERT_FALSE(g.isWinCell(cellOf(0, 0)));
  TEST_ASSERT_EQUAL_INT(0, g.height(0));
  TEST_ASSERT_EQUAL_INT(-1, g.lastCell());
  TEST_ASSERT_EQUAL_INT(0, g.moveCount());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_discs_stack_from_the_bottom);
  RUN_TEST(test_basic_rejections);
  RUN_TEST(test_vertical_win);
  RUN_TEST(test_horizontal_win_found_from_the_middle);
  RUN_TEST(test_rising_diagonal_win);
  RUN_TEST(test_falling_diagonal_win);
  RUN_TEST(test_five_in_a_row_marks_all_five);
  RUN_TEST(test_no_moves_after_a_win);
  RUN_TEST(test_full_board_without_four_is_a_draw);
  RUN_TEST(test_reset_clears_board_and_sets_starter);
  return UNITY_END();
}
