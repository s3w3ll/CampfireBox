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

// Because our DNS server answers every name with AP_IP, any hostname works.
// This is the one people type to get back in.
constexpr const char* PORTAL_HOST = "camp.fun";
const IPAddress AP_IP(192, 168, 4, 1);

}  // namespace cfg
