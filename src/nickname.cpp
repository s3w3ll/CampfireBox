#include "guests.h"

namespace guests {

// Decide what counts as a valid campfire name.
//
// `raw` is exactly what was typed on the phone. Things to decide:
//   - Length: names show in chat bubbles, game lobbies and next to pixels.
//     Too long wrecks the layout on a phone; too short ("a") is unhelpful.
//   - Characters: emoji are fun ("Sam 🔥"), but String::length() counts
//     BYTES, not characters - one emoji is 4 bytes. Control characters
//     (newlines, tabs) should never get through.
//   - Duplicates: isNicknameTaken(name, ip) tells you if someone else has
//     it. Reject with a friendly error, or auto-rename ("Sam" -> "Sam 2")?
//     Rejecting is clearer; auto-renaming is one less step at the campfire.
//
// No need to worry about HTML injection here: the web page always inserts
// names with textContent, never innerHTML.
bool validateNickname(const String& raw, IPAddress ip, String& cleaned, String& error) {
  // TODO(you): replace this placeholder with your rules (about 5-10 lines).
  cleaned = raw;
  cleaned.trim();
  if (cleaned.isEmpty()) {
    error = "Pick a name first";
    return false;
  }
  return true;
}

}  // namespace guests
