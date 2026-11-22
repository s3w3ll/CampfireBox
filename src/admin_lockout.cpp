#include "admin.h"

namespace admin {

// How long to stop listening to a phone that keeps guessing the PIN wrong.
//
// `wrongInARow` counts wrong PINs from one phone since its last right one
// (1 = the first mistake). Return milliseconds to refuse it for, or 0 to let it
// guess again straight away. While a phone is waiting its guesses aren't even
// looked at, so tapping faster doesn't help, and other phones aren't affected.
// The count only resets on the right PIN, after an hour of no guessing, or
// when the box restarts.
//
// The house rule: three tries, then a minute's wait - and the same again for
// every three after that. Three slips is plenty for a grown-up with cold
// fingers, and a minute is short enough not to matter if it happens.
//
// What it costs a guesser: three guesses a minute is 180 an hour. A six-digit
// PIN has a million possibilities, so even a script running all night, every
// night, would take months on average. (A four-digit PIN would fall in about
// a day of solid guessing - one reason ADMIN_PIN has six.)
uint32_t lockoutMs(int wrongInARow) {
  return wrongInARow % 3 == 0 ? 60 * 1000 : 0;
}

}  // namespace admin
