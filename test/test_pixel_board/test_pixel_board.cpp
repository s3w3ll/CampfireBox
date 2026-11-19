// Run on the PC, no board needed:  pio test -e native

#include <pixel_board.h>
#include <unity.h>

using pixels::Board;

void setUp() {}
void tearDown() {}

// Rebuild the picture from base + log hex, the way the time-lapse does.
static std::string replay(const Board& b) {
  std::string pic = b.baseHex();
  const std::string log = b.logHex();
  for (size_t i = 0; i + 4 <= log.size(); i += 4) {
    const unsigned c = std::stoul(log.substr(i, 4), nullptr, 16);
    pic[c & 0x3FF] = "0123456789abcdef"[c >> 10];
  }
  return pic;
}

void test_starts_blank() {
  Board b;
  TEST_ASSERT_EQUAL_STRING(std::string(1024, '0').c_str(), b.pixelsHex().c_str());
  TEST_ASSERT_EQUAL_UINT(0, b.logSize());
}

void test_set_and_get() {
  Board b;
  TEST_ASSERT_TRUE(b.set(33, 5));
  TEST_ASSERT_EQUAL_UINT8(5, b.get(33));
  TEST_ASSERT_EQUAL_CHAR('5', b.pixelsHex()[33]);
  TEST_ASSERT_EQUAL_UINT(1, b.logSize());
}

void test_rejects_bad_and_unchanged() {
  Board b;
  TEST_ASSERT_FALSE(b.set(-1, 3));
  TEST_ASSERT_FALSE(b.set(1024, 3));
  TEST_ASSERT_FALSE(b.set(0, 16));
  TEST_ASSERT_FALSE(b.set(0, 0));  // already blank
  b.set(7, 9);
  TEST_ASSERT_FALSE(b.set(7, 9));  // same colour again
  TEST_ASSERT_EQUAL_UINT(1, b.logSize());
}

void test_log_hex_encoding() {
  Board b;
  b.set(1023, 15);  // 0x3FF | 15<<10 = 0x3FFF
  b.set(1, 1);      // 0x0001 | 1<<10  = 0x0401
  TEST_ASSERT_EQUAL_STRING("3fff0401", b.logHex().c_str());
}

void test_fold_keeps_replay_exact() {
  Board b;
  for (size_t i = 0; i < pixels::kMaxLog + 1; i++) {
    // Alternate colours so every change really is a change.
    b.set(static_cast<int>(i % 1024), static_cast<uint8_t>(1 + (i / 1024) % 15));
  }
  TEST_ASSERT_EQUAL_UINT(pixels::kMaxLog + 1 - pixels::kFoldCount, b.logSize());
  TEST_ASSERT_EQUAL_STRING(b.pixelsHex().c_str(), replay(b).c_str());
}

void test_serialize_round_trip() {
  Board a;
  a.set(0, 1);
  a.set(500, 7);
  a.set(1023, 15);
  const std::vector<uint8_t> bytes = a.serialize();

  Board b;
  TEST_ASSERT_TRUE(b.deserialize(bytes.data(), bytes.size()));
  TEST_ASSERT_EQUAL_STRING(a.pixelsHex().c_str(), b.pixelsHex().c_str());
  TEST_ASSERT_EQUAL_STRING(a.logHex().c_str(), b.logHex().c_str());
}

void test_deserialize_rejects_damage_and_keeps_board() {
  Board a;
  a.set(10, 4);
  std::vector<uint8_t> bytes = a.serialize();

  Board b;
  b.set(3, 2);
  bytes[0] = 'Q';  // wrong magic
  TEST_ASSERT_FALSE(b.deserialize(bytes.data(), bytes.size()));
  bytes[0] = 'P';
  TEST_ASSERT_FALSE(b.deserialize(bytes.data(), bytes.size() - 1));  // truncated
  TEST_ASSERT_EQUAL_UINT8(2, b.get(3));  // untouched
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_starts_blank);
  RUN_TEST(test_set_and_get);
  RUN_TEST(test_rejects_bad_and_unchanged);
  RUN_TEST(test_log_hex_encoding);
  RUN_TEST(test_fold_keeps_replay_exact);
  RUN_TEST(test_serialize_round_trip);
  RUN_TEST(test_deserialize_rejects_damage_and_keeps_board);
  return UNITY_END();
}
