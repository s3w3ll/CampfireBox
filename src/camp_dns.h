#pragma once

#include <IPAddress.h>

// The hotspot's DNS server: every name points at the box, with the
// exceptions explained in lib/dns_reply/dns_reply.h. Replaces the core's
// DNSServer, which answers every question type with an IPv4 address and
// can't refuse the "may I bypass your DNS?" names phones ask about.
namespace camp_dns {

void begin(IPAddress boxIp);  // after the hotspot is up
void loop();                  // from loop(): answers waiting queries

}  // namespace camp_dns
