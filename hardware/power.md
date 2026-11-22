# 🔋 How long will it run?

Short answer: **use a USB phone power bank**, or a USB wall charger if you have
a socket. A 10,000 mAh bank runs the Campfire Box for about **two days**.

That is the whole power plan: a USB-C cable in one end and nothing else. There
is no battery holder and nothing wired to the board's pins. The rest of this
page is the arithmetic behind that, including why a pair of AA cells — which
looks like it ought to work — doesn't.

---

## How much power the box actually uses

The box has no "sleep" setting. It is a Wi-Fi hotspot, and a hotspot has to stay
awake and keep shouting "I'm here!" about ten times a second, or phones lose it.
So it draws roughly the same current from the moment you switch it on until you
switch it off. That makes the sums easy.

Three things are drinking from the same straw:

| What | Roughly |
|---|---|
| The ESP32 itself, radio on, not sending anything | 85–100 mA |
| Extra, while it is actually sending to phones | bursts up to ~250 mA |
| The voltage regulator and the USB chip on the board | 10–15 mA |

The regulator on these boards is a **linear** one, which matters more than it
sounds: it does not convert 5 V to 3.3 V cleverly, it just burns off the
difference as heat. So the current the board takes *from the power bank* is
about the same as the current the chip takes — you do not get a discount for
feeding it a higher voltage.

Putting that together:

| Situation | Current at 5 V | Power |
|---|---|---|
| Switched on, nobody joined yet | ~105 mA | 0.5 W |
| Normal evening: two or three phones chatting | ~130 mA | 0.65 W |
| Eight phones, pixel board going flat out | ~165 mA | 0.8 W |

**Use 130 mA as the planning number.** These are estimates from Espressif's own
figures plus published measurements of boards like this one, not a measurement
of *your* board — if you want the real number, see [Measure it
yourself](#measure-it-yourself-optional) at the bottom.

> 💡 All 0.65 W of that ends up as heat inside the box. With the vents in the
> printed enclosure that works out at roughly 8 °C above the air around it: warm
> to the touch on a cold night, nowhere near hot. That is also why the box has
> drain holes rather than being sealed — a sealed box with something warm inside
> makes its own condensation.

---

## Option 1: a USB power bank ✅ recommended

Any ordinary phone power bank. The maths:

A bank sold as "10,000 mAh" is counting the capacity of its cells at **3.7 V**,
not what comes out of the USB socket at 5 V. Converting up to 5 V costs you
some, and the converter is not perfectly efficient, so in practice you get about
**two thirds** of the number on the label out of the USB socket.

| Bank | Really gives, at 5 V | At 130 mA | At 165 mA (busy) |
|---|---|---|---|
| 5,000 mAh | ~3,250 mAh | **25 hours** | 20 hours |
| 10,000 mAh | ~6,500 mAh | **50 hours** | 39 hours |
| 20,000 mAh | ~13,000 mAh | **100 hours** | 79 hours |

A 10,000 mAh bank covers a whole weekend without being charged. That is the one
to buy.

### Two things that catch people out

**1. Some banks switch themselves off.** A power bank decides a phone has
finished charging by noticing the current drop, and then shuts down to save
itself. The threshold is usually somewhere between 50 and 100 mA. The Campfire
Box sits at around 130 mA, which is above that — but not by a huge margin, and
a quiet box with nobody joined is closer to 105 mA.

So: **buy a bank that advertises a "low-current mode", "trickle charge mode" or
"small device mode"** (often you double-tap the button to turn it on). It is
the single most important thing about the bank, far more than its capacity.

**2. A USB-C to USB-C cable may do nothing at all.** Cheap USB-C dev boards
very often leave out two small resistors that a USB-C power source looks for
before it will send any power. Without them the bank sees no device, and
nothing happens — no lights, no Wi-Fi, and nothing obviously broken to find.

**Use a USB-A to USB-C cable** (the old rectangular plug at the bank end). It
sidesteps the problem completely. If you only have C-to-C cables, test one
before you rely on it.

### From a wall socket instead

Any USB wall charger runs the box indefinitely — it only wants about two thirds
of a watt, so even an old 5 W phone charger is five times what it needs. Wall
chargers don't do the low-current shut-off that power banks do, so you don't
have to shop carefully. The same USB-A to USB-C cable advice applies.

---

## Option 2: two AA batteries ❌ not practical

It is worth being plain about this, because it looks like it ought to work.

**You cannot connect 2×AA straight to the board.** The ESP32 wants between 3.0
and 3.6 volts.

- Two **alkaline** AAs start at about 3.1 V — just inside the range, with no
  margin at all. They drop below 3.0 V after roughly a fifth of their charge is
  gone, and then the box starts resetting itself. Every reset drops all the
  phones off the Wi-Fi. You would get an hour or two of it working, followed by
  an evening of it half-working, which is worse than it simply stopping.
- Two **rechargeable** (NiMH) AAs give 2.4 V. That is below the minimum. The box
  will not start at all.

Feeding the board's `3V3` pin also goes around its voltage regulator and its
reverse-polarity protection, and if anybody ever plugs the USB cable in while
the batteries are connected, you are pushing the regulator's output backwards.
On a thing that children handle, that is not a risk worth taking.

**So 2×AA needs a "boost converter"** — a small circuit board that takes a low
voltage in and makes a higher one out. That works, but look at the cost:

| Setup | Current drawn from the cells | How long it lasts |
|---|---|---|
| 2×AA alkaline + boost to 5 V | ~320 mA | **4–5 hours** |
| 2×AA NiMH + boost to 5 V | ~320 mA | **~6 hours** |
| 2×AA NiMH + boost to 3.3 V | ~200 mA | ~10 hours, but see below |

Boosting is where the hours go. To get 0.65 W out of cells at 2.4 V you have to
pull well over twice the current you would at 5 V, and AA cells give you less
total capacity the harder you pull on them. Boosting to 3.3 V instead of 5 V
skips the board's wasteful regulator and roughly doubles the life — but it
means wiring to the `3V3` pin, with all the problems in the paragraph above.

**The verdict.** The best honest result from two AAs is about six hours, from a
battery holder plus a converter module that together cost about the same as a
small power bank — which would run the box for twenty-five. And at the end of
those six hours you are at a campsite with dead batteries. Two AAs are not
practical for this.

For completeness: **four** AA cells would work, because four make enough
voltage (4.8 V from rechargeables) to feed the board's `5V`/`VIN` pin directly
with no converter, for 12–15 hours. But that is a soldering job, a holder
cable-tied to the outside of the box, and a worse result than the power bank
you already own — so the build here doesn't do it.

---

## What to do

1. **Get a 10,000 mAh power bank with a low-current / small-device mode.** Two
   days of running, nothing to wire up, and you probably own one already.
2. **Use a USB-A to USB-C cable**, short, ideally right-angled. The right angle
   also makes the printed box shorter, because the lid has to clear the plug.
3. **Strap the box to the bank** through the two lanes underneath, so there is
   only one thing to carry and only one thing to lose.

---

## Measure it yourself (optional)

The figures above are estimates. If you want the real number for your board, put
a cheap inline USB power meter between the power bank and the box and read it in
three states:

1. Box on, no phones joined — expect somewhere near 100 mA.
2. Two or three phones on the chat page — expect 120–140 mA.
3. Everyone painting on the pixel board at once — expect 150–180 mA.

Divide your bank's capacity by 1.5 to get the usable mAh at 5 V, then divide by
your measured current to get hours. If what you measure is a long way from the
table above, the numbers here are the ones to change.

The box's own **📈 Box health** page (linked at the bottom of its home page)
will tell you how many phones are connected while you do this.
