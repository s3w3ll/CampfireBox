#pragma once

#include <ESPAsyncWebServer.h>

// Captive portal: decides what to say when a phone asks "am I online?".
//
//  - Phone hasn't joined yet  -> redirect to the portal, so the OS pops up
//    its "Sign in to network" sheet showing our join page.
//  - Phone has joined         -> answer the probe exactly as the real
//    Apple/Google/Microsoft server would, so the OS marks the network as
//    "online", closes the pop-up, and the person carries on in their real
//    browser (which keeps WebSockets alive and supports Add to Home Screen).
namespace captive {

// Registers the catch-all handler. Call AFTER all other routes.
void begin(AsyncWebServer& server);

// True when the request is addressed to us (camp.fun, campfire.local or 192.168.4.1),
// rather than to some other site whose DNS lookup we hijacked.
bool isPortalHost(AsyncWebServerRequest* req);

}  // namespace captive
