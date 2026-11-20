#pragma once

// The box's DNS answers - pure C++, unit-tested on the PC.
//
// Every name points at the box (that's what makes the captive portal and
// camp.fun work), but only when the phone asks for an IPv4 address:
//   - A (IPv4) question   -> the box's IP
//   - anything else (IPv6 "AAAA", "HTTPS" records...) -> "no records of that
//     type" (NOERROR, no answers). Answering those with an IPv4 address is a
//     malformed reply some resolvers reject outright.
//   - a few names devices use to ask "may I bypass this network's DNS?" get
//     "no such name" (NXDOMAIN), which is the documented way to say no:
//       mask.icloud.com, mask-h2.icloud.com  iCloud Private Relay (Safari)
//       use-application-dns.net              Firefox's built-in DNS-over-HTTPS
//     Otherwise those phones send their lookups somewhere the box can't
//     answer, and camp.fun never resolves.

#include <stddef.h>
#include <stdint.h>

namespace dnsreply {

constexpr size_t kMaxPacket = 512;  // plain DNS over UDP
constexpr uint32_t kTtlSeconds = 60;

// Builds the reply to one DNS query packet into `out`. Returns the reply's
// length, or 0 to send nothing (not a standard query, several questions,
// malformed, or `cap` too small).
size_t build(const uint8_t* query, size_t len, const uint8_t ip[4], uint8_t* out, size_t cap);

// Is this a "may I bypass your DNS?" name that gets NXDOMAIN? Lower-case,
// no trailing dot.
bool isOptOutName(const char* name);

}  // namespace dnsreply
