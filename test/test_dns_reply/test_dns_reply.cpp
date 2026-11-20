// Run on the PC, no board needed:  pio test -e native

#include <dns_reply.h>
#include <unity.h>

#include <string.h>

#include <string>
#include <vector>

static const uint8_t kIp[4] = {192, 168, 4, 1};

// A standard query for `name`, type `qtype`, with "recursion desired" set.
static std::vector<uint8_t> query(const std::string& name, uint16_t qtype, bool withEdns = false) {
  std::vector<uint8_t> q = {0x12, 0x34, 0x01, 0x00, 0, 1, 0, 0, 0, 0, 0, withEdns ? uint8_t(1) : uint8_t(0)};
  size_t start = 0;
  while (start <= name.size()) {
    size_t dot = name.find('.', start);
    if (dot == std::string::npos) dot = name.size();
    q.push_back(static_cast<uint8_t>(dot - start));
    q.insert(q.end(), name.begin() + start, name.begin() + dot);
    start = dot + 1;
  }
  q.push_back(0);
  q.push_back(qtype >> 8);
  q.push_back(qtype & 0xFF);
  q.push_back(0);
  q.push_back(1);  // class IN
  if (withEdns) {  // OPT pseudo-record, as phones send
    const uint8_t opt[] = {0, 0, 41, 0x10, 0, 0, 0, 0, 0, 0, 0};
    q.insert(q.end(), opt, opt + sizeof(opt));
  }
  return q;
}

struct Reply {
  size_t len;
  uint8_t b[dnsreply::kMaxPacket];
  int rcode() const { return b[3] & 0x0F; }
  int answers() const { return b[6] << 8 | b[7]; }
};

static Reply ask(const std::vector<uint8_t>& q) {
  Reply r{};
  r.len = dnsreply::build(q.data(), q.size(), kIp, r.b, sizeof(r.b));
  return r;
}

void setUp() {}
void tearDown() {}

void test_ipv4_question_gets_the_box() {
  const std::vector<uint8_t> q = query("camp.fun", 1);
  const Reply r = ask(q);
  TEST_ASSERT_EQUAL_UINT(q.size() + 16, r.len);
  TEST_ASSERT_EQUAL_HEX8(0x12, r.b[0]);  // same id
  TEST_ASSERT_EQUAL_HEX8(0x34, r.b[1]);
  TEST_ASSERT_TRUE(r.b[2] & 0x80);       // it's a response
  TEST_ASSERT_TRUE(r.b[2] & 0x01);       // "recursion desired" echoed
  TEST_ASSERT_EQUAL_INT(0, r.rcode());
  TEST_ASSERT_EQUAL_INT(1, r.answers());
  const uint8_t* a = r.b + q.size();
  TEST_ASSERT_EQUAL_HEX8(0xC0, a[0]);    // points back at the question's name
  TEST_ASSERT_EQUAL_HEX8(0x0C, a[1]);
  TEST_ASSERT_EQUAL_INT(1, a[3]);        // type A
  TEST_ASSERT_EQUAL_INT(60, a[9]);       // TTL 60
  TEST_ASSERT_EQUAL_INT(4, a[11]);       // 4 bytes of address
  TEST_ASSERT_EQUAL_UINT8_ARRAY(kIp, a + 12, 4);
}

void test_other_record_types_get_no_records_not_an_ipv4_answer() {
  for (uint16_t type : {uint16_t(28), uint16_t(65), uint16_t(16)}) {  // AAAA, HTTPS, TXT
    const std::vector<uint8_t> q = query("camp.fun", type);
    const Reply r = ask(q);
    TEST_ASSERT_EQUAL_UINT(q.size(), r.len);
    TEST_ASSERT_EQUAL_INT(0, r.rcode());
    TEST_ASSERT_EQUAL_INT(0, r.answers());
  }
}

void test_dns_bypass_canaries_get_no_such_name() {
  for (const char* name : {"mask.icloud.com", "mask-h2.icloud.com", "use-application-dns.net",
                           "MASK.iCloud.COM"}) {
    for (uint16_t type : {uint16_t(1), uint16_t(28), uint16_t(65)}) {
      const Reply r = ask(query(name, type));
      TEST_ASSERT_EQUAL_INT_MESSAGE(3, r.rcode(), name);
      TEST_ASSERT_EQUAL_INT(0, r.answers());
    }
  }
  // Only those exact names: other iCloud names still point at the box.
  TEST_ASSERT_EQUAL_INT(1, ask(query("www.icloud.com", 1)).answers());
  TEST_ASSERT_EQUAL_INT(1, ask(query("captive.apple.com", 1)).answers());
}

void test_edns_queries_are_answered_without_the_opt_record() {
  const Reply r = ask(query("camp.fun", 1, /*withEdns=*/true));
  TEST_ASSERT_EQUAL_INT(1, r.answers());
  TEST_ASSERT_EQUAL_INT(0, r.b[10] << 8 | r.b[11]);  // no additional records
}

void test_junk_and_non_queries_get_silence() {
  uint8_t out[dnsreply::kMaxPacket];
  std::vector<uint8_t> q = query("camp.fun", 1);
  TEST_ASSERT_EQUAL_UINT(0, dnsreply::build(q.data(), 11, kIp, out, sizeof(out)));          // too short
  TEST_ASSERT_EQUAL_UINT(0, dnsreply::build(q.data(), q.size() - 2, kIp, out, sizeof(out))); // cut off
  TEST_ASSERT_EQUAL_UINT(0, dnsreply::build(q.data(), q.size(), kIp, out, 20));              // no room
  std::vector<uint8_t> response = q;
  response[2] |= 0x80;
  TEST_ASSERT_EQUAL_UINT(0, dnsreply::build(response.data(), response.size(), kIp, out, sizeof(out)));
  std::vector<uint8_t> two = q;
  two[5] = 2;  // two questions
  TEST_ASSERT_EQUAL_UINT(0, dnsreply::build(two.data(), two.size(), kIp, out, sizeof(out)));
  std::vector<uint8_t> pointer = q;
  pointer[12] = 0xC0;  // compression pointer inside a question: not something phones send
  TEST_ASSERT_EQUAL_UINT(0, dnsreply::build(pointer.data(), pointer.size(), kIp, out, sizeof(out)));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_ipv4_question_gets_the_box);
  RUN_TEST(test_other_record_types_get_no_records_not_an_ipv4_answer);
  RUN_TEST(test_dns_bypass_canaries_get_no_such_name);
  RUN_TEST(test_edns_queries_are_answered_without_the_opt_record);
  RUN_TEST(test_junk_and_non_queries_get_silence);
  return UNITY_END();
}
