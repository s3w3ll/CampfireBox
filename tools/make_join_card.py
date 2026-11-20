"""Makes the printable join card and the hub's "invite a friend" QR code.

Reads the Wi-Fi name, password and browser address (LOCAL_HOST) from src/config.h, so
re-run it whenever you change those:

    python tools/make_join_card.py

Writes:
    card/join-card.html  - open in a browser and print (A4 or Letter):
                           one sign for next to the box + 4 wallet cards
    data/join-qr.svg     - shown on the hub; upload with: pio run -t uploadfs
"""
import re
import sys
from html import escape
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from qr import encode, to_svg  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent


def read_config():
    text = (ROOT / "src" / "config.h").read_text(encoding="utf-8")

    def value(name):
        m = re.search(rf'\b{name}\s*=\s*"((?:[^"\\]|\\.)*)"', text)
        if not m:
            sys.exit(f"Couldn't find {name} in src/config.h")
        return m.group(1).encode().decode("unicode_escape")

    return value("SSID"), value("PASSWORD"), value("LOCAL_HOST")


def wifi_payload(ssid, password):
    """The text phone cameras recognise as "join this Wi-Fi"."""
    def esc(s):  # these characters have a meaning inside the WIFI: format
        return re.sub(r'([\\;,:"])', r"\\\1", s)

    if password:
        return f"WIFI:T:WPA;S:{esc(ssid)};P:{esc(password)};;"
    return f"WIFI:T:nopass;S:{esc(ssid)};;"


CARD = """<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Campfire Box join card</title>
<style>
  @page {{ size: auto; margin: 10mm; }}
  * {{ box-sizing: border-box; }}
  body {{ margin: 0; background: #e9e4de; color: #1a120d;
         font: 11pt/1.35 system-ui, -apple-system, "Segoe UI", Roboto, sans-serif; }}
  .sheet {{ width: 190mm; margin: 10mm auto; display: grid; gap: 8mm; }}
  .tip {{ font-size: 10pt; color: #5b4a3f; }}
  @media print {{
    body {{ background: none; }}
    .sheet {{ margin: 0 auto; }}
    .tip {{ display: none; }}
    * {{ -webkit-print-color-adjust: exact; print-color-adjust: exact; }}
  }}
  .qr svg {{ display: block; width: 100%; height: auto; }}
  h1, h2 {{ margin: 0; line-height: 1.1; }}
  ol {{ margin: 0; padding-left: 1.3em; }}
  li {{ margin: 0.25em 0; }}
  .net {{ font-weight: 700; }}
  .muted {{ color: #6b5a4e; }}

  /* The big sign that sits next to the box. */
  .sign {{
    display: grid; grid-template-columns: 72mm 1fr; gap: 8mm; align-items: center;
    padding: 9mm; border-radius: 6mm; background: #fff8f0;
    border: 1.2mm solid #ff7a1a;
  }}
  .sign h1 {{ font-size: 24pt; }}
  .sign .lead {{ font-size: 13pt; margin: 2mm 0 4mm; }}
  .sign ol {{ font-size: 12pt; }}
  .sign .nfc-row {{ display: flex; align-items: center; gap: 5mm; margin-top: 5mm; }}
  .nfc {{
    flex: none; width: 30mm; height: 30mm; border-radius: 50%;
    border: 0.6mm dashed #d9480f; display: grid; place-items: center; text-align: center;
    font-size: 8.5pt; color: #d9480f; font-weight: 700; line-height: 1.2;
  }}

  /* Wallet cards: credit-card size, dashed outline to cut along. */
  .cards {{ display: grid; grid-template-columns: repeat(2, 85.6mm); gap: 6mm; justify-content: center; }}
  .card {{
    width: 85.6mm; height: 54mm; padding: 4mm; border-radius: 3mm;
    border: 0.3mm dashed #9a8a7e; background: #fff8f0;
    display: grid; grid-template-columns: 34mm 1fr; gap: 3.5mm; align-items: center;
    font-size: 8pt; break-inside: avoid;
  }}
  .card h2 {{ font-size: 11pt; margin-bottom: 1.5mm; }}
  .card ol {{ padding-left: 1.2em; }}
  .card li {{ margin: 0.1em 0; }}
  .card .net {{ margin-top: 1.5mm; }}
</style>
</head>
<body>
<div class="sheet">
  <p class="tip">Print this page (Ctrl+P). Turn off "Headers and footers" and keep the scale at 100%
  so the wallet cards come out credit-card size. Cut along the dashed lines.</p>

  <section class="sign">
    <div class="qr">{qr}</div>
    <div>
      <h1>🔥 Campfire Box</h1>
      <p class="lead">Chat, games and a shared pixel board.<br>No internet - just the campfire.</p>
      <ol>
        <li>Point your phone's <strong>camera</strong> at the code and tap <strong>Join</strong>.</li>
        <li>A page pops up: <strong>pick a name</strong>.</li>
        <li>No pop-up? Open <strong>{host}</strong> in your browser.</li>
      </ol>
      <div class="nfc-row">
        <div class="nfc">NFC<br>stick tag<br>here</div>
        <p class="muted"><strong>Android:</strong> tap the back of your phone on the circle to join.<br>
        <span class="net">Wi-Fi: {ssid_line}</span></p>
      </div>
    </div>
  </section>

  <section class="cards">
{cards}
  </section>
</div>
</body>
</html>
"""

WALLET = """    <div class="card">
      <div class="qr">{qr}</div>
      <div>
        <h2>🔥 Campfire Box</h2>
        <ol>
          <li>Scan with your camera</li>
          <li>Tap <strong>Join</strong></li>
          <li>Pick a name</li>
        </ol>
        <p class="net">Wi-Fi: {ssid_line}</p>
        <p class="muted">No pop-up? Open {host}</p>
      </div>
    </div>"""


def main():
    ssid, password, host = read_config()
    payload = wifi_payload(ssid, password)
    # Level Q (25% recoverable) on paper - cards get creased, smudged and sat on.
    # Level M on the hub, where the screen is clean and a smaller code scans easier.
    paper_qr = to_svg(encode(payload, "Q"), title=f"Join Wi-Fi {ssid}")
    screen_qr = to_svg(encode(payload, "M"), title=f"Join Wi-Fi {ssid}")

    ssid_line = escape(ssid) + (f" · password {escape(password)}" if password else " (no password)")
    fields = {"qr": paper_qr, "ssid_line": ssid_line, "host": escape(host)}
    cards = "\n".join(WALLET.format(**fields) for _ in range(4))
    card_path = ROOT / "card" / "join-card.html"
    card_path.parent.mkdir(exist_ok=True)
    card_path.write_text(CARD.format(cards=cards, **fields), encoding="utf-8")
    (ROOT / "data" / "join-qr.svg").write_text(screen_qr, encoding="utf-8")

    print(f"QR text:  {payload}")
    print(f"Wrote     {card_path.relative_to(ROOT)}  (open it and print)")
    print("Wrote     data/join-qr.svg  (pio run -t uploadfs to put it on the box)")


if __name__ == "__main__":
    main()
