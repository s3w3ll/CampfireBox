#pragma once

#include <stdint.h>

// The ESP32 has no battery-backed clock and there's no internet for NTP at
// camp - but every phone knows the time. The first phone to connect sets it.
namespace camptime {

// Phone's Date.now() (ms since 1970). Ignored once the clock is set, or if
// the value is obviously wrong.
void setFromPhone(double epochMs);

// Seconds since 1970, or 0 if no phone has told us the time yet.
uint32_t now();

}  // namespace camptime
