#pragma once

#include <Arduino.h>
#include <IPAddress.h>

// Who's at the campfire, keyed by each phone's IP address on the hotspot.
//
// Only touched from web-server callbacks (all run on the AsyncTCP task),
// so no locking is needed. If you ever call these from loop() too, add a mutex.
namespace guests {

struct Guest {
  String nick;
  bool released = false;  // true = captive portal lets this phone "go online"
};

// nullptr if this IP hasn't joined.
const Guest* find(IPAddress ip);

bool isReleased(IPAddress ip);

// Is `nick` already used by a phone other than `except`? Case-insensitive.
bool isNicknameTaken(const String& nick, IPAddress except);

// Forget this phone entirely (the grown-ups' console sending it away). Its
// name is free again, and the box turns away anything it sends until it joins
// again - which a blocked phone can't, because it can't stay on the Wi-Fi.
void forget(IPAddress ip);

// Validate the name, then record the phone as joined and released.
// On success `finalNick` holds the name actually stored.
bool join(IPAddress ip, const String& rawNick, String& finalNick, String& error);

// Your rules for what makes a good name - implemented in nickname.cpp.
// Return true and fill `cleaned`, or return false and fill `error`
// (shown to the person on the join page).
bool validateNickname(const String& raw, IPAddress ip, String& cleaned, String& error);

}  // namespace guests
