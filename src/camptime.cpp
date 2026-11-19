#include "camptime.h"

#include <math.h>
#include <sys/time.h>
#include <time.h>

namespace {
constexpr time_t kSane = 1700000000;  // Nov 2023: anything earlier is "not set"
}

namespace camptime {

void setFromPhone(double epochMs) {
  if (time(nullptr) > kSane) return;
  if (epochMs / 1000.0 < kSane) return;
  timeval tv{};
  tv.tv_sec = static_cast<time_t>(epochMs / 1000.0);
  tv.tv_usec = static_cast<suseconds_t>(fmod(epochMs, 1000.0) * 1000.0);
  settimeofday(&tv, nullptr);
}

uint32_t now() {
  const time_t t = time(nullptr);
  return t > kSane ? static_cast<uint32_t>(t) : 0;
}

}  // namespace camptime
