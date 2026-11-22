# 🛒 Bill of materials

Everything you need to turn a bare ESP32 board into a Campfire Box you can hang
off a tent pole. Prices are rough US dollars and will drift; they are there to
tell you what is cheap and what is not, rather than what to pay.

Most of the small parts only come in bags of a hundred. The **"per box"** column
is what one Campfire Box actually consumes.

---

## The essentials

| # | Part | Qty | Bag price | Per box | Why it's here |
|---|---|---|---|---|---|
| 1 | **ESP32 dev board**, 38-pin, USB-C, ESP32-WROOM-32D | 1 | $6–12 | $6–12 | The box itself. You already have this. |
| 2 | **USB power bank**, 10,000 mAh, **with a low-current / small-device mode** | 1 | $18–25 | $18–25 | Runs the box for about two days. The low-current mode is the important bit: without it some banks decide the box is "finished charging" and switch themselves off. See [power.md](power.md). |
| 3 | **USB-A to USB-C cable**, 0.3 m, right-angle plug | 1 | $7 | $7 | Short so it coils inside your bag, right-angled so it tucks along the side of the box. **USB-A at the bank end on purpose** — many cheap USB-C boards omit the resistors a USB-C power source looks for, so a C-to-C cable can deliver nothing at all. |
| 4 | **Inline USB on/off switch** (USB-A male to female, with a rocker) | 1 | $7 / 2 | $3.50 | Turn the box off without unplugging anything and without a firmware change. Goes between the bank and the cable. Nothing to solder, nothing to cut. |
| 5 | **PETG filament**, 1.75 mm | ~40 g | $22 / kg | ~$1 | The two printed parts. **PETG rather than PLA**: PLA goes soft around 50 °C, and this box lives in a hot car, in the sun, and near a fire. PETG is also less brittle when it gets knocked off a table in the cold. |
| 6 | **M3 × 10 mm self-tapping screws**, pan head | 2 | $8 / 100 | $0.16 | Hold the lid on. Self-tapping, driven straight into the printed pillars — no inserts, no nuts. Both are at the USB end, as far from the antenna as the box allows. |
| 7 | **Cable ties**, 2.5 mm wide | 1 | $5 / 100 | $0.05 | Threads through the two slots in the front pillars and round the cable. A tug on the cable then pulls against the printed box instead of against the USB socket, which is the thing most likely to break. |

**Essentials, if you are starting from nothing: about $35–50.**
If you already own a power bank and a cable, about $5 on top of the board.

---

## Worth adding

| # | Part | Qty | Bag price | Per box | Why it's here |
|---|---|---|---|---|---|
| 8 | **Self-adhesive rubber feet**, 8 mm | 4 | $5 / 50 | $0.40 | The box has printed feet already, but rubber ones stop it sliding off a sloping picnic table, and they grip when it's damp. |
| 9 | **Paracord**, 2 mm, or any boot lace | ~0.5 m | $5 / 15 m | $0.17 | Through the hanging hole on the back. **Use cord rather than a metal carabiner** if you can — see the note on metal below. |
| 10 | **Laminating pouches**, business-card size | 1 | $9 / 100 | $0.09 | The join card lives outdoors in dew. A laminated card survives the weekend; paper does not. Also makes it a firm push-fit in the card slot. |
| 11 | **Silica gel sachets**, 1 g | 1–2 | $6 / 50 | $0.24 | Drop one in the box. It soaks up the damp that condenses inside overnight. Replace it each trip. |

---

## Only if you want to measure things

| # | Part | Qty | Price | Why it's here |
|---|---|---|---|---|
| 12 | **Inline USB power meter** (KWS-MX18, UM25C or similar) | 1 | $12–18 | Sits between the bank and the box and shows volts, amps and total mAh. The only way to replace the estimates in [power.md](power.md) with facts about *your* board. Handy, not needed. |

---

## Only if you insist on AA batteries

[power.md](power.md) explains why two AAs are not practical and four are. If you
want a battery option, this is the one to build:

| # | Part | Qty | Price | Why it's here |
|---|---|---|---|---|
| 13 | **4×AA battery holder** with leads and a switch | 1 | $6 | Four cells, not two. Four make 4.8 V, which the board's own regulator is happy with, so no converter is needed and there is nothing extra to go wrong. |
| 14 | **AA NiMH rechargeables** (e.g. Eneloop), 2000 mAh | 4 | $14 / 4 | NiMH rather than alkaline: they hold their voltage almost flat until they're empty, so the box runs properly and then stops, rather than resetting itself for an hour first. Expect 12–15 hours. |
| 15 | **USB-A female breakout** or a sacrificial USB cable | 1 | $5 | So the holder plugs into the box's USB socket like anything else, instead of being wired to the board's pins. Red to `+`, black to `−`, and **nothing to the two data wires.** |

This needs soldering, and it is the only part of the build that does.

---

## Deliberately *not* on this list

Three things you might reasonably expect, left off on purpose:

- **A status LED.** There is nowhere to plug one in that does anything: the
  firmware doesn't drive any GPIO pins, so an LED would need code written for
  it. Worth doing one day — it isn't a wiring job, it's a programming job.
- **A battery level gauge.** Same reason, and worse: reading a battery's voltage
  needs both a resistor divider on an ADC pin *and* firmware to read it.
- **An external aerial.** The board's aerial is etched into the module itself.
  Only the "-U" version of the module has a socket for an external one, and
  yours isn't that.

If any of those sound appealing, they are a firmware change first and a shopping
trip second. Ask before buying parts for them.

---

## 🧲 One rule about metal

The little tab that hangs off the end of the module is the Wi-Fi aerial. The
printed box is shaped to keep plastic a good distance from it, but **metal is
the thing that really spoils it.** A metal object within a couple of centimetres
can cut the range badly.

So:

- The two screws are at the far end of the box from the aerial. Keep it that way.
- If you hang the box, use cord through the hanging hole rather than a metal
  carabiner. If you must use a carabiner, it is at the correct end — but cord is
  better.
- Don't stand the box on a car roof, a tin lid, a folding metal table or a
  barbecue, and don't put it in a tin.

A wooden picnic table, a tent pole or a tree branch are all fine.
