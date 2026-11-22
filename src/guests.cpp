#include "guests.h"

#include <map>

namespace {
std::map<uint32_t, guests::Guest> table;  // key: IPv4 address as a number
}

namespace guests {

const Guest* find(IPAddress ip) {
  auto it = table.find(static_cast<uint32_t>(ip));
  return it == table.end() ? nullptr : &it->second;
}

bool isReleased(IPAddress ip) {
  const Guest* g = find(ip);
  return g && g->released;
}

bool isNicknameTaken(const String& nick, IPAddress except) {
  const uint32_t skip = static_cast<uint32_t>(except);
  for (const auto& kv : table) {
    if (kv.first != skip && kv.second.nick.equalsIgnoreCase(nick)) return true;
  }
  return false;
}

void forget(IPAddress ip) { table.erase(static_cast<uint32_t>(ip)); }

bool join(IPAddress ip, const String& rawNick, String& finalNick, String& error) {
  if (!validateNickname(rawNick, ip, finalNick, error)) return false;
  Guest& g = table[static_cast<uint32_t>(ip)];
  g.nick = finalNick;
  g.released = true;
  return true;
}

}  // namespace guests
