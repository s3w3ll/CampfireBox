#include "dns_reply.h"

#include <string.h>

namespace dnsreply {

namespace {

constexpr uint16_t kTypeA = 1;
constexpr uint16_t kClassIn = 1;
constexpr uint8_t kRcodeNxDomain = 3;

const char* const kOptOut[] = {"mask.icloud.com", "mask-h2.icloud.com", "use-application-dns.net"};

uint16_t be16(const uint8_t* p) { return static_cast<uint16_t>(p[0] << 8 | p[1]); }

void put16(uint8_t* p, uint16_t v) {
  p[0] = static_cast<uint8_t>(v >> 8);
  p[1] = static_cast<uint8_t>(v);
}

}  // namespace

bool isOptOutName(const char* name) {
  for (const char* n : kOptOut)
    if (strcmp(name, n) == 0) return true;
  return false;
}

size_t build(const uint8_t* q, size_t len, const uint8_t ip[4], uint8_t* out, size_t cap) {
  if (len < 12) return 0;
  const bool isResponse = q[2] & 0x80;
  const uint8_t opcode = (q[2] >> 3) & 0x0F;
  if (isResponse || opcode != 0 || be16(q + 4) != 1) return 0;

  // The question's name: length-prefixed labels, lower-cased into `name`.
  char name[256];
  size_t n = 0;
  size_t i = 12;
  while (true) {
    if (i >= len) return 0;
    const uint8_t label = q[i++];
    if (label == 0) break;
    if (label > 63 || i + label > len || n + label + 1 >= sizeof(name)) return 0;  // also rejects pointers
    if (n) name[n++] = '.';
    for (uint8_t k = 0; k < label; k++) {
      const char c = static_cast<char>(q[i++]);
      name[n++] = (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
    }
  }
  name[n] = '\0';
  if (i + 4 > len) return 0;
  const uint16_t qtype = be16(q + i);
  const uint16_t qclass = be16(q + i + 2);
  const size_t questionEnd = i + 4;

  const bool optOut = isOptOutName(name);
  const bool answerA = !optOut && qtype == kTypeA && qclass == kClassIn;
  const size_t replyLen = questionEnd + (answerA ? 16 : 0);
  if (replyLen > cap) return 0;

  // Header + the question, echoed back.
  memcpy(out, q, questionEnd);
  out[2] = static_cast<uint8_t>(0x84 | (q[2] & 0x01));  // response, authoritative, keep "recursion desired"
  out[3] = static_cast<uint8_t>(0x80 | (optOut ? kRcodeNxDomain : 0));  // "recursion available" + result code
  put16(out + 4, 1);                  // 1 question
  put16(out + 6, answerA ? 1 : 0);    // answers
  put16(out + 8, 0);                  // authority records
  put16(out + 10, 0);                 // additional records (drops any EDNS from the query)

  if (answerA) {
    uint8_t* a = out + questionEnd;
    put16(a, 0xC00C);                 // name: pointer back to the question
    put16(a + 2, kTypeA);
    put16(a + 4, kClassIn);
    put16(a + 6, static_cast<uint16_t>(kTtlSeconds >> 16));
    put16(a + 8, static_cast<uint16_t>(kTtlSeconds));
    put16(a + 10, 4);
    memcpy(a + 12, ip, 4);
  }
  return replyLen;
}

}  // namespace dnsreply
