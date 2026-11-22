// =============================================================================
//  Campfire Box - printable enclosure
// =============================================================================
//
//  A two-piece box for an ESP32 dev board, meant to be strapped to the top of
//  a USB power bank (or just to sit on a table with a cable to a USB charger).
//
//  Everything you might need to change is in the SETTINGS block below. All the
//  numbers are millimetres. If your board is a slightly different size, change
//  the five numbers under "Your board" and render again. You do not need to
//  understand the rest of the file.
//
//  Four ideas run through the whole design, and they are worth knowing before
//  you start moving numbers around:
//
//  1. THE ANTENNA NEEDS AIR. The little tab hanging off the end of the metal
//     can is the Wi-Fi aerial. Plastic near it is a small problem; metal near
//     it is a big one. So the box leaves a deliberately empty bay at that end,
//     and both lid screws live at the far (USB) end, about 65 mm away.
//
//  2. THE BOARD IS PENNED IN, NOT SCREWED DOWN. Cheap dev boards often have no
//     mounting holes, and their header pins sit barely a millimetre in from the
//     edge of the circuit board, so the usual "shelf round the inside" would
//     land right on the pins. Instead the board rests on two rails well inside
//     the pin rows and is boxed in by four posts. A scrap of self-adhesive foam
//     on the inside of the lid presses it down. Nothing is screwed to it.
//
//  3. IT BREATHES DOWNWARDS. The vents and drain holes are all low down or in
//     the floor, and the lid has no openings except the two button holes. Dew
//     settling on top runs off the outside; anything that does get in falls
//     straight through. That is also why this box is NOT waterproof, and should
//     not be: a sealed box with a warm regulator inside just collects its own
//     condensation.
//
//  4. IT RIDES ON A POWER BANK. The underside is a pair of skids slightly wider
//     than the box, with two lanes across them for 16 mm hook-and-loop straps.
//     Strap the box to the bank and the whole thing becomes one object.
//
//  On top, two rails hold a folded strip of paper standing up like a little
//  tent: a drawn campfire on one side, the Wi-Fi QR code and instructions on
//  the other.
// =============================================================================


// ======================== SETTINGS ===========================================

/* [What to render] */
// Render one piece at a time when you export. "both" is just for looking at.
part = "both";  // [base, lid, both]

/* [Your board] */
// Length of the green circuit board, from the USB end to the far edge.
// Do NOT include the antenna tab that hangs off the end.
board_len   = 48.3;
// Width of the green circuit board, across the pin headers.
board_w     = 27.9;
// Thickness of the green circuit board. 1.6 is almost always right.
board_th    = 1.6;
// How far the antenna tab hangs off the far end of the board.
antenna_len = 6.5;
// How far the header pins stick DOWN below the board, after soldering.
// Measure this one. It is the single biggest thing driving the height of the
// box - set it to 0 for a board with no pins fitted and the box loses a
// centimetre.
header_drop = 10.0;

/* [Your USB cable] */
// The hole in the end wall has to pass the PLUG, not the socket. Measure the
// plastic part of your cable's plug and add a millimetre.
// This also sets how tall the box is: the plug sits centred on the socket, so
// the lid has to clear the top of the plug, not the top of the components. A
// slim or right-angled plug gives you a visibly smaller box.
plug_w = 14.0;
plug_h = 9.5;
// How far the USB socket sticks out past the edge of the circuit board.
usb_proud = 1.5;

/* [Reset and BOOT buttons] */
// Two holes in the lid, so you can reach the buttons without opening the box.
button_holes = true;
// How far the buttons sit from the USB end of the circuit board, and how far
// out from the middle line. Measure to the centre of each button.
button_x   = 6.5;
button_y_a = 11.0;   // one side
button_y_b = 11.0;   // the other side
// Keep this small. The lid is only about 28 mm across, and the buttons sit
// near its edges, so a big hole breaks out through the side instead of being
// a hole. Whatever you put here is trimmed to leave a millimetre of lid, and
// OpenSCAD prints a note in its console if it had to trim it. Four or five
// millimetres is plenty to get a fingertip or a pencil onto a button.
button_hole_d = 5.0;

/* [Straps and footprint] */
// Lanes underneath for hook-and-loop straps, to hold the box on a power bank.
strap_slots = true;
// Width of your straps. 16 is the common size.
strap_w = 16.0;
// How far the skids stand the box up, which is also how tall the strap lane is.
skid_h = 5.5;
// How much wider than the box the skids are, in total. This is the "footprint"
// that stops it rocking about on a power bank.
skid_spread = 8.0;
// Little bars across the bottom of each lane, turning the open channel into a
// slot you thread the strap through. Set false if you would rather just lay
// the strap in the channel - easier with a strap that has a buckle on it.
strap_bars = true;

/* [The paper tent on top] */
// Two rails on the lid holding a folded strip of paper upright, like a tent.
paper_tent = true;
// How far apart the two grooves are. This sets how wide the tent sits.
tent_gap = 21.0;
// Slot width. 1.4 suits one thickness of ordinary paper or thin card; make it
// wider for thick card. It wants to be a firm push fit.
tent_slot_w = 1.4;
// How tall the rails stand, and how deep the paper goes in.
tent_rail_h = 4.0;
tent_slot_d = 4.5;

/* [Printing and fit] */
// Wall thickness. 2.4 is six passes of a 0.4 mm nozzle: stiff enough to be
// knocked off a camp table.
wall = 2.4;
floor_th = 2.0;
lid_th   = 2.0;
// Air gap each side of the board. Make it bigger if your board is a tight fit.
side_air = 0.5;
// Air between the antenna tab and the end wall. Do not go below about 8.
antenna_air = 10.0;
// Clear space above the board. This is worked out from the USB plug further
// up, because that is what actually needs the room - but never less than this,
// so there is always space for the metal can and a tall capacitor.
headroom_min = 5.0;
// Outside corner radius.
corner_r = 3.0;
// Pilot hole for the lid screws. 2.6 suits an M3 self-tapping screw driven
// straight into plastic. For M3 brass heat-set inserts instead, use 4.0.
screw_pilot_d = 2.6;
screw_free_d  = 3.4;

$fn = 48;


// ======================== WORKED-OUT SIZES ===================================
// Nothing below here needs editing for an ordinary build.

// Along the length. x = 0 is the outside face of the USB end wall.
usb_gap  = 2.5;                        // room for the socket and the stop posts
pcb_x0   = wall + usb_gap;             // USB-end edge of the board
pcb_x1   = pcb_x0 + board_len;         // far edge of the board
ant_tip  = pcb_x1 + antenna_len;       // tip of the antenna tab
box_len  = ant_tip + antenna_air + wall;

// Across the width. y = 0 is the middle line.
inner_w = board_w + 2 * side_air;
box_w   = inner_w + 2 * wall;

// Up the height. z = 0 is the top of the skids, i.e. the outside of the floor.
// The headroom comes from the USB plug: the socket centre sits 1.6 mm above
// the board, the plug is centred on it and half of it sticks up, and the wall
// above that wants about 1.5 mm of meat.
headroom = max(headroom_min, 1.6 + plug_h/2 + 1.5);
stand_h  = header_drop + 1.5;          // room under the board for the pins
pcb_z    = floor_th + stand_h;         // top face of the floor rails
lid_z    = pcb_z + board_th + headroom;// underside of the lid
box_h    = lid_z + lid_th;             // the lid finishes flush with the walls

// Where the board is supported: outside the metal can, inside the pin rows.
clamp_y = 10.3;
ledge   = 2.0;                         // how far the lid shelf reaches inwards

// The porch: two pillars outside the USB wall that carry the lid screws.
porch_d   = 9.0;
porch_gap = 17.0;                      // the gap the cable comes out through
screw_y   = (porch_gap / 2 + box_w / 2) / 2;
screw_x   = -porch_d / 2;

// The USB socket, and so the cable, sits this high up.
usb_z = pcb_z + board_th + 1.6;

// How far back the mouth has to be cut for the lid to slide in past the
// rounded inside corners and the start of the lip.
entry_x = wall + lid_th + corner_r + 1.0;

// The lid.
lid_x0 = -porch_d;
lid_x1 = box_len - wall - 0.4;
lid_w  = inner_w - 0.6;

// The skids and the strap lanes.
skid_w   = box_w + skid_spread;
lane_w   = strap_w + 1.5;              // a little slack so the strap feeds
lane_c1  = box_len * 0.28;             // where the two lanes sit along the box
lane_c2  = box_len * 0.72;
bar_h    = 1.5;                        // thickness of the retaining bars

// Where the floor drains go: in the three gaps the strap lanes leave, so that
// a strap is never lying across a drain hole.
lane_mid = (lane_c1 + lane_c2) / 2;
drain_spots = [ (wall + lane_c1 - lane_w/2) / 2,
                lane_mid - 2.6,
                lane_mid + 2.6,
                (lane_c2 + lane_w/2 + box_len - wall) / 2 ];

// Button holes, trimmed so they cannot break out through the edge of the lid.
btn_d = min(button_hole_d,
            2 * (lid_w/2 - max(button_y_a, button_y_b) - 1.0));
echo(button_hole_diameter_used = btn_d);
if (btn_d < button_hole_d - 0.01)
    echo("NOTE: button holes trimmed to fit the lid - see button_hole_d");
if (btn_d < 2.5)
    echo("WARNING: no room for button holes. Set button_holes = false, or check button_y_a / button_y_b");

// The paper tent. Kept clear of the button holes at the USB end.
tent_x0 = pcb_x0 + button_x + btn_d/2 + 2.5;
tent_x1 = box_len - 6;
tent_rail_w = 4.5;


// ======================== LITTLE HELPERS =====================================

// A box with rounded corners. x runs 0..l, y is centred on 0, z runs 0..h.
module rbox(l, w, h, r) {
    rr = max(r, 0.4);
    hull() for (sx = [rr, l - rr], sy = [-w/2 + rr, w/2 - rr])
        translate([sx, sy, 0]) cylinder(h = h, r = rr);
}

// A plain block, given by two opposite corners.
module blk(x0, x1, y0, y1, z0, z1) {
    translate([min(x0, x1), min(y0, y1), min(z0, z1)])
        cube([abs(x1 - x0), abs(y1 - y0), abs(z1 - z0)]);
}

// A rounded slot lying on its side, used for the vents and the tie slots.
module yslot(x, z, r, half_len, through) {
    hull() for (s = [-1, 1])
        translate([x, 0, z + s * half_len])
            rotate([90, 0, 0]) cylinder(h = through, r = r, center = true);
}


// ======================== THE TRAY ===========================================

module tray_shell() {
    difference() {
        rbox(box_len, box_w, box_h, corner_r);

        // The hollow inside. It narrows over the top couple of millimetres, and
        // that 45-degree lip is what stops the lid lifting out: the lid's edges
        // are cut to the same angle, so it can only slide.
        hull() {
            translate([wall, 0, floor_th])
                rbox(box_len - 2*wall, inner_w, lid_z - floor_th, corner_r - wall);
            translate([wall + lid_th, 0, box_h - 0.01])
                rbox(box_len - 2*wall - 2*lid_th, inner_w - 2*lid_th, 0.01,
                     corner_r - wall);
        }

        // The mouth the lid slides in through. It has to reach back past both
        // the rounded inside corners and the start of the 45-degree lip,
        // otherwise the lid jams on them before it is even in the box.
        blk(-1, entry_x, -box_w, box_w, lid_z, box_h + 1);
    }
}

// A 45-degree shelf growing out of each long wall for the lid to rest on.
module lid_shelf() {
    for (s = [-1, 1]) hull() {
        blk(wall, box_len - wall, s*inner_w/2, s*(inner_w/2 - ledge),
            lid_z - 0.6, lid_z);
        blk(wall, box_len - wall, s*inner_w/2, s*(inner_w/2 - 0.6),
            lid_z - ledge, lid_z - ledge + 0.6);
    }
}

// Two rails to stand the board on, and four posts to box it in.
module board_cradle() {
    // Rails. They stop short of the far end so nothing sits under the antenna.
    for (s = [-1, 1])
        blk(wall, pcb_x1, s*(clamp_y - 1.2), s*(clamp_y + 1.2), floor_th, pcb_z);

    // Stop posts at the USB end, set wide so they miss the plug hole.
    for (s = [-1, 1])
        blk(wall, pcb_x0, s*8.5, s*11.5, floor_th, pcb_z + 1.5);

    // Stop posts at the far end. Kept lower than the board's top face, so they
    // are nowhere near the height of the antenna tab.
    for (s = [-1, 1])
        blk(pcb_x1, pcb_x1 + 2.5, s*11.0, s*13.5, floor_th, pcb_z + 1.2);
}

// The two pillars outside the USB wall. They carry the lid screws, shield the
// plug from knocks, and give the cable somewhere to be tied down.
module porch() {
    for (s = [-1, 1]) hull() {
        blk(-porch_d, 0, s*porch_gap/2, s*box_w/2, 0, lid_z);
        // tuck the outer face in a little, so it is not a sharp corner
        blk(-porch_d + 1.4, 0, s*porch_gap/2, s*(box_w/2 - 1.4), 0, lid_z);
    }
}

// The underside: three skids a bit wider than the box, with two lanes between
// them for the straps. Printed first-layer-down, the skids are the widest thing
// on the part, so it all grows inwards from there and nothing overhangs.
module skids() {
    // the three blocks of skid, in x
    cuts = [[lane_c1 - lane_w/2, lane_c1 + lane_w/2],
            [lane_c2 - lane_w/2, lane_c2 + lane_w/2]];
    difference() {
        translate([-porch_d, 0, -skid_h])
            rbox(box_len + porch_d, skid_w, skid_h, corner_r);
        // the lanes
        for (c = cuts)
            blk(c[0], c[1], -skid_w, skid_w, -skid_h - 1, 0.01);
    }
    // Bars across the bottom of each lane at both sides, so the lane becomes a
    // slot the strap threads through rather than an open channel.
    if (strap_bars) for (c = cuts, s = [-1, 1])
        blk(c[0], c[1], s*(skid_w/2 - 4.0), s*skid_w/2, -skid_h, -skid_h + bar_h);
}

module tray() {
    difference() {
        union() {
            tray_shell();
            lid_shelf();
            board_cradle();
            porch();
            if (strap_slots) skids();
            else for (sx = [9, box_len - 9], sy = [-1, 1])
                translate([sx, sy*(box_w/2 - 6), -1.8]) cylinder(h = 2.0, r = 4.5);
        }

        // Hole for the USB plug, through the end wall.
        hull() for (sy = [-1, 1], sz = [-1, 1])
            translate([-1, sy*(plug_w/2 - 1), usb_z + sz*(plug_h/2 - 1)])
                rotate([0, 90, 0]) cylinder(h = wall + 2, r = 1);

        // The gap between the pillars that the cable comes out through.
        blk(-porch_d - 1, 0.01, -porch_gap/2, porch_gap/2, -1, lid_z + 1);

        // Pilot holes for the two lid screws. Kept shallow so they stay well
        // above the tie slots below them.
        for (s = [-1, 1])
            translate([screw_x, s*screw_y, lid_z - 9.5])
                cylinder(h = 10.5, d = screw_pilot_d);

        // A slot through each pillar, low down, for a cable tie round the
        // cable. Tying the cable low puts a gentle bend in it, so a tug pulls
        // against the box rather than against the USB socket.
        for (s = [-1, 1])
            translate([0, s*screw_y, 0])
                yslot(screw_x, 8.0, 1.75, 2.5, 12);

        // Drain holes in the floor, between the rails and clear of the pins.
        for (dx = drain_spots)
            blk(dx - 1.6, dx + 1.6, -6, 6, -1, floor_th + 1);

        // Vents low down both long walls, below the level of the board, so dew
        // landing on the box cannot run straight in. Air comes up through the
        // drain holes in the floor and out here.
        // Their bottom edge sits level with the floor, so they double as
        // scuppers: anything that puddles on the floor runs out of them.
        // Cut through the walls only: they must not nibble into the rails the
        // board stands on.
        for (s = [-1, 1], sx = [0.2, 0.4, 0.6, 0.8])
            translate([0, s*(box_w/2 - wall/2), 0])
                yslot(box_len*sx, floor_th + 3.8, 1.3, 2.5, wall + 2);
    }
}


// ======================== THE LID ============================================

module lid() {
    difference() {
        union() {
            // The sliding plate. Wider at the bottom than at the top, so its
            // 45-degree edges hook under the lip inside the tray. Printed flat
            // on its underside it only ever gets narrower as it goes up, so
            // there is nothing to support.
            hull() {
                translate([0, 0, lid_z])
                    rbox(lid_x1, lid_w, 0.01, corner_r - wall);
                translate([lid_th, 0, lid_z + lid_th - 0.01])
                    rbox(lid_x1 - 2*lid_th, lid_w - 2*lid_th, 0.01,
                         corner_r - wall);
            }
            // The tab that sits on the two pillars outside the box, and fills
            // the mouth the lid slid in through. It is wider than the sliding
            // part, because it never has to pass through the slot - which is
            // what leaves room for the screws.
            translate([lid_x0, 0, lid_z])
                rbox(entry_x - lid_x0, box_w, lid_th, corner_r);
            // The two rails the paper tent stands in.
            if (paper_tent) for (s = [-1, 1])
                hull() {
                    blk(tent_x0, tent_x1,
                        s*(tent_gap/2 - tent_rail_w/2),
                        s*(tent_gap/2 + tent_rail_w/2),
                        lid_z + lid_th - 0.01, lid_z + lid_th + tent_rail_h - 1);
                    // round the top over a bit so it looks finished
                    blk(tent_x0 + 1, tent_x1 - 1,
                        s*(tent_gap/2 - tent_rail_w/2 + 1),
                        s*(tent_gap/2 + tent_rail_w/2 - 1),
                        lid_z + lid_th, lid_z + lid_th + tent_rail_h);
                }
        }

        // The grooves the folded paper drops into. Blind: they stop short of
        // the underside, so they are not holes into the box.
        if (paper_tent) for (s = [-1, 1])
            blk(tent_x0 - 1, tent_x1 + 1,
                s*(tent_gap/2 - tent_slot_w/2), s*(tent_gap/2 + tent_slot_w/2),
                lid_z + lid_th + tent_rail_h + 1,
                lid_z + lid_th + tent_rail_h - tent_slot_d);

        // Screw holes over the two pillars.
        for (s = [-1, 1])
            translate([screw_x, s*screw_y, lid_z - 1])
                cylinder(h = lid_th + 2, d = screw_free_d);

        // Button holes.
        if (button_holes && btn_d >= 2.5) for (y = [button_y_a, -button_y_b])
            translate([pcb_x0 + button_x, y, lid_z - 1])
                cylinder(h = lid_th + 2, d = btn_d);
    }
}


// ======================== RENDER =============================================

if (part == "base" || part == "both") tray();

if (part == "lid")
    // Flat on its underside, rails pointing up. Nothing needs support.
    translate([0, 0, -lid_z]) lid();

if (part == "both")
    translate([0, skid_w + 14, 0]) lid();
