#pragma once

#include <ESPAsyncWebServer.h>

// The grown-ups' console: /admin.html, behind a PIN (cfg::ADMIN_PIN).
//
//   POST /api/admin/login        pin=...   -> {token} | {error, waitMs}
//   POST /api/admin/logout
//   GET  /api/admin/state                  -> who's on the Wi-Fi, who's sent away
//   POST /api/admin/kick         mac=...   send a phone away (see below)
//   POST /api/admin/unblock      mac=...   let it back
//   POST /api/admin/announce     text=...  a notice in the chat
//   POST /api/admin/clear-chat
//   POST /api/admin/wipe-board
//
// Everything but login needs the session token in an X-Admin-Token header.
// Not a cookie, on purpose: a browser attaches cookies to any request to the
// box by itself, so a page that tricked a phone into submitting a form here
// would act as the grown-up. A header only gets there if our own script
// puts it there.
//
// Sending a phone away: its Wi-Fi address (MAC) goes on a block list, its open
// pages are closed, its camp name is forgotten, and it's thrown off the Wi-Fi -
// and thrown off again every time it reconnects. The list lives in memory,
// so restarting the box clears it (which also undoes a mistake).
namespace admin {

void begin(AsyncWebServer& server);  // before captive::begin (the catch-all)

// How long to stop listening to a phone that keeps getting the PIN wrong -
// implemented in admin_lockout.cpp. `wrongInARow` is 1 for the first mistake.
uint32_t lockoutMs(int wrongInARow);

}  // namespace admin
