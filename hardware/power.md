# 🔋 How long will it run?

Short answer: **use a USB phone power bank.** A 10,000 mAh one runs the Campfire
Box for about **two days**. A pair of AA batteries runs it for a few hours at
best, and only if you add extra electronics between them and the board. The
long answer, and the arithmetic, is below.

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

### If you want AA batteries anyway, use four

Four is a different story, because four cells make enough voltage to feed the
board's own `5V`/`VIN` pin directly, with no converter and nothing to go wrong:

- **4× AA NiMH** (rechargeables, e.g. Eneloop) give 4.8 V, which stays almost
  flat until they are nearly empty. The board's regulator needs about a volt of
  headroom, so 4.8 V is comfortable. Expect **12–15 hours**, and when they do
  run out they run out cleanly rather than browning out.
- **4× AA alkaline** start at 6.0 V, which is fine, but sag towards 4.0 V as
  they empty, and the last stretch is brownout territory again. Workable, not
  lovely.

Four rechargeable AAs are a genuinely reasonable backup for a power bank. Two
are not.

---

## What to do

1. **Get a 10,000 mAh power bank with a low-current / small-device mode.** Two
   days of running, nothing to wire up, and you probably own one already.
2. **Use a USB-A to USB-C cable**, short, ideally right-angled.
3. Keep **4× AA NiMH and a holder** in the kit bag if you want a backup that
   needs no charging socket.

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
