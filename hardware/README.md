# 🏕️ Building the box

The main [README](../README.md) gets the Campfire Box working. This gets it out
of your hands and onto a tent pole: a printed case, a sensible power supply, and
a slot to stand the join card in.

You need a 3D printer, or a friend with one, or a local library that has one.
Both parts print in about three hours on an ordinary machine, use about 40 g of
plastic, and need **no supports**.

![The two printed parts](enclosure/preview.png)

| File | What it is |
|---|---|
| [`enclosure/campfirebox-enclosure.scad`](enclosure/campfirebox-enclosure.scad) | The design, with every dimension written as a number you can change |
| [`enclosure/campfirebox-base.stl`](enclosure/campfirebox-base.stl) | The tray, ready to print |
| [`enclosure/campfirebox-lid.stl`](enclosure/campfirebox-lid.stl) | The lid, ready to print |
| [`bom.md`](bom.md) | What to buy, and why each thing is there |
| [`power.md`](power.md) | How long it runs, and why two AA batteries won't do |

---

## Step 1: Power — read this before you buy anything

**Use an ordinary USB phone power bank.** A 10,000 mAh one runs the box for
about two days. Get one that advertises a **"low-current mode"** or **"small
device mode"**, because some banks decide a device this quiet has finished
charging and switch themselves off.

**Use a USB-A to USB-C cable** — the old rectangular plug at the power bank end.
Cheap USB-C boards often leave out two small resistors that a USB-C power source
looks for, so a C-to-C cable can simply deliver nothing, with no clue as to why.

Two AA batteries will not do the job. The full explanation, with the arithmetic
and what *would* work, is in [power.md](power.md).

---

## Step 2: Measure your board

The box is cut to fit, so it is worth two minutes with a ruler. Dev boards that
look identical in a photo vary by six or seven millimetres.

Measure these five things:

| Measure | Where | Default in the file |
|---|---|---|
| `board_len` | Length of the green board, **not** counting the aerial tab | 48.3 mm |
| `board_w` | Width across the pin headers | 27.9 mm |
| `antenna_len` | How far the little tab hangs off the far end | 6.5 mm |
| `header_drop` | How far the pins stick **down** underneath | 11 mm |
| `plug_w` / `plug_h` | The plastic part of your USB **plug**, not the socket | 14 × 9.5 mm |

> 💡 **What's the tab?** The metal can on your board is the computer and the
> radio. The thin strip of bare circuit board poking off the end of it is the
> **aerial**. It is not a mistake and it is not broken: it is deliberately
> hanging over the edge so there is nothing underneath it. Everything about the
> shape of this box follows from leaving it alone.

If your numbers match the defaults, **print the supplied STLs and skip to Step
3.** If they don't, open the `.scad` file in [OpenSCAD](https://openscad.org)
(free), change the numbers at the top, and press **F6** then **F7** to save a new
STL. Or, from a terminal in the `hardware/enclosure` folder:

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
| Walls / perimeters | 3 | The printed screw pillars need the meat. |
| Infill | 20 % | It's mostly walls anyway. |
| Supports | **None** | The design has no overhang steeper than 45°. If your slicer wants to add supports, something is wrong — check you haven't rotated a part. |
| Brim | Helpful for the lid | The lid is long and thin and can lift at the corners. |

**Which way up:** both STLs are already oriented correctly. The tray prints
floor-down, the lid prints **smooth-side-down** with its two ribs pointing up.
Don't rotate either one.

---

## Step 4: Put it together

1. **Drop the board in.** The USB socket goes at the end with the two pillars.
   It sits on two rails and is penned in by four little posts. It should drop
   in without force — if you have to push, check your measurements from Step 2.

   Nothing screws to the board. Cheap boards often have no mounting holes, and
   on the ones that do, the pin headers sit so close to the edge that an ordinary
   mounting shelf lands right on the pins. The lid holds it down instead.

2. **Check the far end.** The aerial tab should be hanging in empty air, with
   about a centimetre of nothing between its tip and the end wall. If it is
   touching anything, stop and fix it — this is the one mistake that quietly
   ruins the range.

3. **Slide the lid on.** It goes in from the USB end and slides towards the far
   end. The angled edges hook under a lip inside, so once it's home it can't lift
   off — it can only slide back out. The two ribs underneath should come down
   just clear of the board and press it onto its rails.

4. **Two screws.** M3 × 10 self-tapping, down through the wide tab into the two
   pillars. Firm, not tight: you are cutting a thread in plastic, and it will
   strip if you lean on it. Both screws are at the far end from the aerial, on
   purpose.

5. **Tie the cable down.** Thread a cable tie through the slot in one pillar,
   round the cable, and out through the slot in the other. Leave a gentle loop.
   Now when somebody trips over the cable, the pull goes into the printed box
   rather than into the USB socket, which is the part most likely to snap off.

6. **Stand the card up.** Print `card/join-card.html` (see the main README),
   laminate one of the wallet-sized cards if you can, and slide it into the slot
   along the back. It stands up like a little sign, leaning back slightly so the
   QR code faces people rather than the sky.

7. **Hang it, or stand it.** There is a hole through the back fin at the USB end.
   Thread cord through it and hang the box from a guy line or a branch; it hangs
   face-out with the card showing. Or just stand it on its feet.

---

## Living outdoors

This box is built for **dew, knocks and small hands**, not for rain. That is a
deliberate choice, not a shortcut.

- **It is not waterproof, and shouldn't be.** The board turns about three
  quarters of a watt into heat, all night. Seal that in a box and it makes its
  own condensation, which is worse than the weather. So the box breathes: vents
  low on the front, drain holes in the floor, and the board sitting on rails a
  centimetre above them. Dew landing on the lid runs off the outside; anything
  that does get in falls straight through and out.
- **Bring it in if it rains.** Under a tarp or in a porch it is fine. In a
  downpour it is not.
- **Drop a silica gel sachet in** before a damp weekend. It's 20 cents and it
  soaks up what condenses overnight.
- **The two holes in the lid** reach the `RESET` and `BOOT` buttons without
  opening the box. If you're expecting a heavy dew, a square of electrical tape
  over them is enough — peel it off next time you plug the box into a computer.
  If you'd rather not have them at all, set `button_holes = false` and print
  again.
- **Keep metal away from the far end.** The aerial is there. Don't stand the box
  on a car roof, a tin lid or a folding metal table, and prefer a cord over a
  metal carabiner for hanging it. A wooden table, a tent pole or a branch is
  fine.

---

## Making it fit something else

Every number is at the top of the `.scad` file with a comment saying what it
does. A few you may actually want:

| Setting | Try changing it if… |
|---|---|
| `header_drop = 0` | Your board came with no pins soldered on. The box gets 11 mm slimmer. |
| `side_air` | The board is a tight or a sloppy fit side to side. |
| `headroom` | Something on your board stands taller than about 7 mm. |
| `card_holder = false` | You don't want the sign. You get vents on both sides instead. |
| `button_holes = false` | You want a lid with no holes in it at all. |
| `antenna_air` | **Leave this alone**, or at least never below 8. |
| `screw_pilot_d = 4.0` | You'd rather use M3 brass heat-set inserts than self-tappers. |

Change a number, press **F6** then **F7**, print again. That is the whole point
of the file being a design rather than just a model.
