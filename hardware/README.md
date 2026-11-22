# 🏕️ Building the box

The main [README](../README.md) gets the Campfire Box working. This gets it out
of your hands and onto the picnic table: a printed case that straps to the top
of a power bank, and a little paper tent on top with a campfire on one side and
the Wi-Fi QR code on the other.

You need a 3D printer, or a friend with one, or a local library that has one.
Both parts print in about three hours on an ordinary machine, use about 35 g of
plastic, and need **no supports**.

![The two printed parts](enclosure/preview.png)

| File | What it is |
|---|---|
| [`enclosure/campfirebox-enclosure.scad`](enclosure/campfirebox-enclosure.scad) | The design, with every dimension written as a number you can change |
| [`enclosure/campfirebox-base.stl`](enclosure/campfirebox-base.stl) | The tray, ready to print — 81 × 42 × 30 mm |
| [`enclosure/campfirebox-lid.stl`](enclosure/campfirebox-lid.stl) | The lid, ready to print — 78 × 34 × 6 mm |
| [`../card/tent-card.html`](../card/tent-card.html) | The paper tent. Print, cut, fold, drop in the grooves |
| [`bom.md`](bom.md) | What to buy, and why each thing is there |
| [`power.md`](power.md) | How long it runs on a power bank |

---

## Step 1: Power

**A USB power bank, or a USB wall charger.** That's the whole story — there is
no battery holder and nothing wired to the board's pins. The box takes about
130 mA, so a 10,000 mAh bank runs it for roughly two days, and a wall charger
runs it forever.

Two things that catch people out, both explained in [power.md](power.md):

- **Get a bank with a "low-current mode"** (sometimes "small device mode", often
  a double-tap of the button). Some banks decide a device this quiet has
  finished charging and switch themselves off.
- **Use a USB-A to USB-C cable** — the old rectangular plug at the bank end.
  Cheap USB-C boards often leave out two small resistors that a USB-C power
  source looks for, so a C-to-C cable can deliver nothing at all, with no clue
  as to why.

---

## Step 2: Measure your board

The box is cut to fit, so it is worth two minutes with a ruler. Dev boards that
look identical in a photo vary by six or seven millimetres.

| Measure | Where | Default |
|---|---|---|
| `board_len` | Length of the green board, **not** counting the aerial tab | 48.3 mm |
| `board_w` | Width across the pin headers | 27.9 mm |
| `antenna_len` | How far the little tab hangs off the far end | 6.5 mm |
| `header_drop` | How far the pins stick **down** underneath | 10 mm |
| `plug_w` / `plug_h` | The plastic part of your USB **plug**, not the socket | 14 × 9.5 mm |

> 💡 **What's the tab?** The metal can on your board is the computer and the
> radio. The thin strip of bare circuit board poking off the end of it is the
> **aerial**. It is not a mistake and it is not broken: it is deliberately
> hanging over the edge so there is nothing underneath it. Everything about the
> shape of this box follows from leaving it alone.

**Two of those numbers decide how tall the box is**, which is worth knowing if
you want it smaller:

- `header_drop` is the biggest one. Eleven millimetres of the box's height is
  just empty space for the pins to hang in. If your board came with no pins
  fitted, set it to `0` and the box loses a centimetre.
- `plug_h` is the surprising one. The lid has to clear the top of the **plug**,
  not the top of the components — the plug is centred on the socket and sticks
  up past everything else. So the box works its own headroom out from `plug_h`,
  and a slim or right-angled cable gives you a visibly shorter box for free.

If your numbers match the defaults, **print the supplied STLs and skip to Step
3.** If they don't, open the `.scad` file in [OpenSCAD](https://openscad.org)
(free), change the numbers at the top, and press **F6** then **F7** to save a
new STL. Or, from a terminal in the `hardware/enclosure` folder:

```powershell
openscad --export-format binstl -o campfirebox-base.stl -D 'part="base"' campfirebox-enclosure.scad
```

```powershell
openscad --export-format binstl -o campfirebox-lid.stl -D 'part="lid"' campfirebox-enclosure.scad
```

---

## Step 3: Print it

| Setting | Use | Why |
|---|---|---|
| Material | **PETG** | PLA softens around 50 °C. This box sits in hot cars, in the sun, and near a fire. PETG also survives being knocked off a table on a cold night. |
| Layer height | 0.2 mm | Nothing here needs finer. |
| Walls / perimeters | 3 | The printed screw pillars and the tent rails need the meat. |
| Infill | 20 % | It's mostly walls anyway. |
| Supports | **None** | Nothing overhangs more than 45°. If your slicer wants to add supports, something is wrong — check you haven't rotated a part. |
| Brim | Helpful for the lid | The lid is long and thin and can lift at the corners. |

**Which way up:** both STLs are already oriented correctly. The tray prints on
its skids, the lid prints flat on its underside with the two tent rails
pointing up. Don't rotate either one.

---

## Step 4: Put it together

1. **Drop the board in.** The USB socket goes at the end with the two pillars.
   It sits on two rails and is penned in by four little posts. It should drop
   in without force — if you have to push, check your measurements from Step 2.

   Nothing screws to the board. Cheap boards often have no mounting holes, and
   on the ones that do, the pin headers sit so close to the edge that an
   ordinary mounting shelf lands right on the pins.

2. **Check the far end.** The aerial tab should be hanging in empty air, with
   about a centimetre of nothing between its tip and the end wall. If it is
   touching anything, stop and fix it — this is the one mistake that quietly
   ruins the range.

3. **Stick a scrap of foam inside the lid.** A 20 mm square of 3 mm
   self-adhesive draught-excluder foam, roughly over the middle of the board.
   That is what holds the board down: it squashes a little as the lid goes on
   and stops the board rattling. Without it the board can bounce, and the thing
   that takes the punishment is the USB socket.

4. **Slide the lid on.** It goes in from the USB end and slides towards the far
   end. The angled edges hook under a lip inside, so once it's home it can't
   lift off — it can only slide back out.

5. **Two screws.** M3 × 10 self-tapping, down through the wide tab into the two
   pillars. Firm, not tight: you are cutting a thread in plastic, and it will
   strip if you lean on it. Both screws are at the far end from the aerial, on
   purpose.

6. **Tie the cable down.** Thread a cable tie through the slot in one pillar,
   round the cable, and out through the slot in the other. Leave a gentle loop.
   Now when somebody trips over the cable, the pull goes into the printed box
   rather than into the USB socket.

7. **Strap it to the power bank.** Underneath the box are three skids with two
   lanes between them. Thread a **16 mm hook-and-loop strap** through each lane,
   sit the box on the bank, and pull them tight around both. The two of them
   become one object you can pick up with one hand.

   The same two slots will take a cord if you'd rather hang the box from a guy
   line or a branch.

---

## Step 5: The paper tent

This is the bit the kids will actually look at.

1. Run the card maker (it reads the Wi-Fi name straight out of `src/config.h`,
   so the QR code always matches your settings):

   ```powershell
   python tools/make_join_card.py
   ```

2. Open **`card/tent-card.html`** in a browser and print it at **100 % scale**
   with headers and footers turned off.
3. Cut round the dashed outline and **fold along the middle line**, so the two
   printed sides face outwards.
4. Drop it into the two grooves on top of the lid.

You get a little tent about 38 mm tall: a **campfire** on one side, and the
**QR code and three-step instructions** on the other. Turn it round so the QR
faces whoever is arriving.

> 💡 **Why is the top half printed upside down?** Because once you fold the
> paper backwards, that half is facing the other way. Printing it rotated means
> it comes out the right way up. Every folded tent card in every café works
> like this.

The grooves take one thickness of ordinary paper or thin card. If you laminate
it — worth doing, since it lives in the dew — set `card_slot_w` a little wider
and print the lid again, or just trim the laminate pouch close.

---

## Living outdoors

This box is built for **dew, knocks and small hands**, not for rain. That is a
deliberate choice, not a shortcut.

- **It is not waterproof, and shouldn't be.** The board turns about two thirds
  of a watt into heat, all night. Seal that in a box and it makes its own
  condensation, which is worse than the weather. So the box breathes: vents low
  on both sides, drain holes in the floor, and the board sitting on rails a
  centimetre above them. Dew landing on the lid runs off the outside; anything
  that does get in falls straight through and out. The side vents sit level
  with the floor, so they double as scuppers.
- **The drain holes are deliberately not under the strap lanes**, so a strap
  never ends up lying across one.
- **Bring it in if it rains.** Under a tarp or in a porch it is fine. In a
  downpour it is not.
- **Drop a silica gel sachet in** before a damp weekend. It's 20 cents and it
  soaks up what condenses overnight.
- **The two small holes in the lid** reach the `RESET` and `BOOT` buttons
  without opening the box. If you're expecting heavy dew, a square of
  electrical tape over them is enough. If you'd rather not have them at all,
  set `button_holes = false` and print again — an inline USB switch power-cycles
  the box anyway, and you only need `BOOT` if you want to re-flash it without
  taking it apart.
- **Keep metal away from the far end.** The aerial is there. Don't stand the box
  on a car roof, a tin lid or a folding metal table, and don't strap it to
  anything metal. A power bank, a wooden table or a tent pole are all fine.

---

## Making it fit something else

Every number is at the top of the `.scad` file with a comment saying what it
does. A few you may actually want:

| Setting | Try changing it if… |
|---|---|
| `header_drop = 0` | Your board came with no pins soldered on. The box gets 11 mm slimmer. |
| `plug_h` | You have a slimmer or right-angled plug. The box gets shorter to match. |
| `strap_w` | Your straps aren't 16 mm. |
| `strap_bars = false` | Your straps have a buckle and won't thread through. You get open channels you just lay the strap into. |
| `strap_slots = false` | You don't want the skids at all. You get four small feet instead. |
| `tent_gap` | You want a wider, flatter tent, or a narrower, taller one. |
| `card_slot_w` | Your paper is thicker, or you laminated it. |
| `paper_tent = false` | You want a plain flat lid. |
| `side_air` | The board is a tight or a sloppy fit side to side. |
| `button_holes = false` | You want a lid with no holes in it at all. |
| `antenna_air` | **Leave this alone**, or at least never below 8. |
| `screw_pilot_d = 4.0` | You'd rather use M3 brass heat-set inserts than self-tappers. |

Change a number, press **F6** then **F7**, print again. That is the whole point
of the file being a design rather than just a model.

> 💡 The button holes have a safety catch. The lid is only about 28 mm across
> and the buttons sit near its edges, so OpenSCAD trims the holes to leave a
> millimetre of lid rather than letting them break out through the side. It
> prints a note in its console window when it does that.
