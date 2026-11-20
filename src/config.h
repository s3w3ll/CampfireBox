#pragma once

#include <Arduino.h>
#include <IPAddress.h>

namespace cfg {

// Hotspot. An empty password makes it an open network: one tap to join,
// which is what you want around a campfire. The captive portal is the "door".
constexpr const char* SSID = "CampfireBox";
constexpr const char* PASSWORD = "";
constexpr uint8_t CHANNEL = 6;
constexpr uint8_t MAX_GUESTS = 10;  // ESP32 soft-AP hardware limit is ~10 phones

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
