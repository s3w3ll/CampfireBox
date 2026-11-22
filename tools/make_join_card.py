"""Makes the printable join card and the hub's "invite a friend" QR code.

Reads the Wi-Fi name, password and browser address (LOCAL_HOST) from src/config.h, so
re-run it whenever you change those:

    python tools/make_join_card.py

Writes:
    card/join-card.html  - open in a browser and print (A4 or Letter):
                           one sign for next to the box + 4 wallet cards
    card/tent-card.html  - the little folded tent that stands on top of the
                           printed enclosure: campfire on one side, QR on the
                           other. See hardware/README.md.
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
  .sign .wifi {{ margin: 5mm 0 0; }}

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
      <p class="muted wifi"><span class="net">Wi-Fi: {ssid_line}</span></p>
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


# The little tent that stands in the two grooves on top of the printed box.
#
# It is one strip of paper folded in half. The catch with any folded tent card
# is that the half which ends up facing backwards has to be printed upside
# down, or it reads the wrong way up once it is folded - hence the rotate(180)
# on the top panel.
#
# The sizes come from hardware/enclosure/campfirebox-enclosure.scad: the two
# grooves are 21 mm apart and 50 mm long, so a 60 mm wide strip with 44 mm
# panels stands about 38 mm tall and overhangs the grooves a little at each end.
TENT = """<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Campfire Box tent card</title>
<style>
  @page {{ size: auto; margin: 12mm; }}
  * {{ box-sizing: border-box; }}
  body {{ margin: 0; background: #e9e4de; color: #1a120d;
          font: 11pt/1.3 system-ui, -apple-system, "Segoe UI", Roboto, sans-serif; }}
  .tip {{ width: 150mm; margin: 10mm auto 6mm; font-size: 10pt; color: #5b4a3f; }}
  @media print {{
    body {{ background: none; }}
    .tip {{ display: none; }}
    * {{ -webkit-print-color-adjust: exact; print-color-adjust: exact; }}
  }}

  .tent {{ width: 60mm; margin: 0 auto; border: 0.3mm dashed #9a8a7e; }}
  .panel {{ width: 60mm; height: 44mm; padding: 2.5mm; overflow: hidden;
            background: #fff8f0; }}
  .fold {{ border-top: 0.3mm dashed #c2b2a4; position: relative; height: 0; }}
  .fold span {{ position: absolute; right: 1mm; top: -3.2mm; font-size: 6pt;
                color: #9a8a7e; background: #fff8f0; padding: 0 1mm; }}
  .flip {{ transform: rotate(180deg); }}

  /* The side with the QR code on it. */
  .join {{ display: grid; grid-template-columns: 25mm 1fr; gap: 2.5mm;
           align-items: center; }}
  .join svg {{ display: block; width: 100%; height: auto; }}
  .join h2 {{ margin: 0 0 1.4mm; font-size: 10pt; line-height: 1.05; }}
  .join ol {{ margin: 0; padding-left: 1.1em; font-size: 7.5pt; }}
  .join li {{ margin: 0.2em 0; }}
  .join p {{ margin: 1.4mm 0 0; font-size: 7pt; }}
  .net {{ font-weight: 700; }}
  .muted {{ color: #6b5a4e; }}

  /* The side with the fire on it. */
  .fire {{ display: grid; place-items: center; padding: 0; }}
  .fire svg {{ display: block; height: 37mm; width: auto; }}
</style>
</head>
<body>

<p class="tip">Print this page (Ctrl+P) at 100% scale with "Headers and footers" turned off.
Cut round the dashed outline, fold along the middle line so the two printed sides face
outwards, and stand it in the two grooves on top of the box. The top half is printed
upside down on purpose - it comes out the right way up once folded.</p>

<div class="tent">
  <div class="panel join flip">
    <div>{qr}</div>
    <div>
      <h2>&#128293; Campfire Box</h2>
      <ol>
        <li>Point your <strong>camera</strong> at the code</li>
        <li>Tap <strong>Join</strong></li>
        <li>Pick a name</li>
      </ol>
      <p class="net">Wi-Fi: {ssid_line}</p>
      <p class="muted">No pop-up? Open {host}</p>
    </div>
  </div>

  <div class="fold"><span>fold</span></div>

  <div class="panel fire">
    <svg viewBox="0 0 120 80" role="img" aria-label="A campfire">
      <g stroke="#5b3a21" stroke-width="5" stroke-linecap="round" fill="none">
        <path d="M28 70 L92 58"/>
        <path d="M28 58 L92 70"/>
        <path d="M38 72 L82 72"/>
      </g>
      <path d="M60 8 C72 24 80 32 80 44 a20 20 0 0 1-40 0 c0-9 6-16 11-23
               c1 7 4 10 7 12 C62 26 58 17 60 8 z"
            fill="#ff7a1a"/>
      <path d="M60 28 c7 10 11 14 11 21 a11 11 0 0 1-22 0 c0-6 4-10 7-14
               c1 4 2 6 4 7 c1-5 0-10 0-14 z"
            fill="#ffd34d"/>
      <g fill="#ff7a1a">
        <circle cx="26" cy="30" r="2"/>
        <circle cx="96" cy="22" r="2.5"/>
        <circle cx="34" cy="14" r="1.6"/>
        <circle cx="88" cy="42" r="1.6"/>
      </g>
    </svg>
  </div>
</div>

</body>
</html>
"""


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
    tent_path = ROOT / "card" / "tent-card.html"
    tent_path.write_text(TENT.format(**fields), encoding="utf-8")
    (ROOT / "data" / "join-qr.svg").write_text(screen_qr, encoding="utf-8")

    print(f"QR text:  {payload}")
    print(f"Wrote     {card_path.relative_to(ROOT)}  (open it and print)")
    print(f"Wrote     {tent_path.relative_to(ROOT)}  (the tent for the top of the box)")
    print("Wrote     data/join-qr.svg  (pio run -t uploadfs to put it on the box)")
    print("Check:    python tools/test_qr.py")


if __name__ == "__main__":
    main()
