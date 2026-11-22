// Campfire Box - milestone 1: hotspot + captive portal + join with a nickname.
//
// Phones join the "CampfireBox" Wi-Fi (the card's QR carries the password, so
// it's still one scan), the OS pops up our join page,
// they pick a name, and from then on http://campfire.local is the camp hub.

#include <Arduino.h>
#include <ArduinoJson.h>
#include <ESPAsyncWebServer.h>
#include <ESPmDNS.h>
#include <LittleFS.h>
#include <WiFi.h>

#include "admin.h"
#include "camp_dns.h"
#include "camp_tools.h"
#include "canvas.h"
#include "captive.h"
#include "chat.h"
#include "config.h"
#include "draw_guess.h"
#include "guests.h"
#include "health.h"
#include "hp_table.h"
#include "hub.h"

static AsyncWebServer server(80);

static void sendJson(AsyncWebServerRequest* req, int code, const JsonDocument& doc) {
  String body;
  serializeJson(doc, body);
  req->send(code, "application/json", body);
}

static void startHotspot() {
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(cfg::AP_IP, cfg::AP_IP, IPAddress(255, 255, 255, 0));
  const char* pass = cfg::PASSWORD[0] == '\0' ? nullptr : cfg::PASSWORD;
  WiFi.softAP(cfg::SSID, pass, cfg::CHANNEL, /*hidden=*/0, cfg::MAX_GUESTS);

  // Point every name at our own IP. When the phone looks up
  // captive.apple.com / connectivitycheck.gstatic.com it reaches us instead,
  // gets the wrong answer, and decides "this network has a login page".
  camp_dns::begin(cfg::AP_IP);

  // campfire.local: phones ask "who is campfire.local?" by multicast on the
  // Wi-Fi itself, so it works even when they route normal DNS over mobile data.
  if (MDNS.begin(cfg::MDNS_NAME)) {
    MDNS.addService("http", "tcp", 80);
  } else {
    Serial.println("mDNS failed to start - use the IP address");
  }
}

static void registerApi() {
  // Who am I? Lets the real browser pick up the name chosen in the pop-up,
  // because the pop-up's storage is thrown away when it closes.
  server.on("/api/me", HTTP_GET, [](AsyncWebServerRequest* req) {
    JsonDocument doc;
    const guests::Guest* g = guests::find(req->client()->remoteIP());
    if (g) {
      doc["nick"] = g->nick;
    } else {
      doc["nick"] = nullptr;
    }
    doc["guests"] = WiFi.softAPgetStationNum();
    sendJson(req, 200, doc);
  });

  server.on("/api/join", HTTP_POST, [](AsyncWebServerRequest* req) {
    JsonDocument doc;
    if (!req->hasParam("nick", /*post=*/true)) {
      doc["error"] = "Missing name";
      sendJson(req, 400, doc);
      return;
    }
    String nick, error;
    const String& raw = req->getParam("nick", true)->value();
    const bool firstTime = guests::find(req->client()->remoteIP()) == nullptr;
    if (!guests::join(req->client()->remoteIP(), raw, nick, error)) {
      doc["error"] = error;
      sendJson(req, 400, doc);
      return;
    }
    Serial.printf("[join] %s -> \"%s\"\n",
                  req->client()->remoteIP().toString().c_str(), nick.c_str());
    if (firstTime) chat::postSystem(nick + " joined the campfire 🔥");
    doc["nick"] = nick;
    sendJson(req, 200, doc);
  });
}

void setup() {
  Serial.begin(115200);
  delay(200);

  // maxOpenFiles defaults to 10, and serveStatic holds a file open for every
  // response still in flight - so a handful of phones loading the hub at once
  // (6 parallel requests each) runs it out, and a file that fails to open is
  // served as a 404 for a page that really is there. Descriptors are cheap.
  if (!LittleFS.begin(/*formatOnFail=*/true, "/littlefs", /*maxOpenFiles=*/24)) {
    Serial.println("LittleFS mount failed");
  }
  chat::begin();
  canvas::begin();

  startHotspot();
  registerApi();
  health::begin(server);  // /api/health + the [health] line in the serial log
  admin::begin(server);   // /api/admin/* - the grown-ups' console
  hub::begin(server);  // WebSocket at /ws for live games (and later chat)

  // Web files from data/, but only for requests addressed to us. Requests
  // for hijacked hostnames fall through to the captive-portal logic.
  server.serveStatic("/", LittleFS, "/")
      .setDefaultFile("index.html")
      .setCacheControl("no-cache")
      .setFilter(captive::isPortalHost);

  captive::begin(server);  // must be last: it's the catch-all
  server.begin();

  Serial.printf("Campfire Box up: Wi-Fi \"%s\", http://%s or http://%s (%s)\n", cfg::SSID,
                cfg::LOCAL_HOST, cfg::PORTAL_HOST, WiFi.softAPIP().toString().c_str());
}

void loop() {
  camp_dns::loop();
  chat::loop();
  canvas::loop();
  camp_tools::loop();
  draw_guess::loop();
  hp_table::loop();
  health::loop();
  delay(2);
}
