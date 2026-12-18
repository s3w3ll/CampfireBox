#pragma once

#include <Arduino.h>
#include <IPAddress.h>

// Your own secrets, kept out of git: copy config_local.example.h to
// config_local.h next to this file and set them there. Without it the box
// still builds, with the grown-ups' console switched off.
#if __has_include("config_local.h")
#include "config_local.h"
#endif
#ifndef CAMPFIRE_ADMIN_PIN
#define CAMPFIRE_ADMIN_PIN ""
#endif

namespace cfg {

// Hotspot. The password keeps the campfire to the people you handed a card to.
// An open network is joinable by anyone in radio range, and banning them
// afterwards doesn't really work: phones make up a new Wi-Fi address whenever
// they feel like it, so there's nothing lasting to ban. Better to lock the door
// than to keep chasing people out of the room.
//
// It costs the kids nothing, because the QR code on the card carries the
// password - they still just scan it once and they're in.
//
// WPA2 needs at least 8 characters; "" goes back to an open network. Either
// way, re-run tools/make_join_card.py afterwards. It reads this file, so the
// printed card can't drift from what the box is actually broadcasting.
//
// One catch: a phone that joined while this was open remembers a network of the
// same name with no password, and will refuse to reconnect until it forgets it.
constexpr const char* SSID = "CampfireBox";
constexpr const char* PASSWORD = "marshmallow";

// The grown-ups' console at http://campfire.local/admin.html: see who's on,
// send a phone away, post a notice, clear the chat, wipe the pixel board.
//
// Unlike the Wi-Fi password this one is a real secret - it's on no card, in no
// README and not in git. Set it as CAMPFIRE_ADMIN_PIN in config_local.h (see
// the top of this file). Digits type easily on a phone in the dark; six of them
// is a million PINs, and a phone that gets it wrong three times has to wait a
// minute before it can try again (see admin_lockout.cpp). With no PIN set, ""
// switches the console off altogether.
constexpr const char* ADMIN_PIN = CAMPFIRE_ADMIN_PIN;
constexpr uint8_t CHANNEL = 6;
// 8, not 10: the radio would carry about 10 phones, but the soft-AP's DHCP
// server is compiled with CONFIG_LWIP_DHCPS_MAX_STATION_NUM=8, so it only ever
// hands out 192.168.4.2 to .9. A 9th phone associates, waits for an address
// that never comes, and so never reaches the portal at all - it just looks
// like a Wi-Fi that doesn't work. Raising this needs a rebuilt IDF.
constexpr uint8_t MAX_GUESTS = 8;

// Because our DNS server (camp_dns) points every name at AP_IP, any hostname works.
// This is the one the sign-in pop-up uses.
constexpr const char* PORTAL_HOST = "camp.fun";

// The name to type in a real browser: campfire.local, answered by mDNS. A phone
// that decides this Wi-Fi "has no internet" sends ordinary DNS lookups over mobile
// data, where camp.fun doesn't exist - but .local lookups always go to the Wi-Fi.
constexpr const char* MDNS_NAME = "campfire";
constexpr const char* LOCAL_HOST = "campfire.local";
const IPAddress AP_IP(192, 168, 4, 1);

}  // namespace cfg
