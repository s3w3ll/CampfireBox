# 🛒 Bill of materials

Everything you need to turn a bare ESP32 board into a Campfire Box that straps
to the top of a power bank. Prices are rough US dollars and will drift; they are
there to tell you what is cheap and what is not, rather than what to pay.

Most of the small parts only come in bags of a hundred. The **"per box"** column
is what one Campfire Box actually consumes.

---

## The essentials

| # | Part | Qty | Bag price | Per box | Why it's here |
|---|---|---|---|---|---|
| 1 | **ESP32 dev board**, 38-pin, USB-C, ESP32-WROOM-32D | 1 | $6–12 | $6–12 | The box itself. You already have this. |
| 2 | **USB power bank**, 10,000 mAh, **with a low-current / small-device mode** | 1 | $18–25 | $18–25 | Runs the box for about two days. The low-current mode is the important bit: without it some banks decide the box is "finished charging" and switch themselves off. See [power.md](power.md). |
| 3 | **USB-A to USB-C cable**, 0.3 m, right-angle plug | 1 | $7 | $7 | Short so it coils inside your bag, right-angled so it tucks along the side of the box — and a right-angled plug makes the box shorter, because the lid height is set by the plug. **USB-A at the bank end on purpose:** many cheap USB-C boards omit the resistors a USB-C power source looks for, so a C-to-C cable can deliver nothing at all. |
| 4 | **Hook-and-loop straps, 16 mm wide**, about 200 mm long | 2 | $8 / 10 | $1.60 | Thread one through each lane under the box and round the power bank. Box and bank become one object. 200 mm suits most 10,000 mAh banks — measure yours and allow for the overlap. |
| 5 | **Inline USB on/off switch** (USB-A male to female, with a rocker) | 1 | $7 / 2 | $3.50 | Turn the box off without unplugging anything and without a firmware change. Goes between the bank and the cable. Nothing to solder, nothing to cut. |
| 6 | **PETG filament**, 1.75 mm | ~35 g | $22 / kg | ~$0.80 | The two printed parts. **PETG rather than PLA**: PLA goes soft around 50 °C, and this box lives in a hot car, in the sun, and near a fire. PETG is also less brittle when it gets knocked off a table in the cold. |
| 7 | **M3 × 10 mm self-tapping screws**, pan head | 2 | $8 / 100 | $0.16 | Hold the lid on. Self-tapping, driven straight into the printed pillars — no inserts, no nuts. Both are at the USB end, as far from the aerial as the box allows. |
| 8 | **Cable ties**, 2.5 mm wide | 1 | $5 / 100 | $0.05 | Threads through the two slots in the front pillars and round the cable. A tug on the cable then pulls against the printed box instead of against the USB socket, which is the thing most likely to break. |
| 9 | **Self-adhesive foam tape**, 3 mm thick (draught excluder) | ~20 mm | $5 / 5 m | $0.02 | A small square stuck inside the lid. This is what holds the board down — it squashes slightly as the lid goes on. Without it the board can bounce in its pen, and the USB socket takes the punishment. |

**Essentials, if you are starting from nothing: about $40–55.**
If you already own a power bank and a cable, about $6 on top of the board.

> 💡 **No power bank?** Any **USB wall charger** works, and runs the box
> indefinitely. Wall chargers don't do the low-current shut-off trick that
> power banks do, so any of them will do. You just need a mains socket, which
> rather defeats the point at a campsite.

---

## Worth adding

| # | Part | Qty | Bag price | Per box | Why it's here |
|---|---|---|---|---|---|
| 10 | **Card stock**, A4 or Letter, ~200 gsm | 1 sheet | $8 / 50 | $0.16 | For the paper tent that stands on top. Ordinary printer paper works but flops; card stands up properly. |
| 11 | **Laminating pouches**, business-card size | 1 | $9 / 100 | $0.09 | The tent lives outdoors in dew. A laminated one survives the weekend; paper does not. Laminate makes it thicker, so widen `card_slot_w` in the design or trim the pouch close. |
| 12 | **Silica gel sachets**, 1 g | 1–2 | $6 / 50 | $0.24 | Drop one in the box. It soaks up the damp that condenses inside overnight. Replace it each trip. |
| 13 | **Self-adhesive rubber feet**, 8 mm | 2–4 | $5 / 50 | $0.40 | Only if you're standing the box on a table rather than strapping it to a bank. Stick them on the skids. |

---

## Only if you want to measure things

| # | Part | Qty | Price | Why it's here |
|---|---|---|---|---|
| 14 | **Inline USB power meter** (KWS-MX18, UM25C or similar) | 1 | $12–18 | Sits between the bank and the box and shows volts, amps and total mAh. The only way to replace the estimates in [power.md](power.md) with facts about *your* board. Handy, not needed. |

---

## Deliberately *not* on this list

Four things you might reasonably expect, left off on purpose:

- **Any kind of battery holder.** The box is powered by a USB power bank or a
  wall charger, full stop. [power.md](power.md) works through why AA cells are
  not worth it: the best honest result from two of them is a few hours, from
  parts that cost about what a power bank costs, and that bank would run the
  box for fifty.
- **A status LED.** There is nowhere to plug one in that does anything: the
  firmware doesn't drive any GPIO pins, so an LED would need code written for
  it. Worth doing one day — it isn't a wiring job, it's a programming job.
- **A battery level gauge.** Same reason, and worse: reading a battery's voltage
  needs both a resistor divider on an ADC pin *and* firmware to read it. A power
  bank's own little row of lights does the job for nothing.
- **An external aerial.** The board's aerial is etched into the module itself.
  Only the "-U" version of the module has a socket for an external one, and
  yours isn't that.

If any of those sound appealing, they are a firmware change first and a
shopping trip second. Ask before buying parts for them.

---

## 🧲 One rule about metal

The little tab that hangs off the end of the module is the Wi-Fi aerial. The
printed box is shaped to keep plastic a good distance from it, but **metal is
the thing that really spoils it.** A metal object within a couple of centimetres
can cut the range badly.

So:

- The two screws are at the far end of the box from the aerial. Keep it that way.
- A power bank underneath is fine — it is below the board and mostly behind the
  aerial's end. Strapping the box to anything metal is not.
- If you hang the box by a cord through the strap slots, use cord rather than a
  metal carabiner.
- Don't stand the box on a car roof, a tin lid, a folding metal table or a
  barbecue, and don't put it in a tin.

A power bank, a wooden picnic table, a tent pole or a tree branch are all fine.
