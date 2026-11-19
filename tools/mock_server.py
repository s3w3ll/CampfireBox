"""Desktop stand-in for the Campfire Box, for working on data/ without flashing.

Serves data/ and fakes the /api endpoints. Run from the project folder:
    python tools/mock_server.py      ->  http://localhost:8080
"""
import json
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs

DATA = Path(__file__).resolve().parent.parent / "data"
guests = {}  # ip -> nick


class Handler(SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=str(DATA), **kwargs)

    def send_json(self, code, obj):
        body = json.dumps(obj).encode()
        self.send_response(code)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        if self.path.startswith("/api/me"):
            return self.send_json(200, {"nick": guests.get(self.client_address[0]),
                                        "guests": max(1, len(guests))})
        return super().do_GET()

    def do_POST(self):
        if self.path != "/api/join":
            return self.send_json(404, {"error": "Not found"})
        length = int(self.headers.get("Content-Length", 0))
        nick = parse_qs(self.rfile.read(length).decode()).get("nick", [""])[0].strip()
        if not nick:
            return self.send_json(400, {"error": "Pick a name first"})
        guests[self.client_address[0]] = nick
        return self.send_json(200, {"nick": nick})


if __name__ == "__main__":
    print("Mock Campfire Box on http://localhost:8080")
    ThreadingHTTPServer(("127.0.0.1", 8080), Handler).serve_forever()
