#include "camp_dns.h"

#include <WiFiUdp.h>
#include <dns_reply.h>

namespace {

constexpr int kPerLoop = 4;  // phones fire several lookups at once (A, AAAA, HTTPS...)

WiFiUDP udp;
uint8_t ip[4];
uint8_t query[dnsreply::kMaxPacket];  // loop()-only, so static buffers are fine
uint8_t reply[dnsreply::kMaxPacket];

}  // namespace

namespace camp_dns {

void begin(IPAddress boxIp) {
  for (int i = 0; i < 4; i++) ip[i] = boxIp[i];
  udp.begin(53);
}

void loop() {
  for (int n = 0; n < kPerLoop; n++) {
    const int size = udp.parsePacket();
    if (size <= 0) return;
    const int got = udp.read(query, sizeof(query));  // anything past 512 bytes is dropped
    if (got <= 0) continue;
    const size_t len = dnsreply::build(query, static_cast<size_t>(got), ip, reply, sizeof(reply));
    if (len == 0) continue;
    udp.beginPacket(udp.remoteIP(), udp.remotePort());
    udp.write(reply, len);
    udp.endPacket();
  }
}

}  // namespace camp_dns
