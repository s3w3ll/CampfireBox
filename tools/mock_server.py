"""Desktop stand-in for the Campfire Box, for working on data/ without flashing.

Serves data/ and fakes the /api endpoints. Run from the project folder:
    python tools/mock_server.py      ->  http://localhost:8080

The grown-ups' console (/admin.html) works here end to end against a few
made-up phones; its PIN is CAMPFIRE_ADMIN_PIN from src/config_local.h, as on
the box.
"""
import json
import re
import secrets
import sys
import time
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs

ROOT = Path(__file__).resolve().parent.parent
DATA = ROOT / "data"
guests = {}  # ip -> nick


def read_admin_pin():
    # As on the box: the PIN comes from src/config_local.h, and without that
    # file there is none and the console is off.
    local = ROOT / "src" / "config_local.h"
    if not local.exists():
        return ""
    text = local.read_text(encoding="utf-8")
    m = re.search(r'^\s*#define\s+CAMPFIRE_ADMIN_PIN\s+"([^"]*)"', text, re.MULTILINE)
    return m.group(1) if m else ""


ADMIN_PIN = read_admin_pin()
sessions = set()
tries = {"wrong": 0, "until": 0.0}  # the mock only ever sees one phone

# Made-up phones on the Wi-Fi, in the shape /api/admin/state sends.
phones = [
    {"mac": "3a:91:c2:04:7e:10", "ip": "192.168.4.2", "nick": "Grown-up", "here": True,
     "rssi": -42, "private": True, "you": True},
    {"mac": "d6:2f:88:13:a0:5c", "ip": "192.168.4.3", "nick": "Mia", "here": True,
     "rssi": -58, "private": True, "you": False},
    {"mac": "f0:18:98:6b:22:e1", "ip": "192.168.4.4", "nick": "Leo", "here": True,
     "rssi": -66, "private": False, "you": False},
    {"mac": "7e:4c:05:d9:31:b8", "ip": "192.168.4.5", "nick": None, "here": False,
     "rssi": -81, "private": True, "you": False},
    {"mac": "aa:05:6f:e2:9d:44", "ip": None, "nick": None, "here": False,
     "rssi": -74, "private": True, "you": False},
]
blocked = []


def lockout_ms(wrong):
    """The same rule as src/admin_lockout.cpp: three tries, then a minute."""
    return 60 * 1000 if wrong % 3 == 0 else 0


class Handler(SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=str(DATA), **kwargs)

    def end_headers(self):
        # The box sends no-cache on its files (main.cpp), so a phone always
        # picks up a fresh upload. Without it here, a browser keeps serving the
        # old JS after you edit it.
        if not self.path.startswith("/api/"):
            self.send_header("Cache-Control", "no-cache")
        super().end_headers()

    def send_json(self, code, obj):
        body = json.dumps(obj).encode()
        self.send_response(code)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(body)

    def form(self):
        length = int(self.headers.get("Content-Length", 0))
        return {k: v[0] for k, v in parse_qs(self.rfile.read(length).decode()).items()}

    def signed_in(self):
        if self.headers.get("X-Admin-Token", "") in sessions:
            return True
        self.send_json(401, {"error": "Signed out - enter the PIN again"})
        return False

    def do_GET(self):
        if self.path.startswith("/api/me"):
            return self.send_json(200, {"nick": guests.get(self.client_address[0]),
                                        "guests": max(1, len(guests))})
        if self.path.startswith("/api/health"):
            # Made-up numbers in the shape the box sends, drifting a little.
            import random
            largest = random.choice([96, 88, 61, 34, 18]) * 1024
            level = "OK" if largest >= 40 * 1024 else "TIGHT" if largest >= 20 * 1024 else "DANGER"
            return self.send_json(200, {
                "level": level, "uptimeMs": 74 * 60 * 1000,
                "freeBytes": 182 * 1024, "totalBytes": 290 * 1024,
                "largestBlock": largest, "lowestLargest": 18 * 1024, "lowestFree": 131 * 1024,
                "phones": 7, "maxPhones": 8, "peakPhones": 8,
                "pages": 11, "peakPages": 14, "connectionLimit": 16,
                "biggestMessage": 25_400, "dropped": random.choice([0, 0, 3]),
                "psramBytes": 0,
            })
        if self.path.startswith("/api/admin/state"):
            if self.signed_in():
                self.send_json(200, {"phones": phones, "blocked": blocked, "maxPhones": 8})
            return None
        return super().do_GET()

    def do_POST(self):
        fields = self.form()
        if self.path == "/api/join":
            nick = fields.get("nick", "").strip()
            if not nick:
                return self.send_json(400, {"error": "Pick a name first"})
            guests[self.client_address[0]] = nick
            return self.send_json(200, {"nick": nick})
        if self.path == "/api/admin/login":
            return self.admin_login(fields.get("pin", ""))
        if self.path == "/api/admin/logout":
            sessions.discard(self.headers.get("X-Admin-Token", ""))
            return self.send_json(200, {"ok": True})
        if self.path.startswith("/api/admin/"):
            if self.signed_in():
                self.admin_action(self.path[len("/api/admin/"):], fields)
            return None
        return self.send_json(404, {"error": "Not found"})

    def admin_login(self, pin):
        if not ADMIN_PIN:
            return self.send_json(403, {"error": "The console is switched off (no PIN in src/config_local.h)"})
        left = tries["until"] - time.time()
        if left > 0:
            return self.send_json(429, {"error": "Too many wrong guesses - wait a moment",
                                        "waitMs": int(left * 1000)})
        if not secrets.compare_digest(pin, ADMIN_PIN):
            tries["wrong"] += 1
            wait = lockout_ms(tries["wrong"])
            tries["until"] = time.time() + wait / 1000
            return self.send_json(403, {"error": "That's not the PIN", "waitMs": wait})
        tries["wrong"] = 0
        token = secrets.token_hex(16)
        sessions.add(token)
        return self.send_json(200, {"token": token})

    def admin_action(self, action, fields):
        mac = fields.get("mac", "")
        if action == "kick":
            phone = next((p for p in phones if p["mac"] == mac), None)
            if phone and phone["you"]:
                return self.send_json(400, {"error": "That's the phone you're holding"})
            if phone:
                phones.remove(phone)
            if not any(b["mac"] == mac for b in blocked):
                blocked.append({"mac": mac, "nick": (phone or {}).get("nick") or ""})
            print(f"[admin] sent away {mac}")
        elif action == "unblock":
            gone = next((b for b in blocked if b["mac"] == mac), None)
            if gone:
                blocked.remove(gone)
                # On the box the phone rejoins by itself; here it just reappears.
                phones.append({"mac": mac, "ip": None, "nick": None, "here": False,
                               "rssi": -70, "private": True, "you": False})
        elif action == "announce":
            text = fields.get("text", "").strip()
            if not text:
                return self.send_json(400, {"error": "Write something first"})
            print(f"[admin] notice: 📣 {text}")
        elif action in ("clear-chat", "wipe-board"):
            print(f"[admin] {action}")
        else:
            return self.send_json(404, {"error": "Not found"})
        return self.send_json(200, {"ok": True})


if __name__ == "__main__":
    # Notices and names carry emoji; a Windows console's default encoding
    # can't print them, which would kill the request mid-reply.
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    print("Mock Campfire Box on http://localhost:8080")
    ThreadingHTTPServer(("127.0.0.1", 8080), Handler).serve_forever()
