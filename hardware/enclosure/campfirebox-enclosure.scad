// =============================================================================
//  Campfire Box - printable enclosure
// =============================================================================
//
//  A two-piece box for an ESP32 dev board: a tray the board drops into, and a
//  lid that slides on and is held by two screws.
//
//  Everything you might need to change is in the SETTINGS block below. All the
//  numbers are millimetres. If your board is a slightly different size, change
//  the five numbers under "Your board" and render again. You do not need to
//  understand the rest of the file.
//
//  Three ideas run through the whole design, and they are worth knowing before
//  you start moving numbers around:
//
//  1. THE ANTENNA NEEDS AIR. The little tab hanging off the end of the metal
//     can is the Wi-Fi aerial. Plastic near it is a small problem; metal near
//     it is a big one. So the box leaves a deliberately empty bay at that end,
//     and both lid screws live at the far (USB) end, about 65 mm away.
//
//  2. THE BOARD IS HELD, NOT SCREWED. Cheap dev boards often have no mounting
//     holes, and their header pins sit barely a millimetre in from the edge of
//     the circuit board, so the usual "shelf round the inside" would land right
//     on the pins. Instead the board rests on two rails well inside the pin
//     rows, is boxed in by four posts, and is pressed down by two ribs on the
//     lid. Nothing is screwed to the board at all.
//
//  3. IT BREATHES DOWNWARDS. The vents and drain holes are all low down or in
//     the floor, and the lid has no openings except the two button holes. Dew
//     settling on top runs off the outside; anything that does get in falls
//     straight through. That is also why this box is NOT waterproof, and
//     should not be: a sealed box with a warm regulator inside just collects
//     its own condensation.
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
// Set this to 0 if your board came with no pins fitted: the box then comes
// out about 11 mm slimmer.
header_drop = 11.0;

/* [Your USB cable] */
// The hole in the end wall has to pass the PLUG, not the socket. Measure the
// plastic part of your cable's plug and add a millimetre. A slim or
// right-angled plug is kinder to the box than a big chunky one.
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
button_hole_d = 7.0;

/* [Extras] */
// A slot along the back that holds the printed join card up like a little sign.
card_holder = true;
// How thick that card is. 1.6 suits ordinary paper on card, or a laminated
// card. Make it bigger if yours is thicker; it wants to be a push fit.
card_slot_w = 1.6;
// Little feet, so the drain holes are held clear of a wet picnic table.
feet = true;
// A slot through each of the two front pillars. Thread a zip tie through to
// take the strain off the USB socket, or a cord through both to hang the box.
tie_slots = true;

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
// Headroom above the board, for the metal can, the USB socket and any tall
// capacitor. Raise it if something on your board stands taller than ~7 mm.
headroom = 8.0;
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

// Up the height. z = 0 is the outside of the floor.
stand_h = header_drop + 1.5;           // room under the board for the pins
pcb_z   = floor_th + stand_h;          // top face of the floor rails
lid_z   = pcb_z + board_th + headroom; // underside of the lid
box_h   = lid_z + lid_th;              // the lid finishes flush with the walls

// Where the board is gripped: outside the metal can, inside the pin rows.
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
lid_x0  = -porch_d;
lid_x1  = box_len - wall - 0.4;
lid_w   = inner_w - 0.6;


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

// A sloping back-rest along the back wall. Most of its length is a slot that
// the printed join card drops into; the first bit, at the USB end, is left
// solid and carries the hole you hang the box up by.
//
// Two reasons the hanging hole lives here and not at the other end: a cord or
// a metal clip wants to be as far from the antenna as possible, and hanging
// the box from its back wall means it dangles face-out with the card showing.
// Its shape matters more than it looks. The card slot needs to be about 10 mm
// deep, so the part it is cut into has to be a straight fin of constant
// thickness - on a simple wedge the slot breaks out through the sloping face
// before it is deep enough to hold anything. So: a wedge up off the wall to
// get the height (which is what makes it printable with no support), and then
// a straight fin above that with the slot in it.
module card_rest() {
    cx0  = 7;                      // where the rest starts
    cx1  = box_len - 7;            // where it ends
    sx0  = 23;                     // where the card slot starts
    out  = 9.0;                    // how far it stands off the wall
    fin_z  = 12.0;                 // where the wedge stops and the fin starts
    hang_x = 14.5;
    hang_y = box_w/2 + out/2;
    difference() {
        union() {
            // The wedge. Leaning out 9 mm over 12 mm of height is about 37
            // degrees off vertical: well within what a printer will do in
            // mid-air.
            hull() {
                blk(cx0, cx1, box_w/2 - 1.0, box_w/2 + 0.01, 0, 1);
                blk(cx0, cx1, box_w/2 - 1.0, box_w/2 + out, fin_z, fin_z + 1);
            }
            // The straight fin the card slot is cut into.
            blk(cx0, cx1, box_w/2 - 1.0, box_w/2 + out, fin_z, lid_z);
            // The near end is left solid and taken up to the top of the box,
            // to give the hanging hole something to go through.
            blk(8, sx0 - 2, box_w/2 - 1.0, box_w/2 + out, lid_z, box_h);
        }
        // The card slot, leaning back a few degrees so the card tips away from
        // you rather than flopping forward.
        translate([sx0, box_w/2 + out/2, lid_z + 2])
            rotate([-6, 0, 0])
                blk(0, cx1 - sx0 + 1, -card_slot_w/2, card_slot_w/2, -12, 1);
        // The hanging hole. Straight down, so it needs no support; it comes
        // out through the sloping underside of the wedge.
        translate([hang_x, hang_y, -1]) cylinder(h = box_h + 2, d = 5.0);
    }
}

module tray() {
    difference() {
        union() {
            tray_shell();
            lid_shelf();
            board_cradle();
            porch();
            if (card_holder) card_rest();
            if (feet) for (sx = [9, box_len - 9], sy = [-1, 1])
                translate([sx, sy*(box_w/2 - 6), -1.8])
                    cylinder(h = 2.0, r = 4.5);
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

        // A slot through each pillar, low down, for a zip tie round the cable.
        // Tying the cable low puts a gentle bend in it, so a tug on the cable
        // pulls against the box rather than against the USB socket.
        if (tie_slots) for (s = [-1, 1])
            translate([0, s*screw_y, 0])
                yslot(screw_x, 8.0, 1.75, 2.5, 12);

        // Drain holes in the floor, between the rails and clear of the pins.
        for (sx = [0.18, 0.38, 0.58, 0.78])
            blk(pcb_x0 + board_len*sx, pcb_x0 + board_len*sx + 3.2,
                -6, 6, -1, floor_th + 1);

        // Vents low down the front wall, below the level of the board, so that
        // dew landing on the box cannot run straight in. Air comes up through
        // the drain holes in the floor and out here.
        // Cut through the wall only: these must not nibble into the rails the
        // board stands on.
        // The back wall only gets vents if the card rest is not there, since
        // the card rest sits flat against it.
        for (sx = [0.2, 0.4, 0.6, 0.8])
            translate([0, -(box_w/2 - wall/2), 0])
                yslot(box_len*sx, floor_th + 4.5, 1.3, 2.5, wall + 2);
        if (!card_holder) for (sx = [0.2, 0.4, 0.6, 0.8])
            translate([0, box_w/2 - wall/2, 0])
                yslot(box_len*sx, floor_th + 4.5, 1.3, 2.5, wall + 2);
    }
}


// ======================== THE LID ============================================

module lid() {
    difference() {
        union() {
            // The sliding plate. Wider at the bottom than at the top, so its
            // 45-degree edges hook under the lip inside the tray.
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
            // Two ribs that press the board down onto its rails. They start
            // past the buttons, so they cannot come down on top of one.
            for (s = [-1, 1])
                blk(pcb_x0 + 15, pcb_x1 - 2, s*(clamp_y - 1.2), s*(clamp_y + 1.2),
                    pcb_z + board_th + 0.2, lid_z + 0.01);
        }

        // Screw holes over the two pillars.
        for (s = [-1, 1])
            translate([screw_x, s*screw_y, lid_z - 1])
                cylinder(h = lid_th + 2, d = screw_free_d);

        // Button holes.
        if (button_holes) for (y = [button_y_a, -button_y_b])
            translate([pcb_x0 + button_x, y, lid_z - 1])
                cylinder(h = lid_th + 2, d = button_hole_d);
    }
}


// ======================== RENDER =============================================

if (part == "base" || part == "both") tray();

if (part == "lid")
    // Laid flat, smooth face down, so the ribs build upwards and nothing
    // needs support.
    translate([0, 0, lid_z + lid_th]) rotate([180, 0, 0]) lid();

if (part == "both")
    translate([0, box_w + 14, 0]) lid();
