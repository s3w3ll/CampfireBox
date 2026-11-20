#include "captive.h"

#include "config.h"
#include "guests.h"

namespace {

const char APPLE_SUCCESS[] =
    "<HTML><HEAD><TITLE>Success</TITLE></HEAD><BODY>Success</BODY></HTML>";
const char FIREFOX_CANONICAL[] =
    "<meta http-equiv=\"refresh\" "
    "content=\"0;url=https://support.mozilla.org/kb/captive-portal\"/>";

String portalUrl() { return String("http://") + cfg::PORTAL_HOST + "/"; }

// Reply to a connectivity probe with the exact response its OS expects.
// Returns false if the request doesn't look like a known probe.
bool answerProbeAsOnline(AsyncWebServerRequest* req) {
  const String host = req->host();
  const String url = req->url();

  // Android / ChromeOS: connectivitycheck.gstatic.com/generate_204 etc.
  if (url.endsWith("generate_204") || url.endsWith("gen_204")) {
    req->send(204);
    return true;
  }
  // Apple: captive.apple.com/hotspot-detect.html (and a few variants)
  if (host.endsWith("captive.apple.com") || url.endsWith("hotspot-detect.html") ||
      url.endsWith("/success.html")) {
    req->send(200, "text/html", APPLE_SUCCESS);
    return true;
  }
  // Windows
  if (url == "/connecttest.txt") {
    req->send(200, "text/plain", "Microsoft Connect Test");
    return true;
  }
  if (url == "/ncsi.txt") {
    req->send(200, "text/plain", "Microsoft NCSI");
    return true;
  }
  // Firefox (any OS)
  if (url == "/success.txt") {
    req->send(200, "text/plain", "success\n");
    return true;
  }
  if (url == "/canonical.html") {
    req->send(200, "text/html", FIREFOX_CANONICAL);
    return true;
  }
  return false;
}

void handleEverythingElse(AsyncWebServerRequest* req) {
  if (captive::isPortalHost(req)) {
    // Addressed to us but no file matched.
    if (req->url() == "/") {
      req->send(503, "text/plain",
                "Web files are missing - run: pio run -t uploadfs");
    } else {
      req->send(404, "text/plain", "Nothing here");
    }
    return;
  }

  if (guests::isReleased(req->client()->remoteIP()) && answerProbeAsOnline(req)) {
    return;
  }

  // Not joined yet, or a random site typed into the browser: send them to camp.
  req->redirect(portalUrl());
}

}  // namespace

namespace captive {

bool isPortalHost(AsyncWebServerRequest* req) {
  const String host = req->host();
  return host.equalsIgnoreCase(cfg::PORTAL_HOST) || host.equalsIgnoreCase(cfg::LOCAL_HOST) ||
         host == cfg::AP_IP.toString();
}

void begin(AsyncWebServer& server) { server.onNotFound(handleEverythingElse); }

}  // namespace captive
