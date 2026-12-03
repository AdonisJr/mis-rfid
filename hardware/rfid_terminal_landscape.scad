// ============================================================================
//  RFID Attendance Terminal - LANDSCAPE screen, concept styling
//  3.5" ESP32 "yellow" display board (101.4 x 55.6 mm) + RC522 reader
//
//  Styling (from the concept image): chamfered top corners, side "wings" that
//  step in at the waist, blue light lines (under the screen + along the wings),
//  engraved RFID icon, separate silver/white side trims.
//
//  PART (set, then F6 -> Export STL):
//    "front"    black front shell                 print FACE DOWN, no supports
//    "back"     black rear cover                  print flat (wall side down), lip up
//    "trim"     2 side trims  - silver/grey/white print standing as modelled
//    "diffuser" 3 light-line inserts - WHITE/translucent PLA or PETG
//    "test"     thin front slice (~1 h) to test-fit the board FIRST
//    "assembly" preview only
//
//  All X positions are "as seen from the front". Values marked MEASURE are
//  estimates until the real board is measured.
// ============================================================================

PART = "front";

/* ---------------- Display board ---------------- */
PCB_W = 101.4;          // confirmed (seller listing)
PCB_H = 55.6;           // confirmed
PCB_T = 1.6;
HOLE_X = 46.2;          // hole centre half-spacing, long side      MEASURE
HOLE_Y = 24.3;          // hole centre half-spacing, short side     MEASURE
GLASS_W = 85.0;         // LCD glass + touch outline                MEASURE
GLASS_H = 55.5;         //                                          MEASURE
GLASS_OFF_X = 0;        // glass centre offset from board centre    MEASURE
LCD_STACK = 4.5;        // board front surface -> touch surface     MEASURE
ACTIVE_W = 73.44;       // 3.5" 480x320 visible area
ACTIVE_H = 48.96;
ACTIVE_OFF_X = 0;       // visible area offset from glass centre    MEASURE
WIN_MARGIN = 1.5;       // generous: tolerates an off-centre screen (panel border is black anyway)
DISPLAY_CY = 48;        // display centre height in the case

/* ---------------- USB-C access (side wall) ---------------- */
USB_SIDE = -1;          // -1 = LEFT seen from the front (rear photo shows it on the right from behind)
USB_Y = 0;              // offset from board centre                 MEASURE
USB_SLOT_W = 20;        // along the wall - generous because the USB position is not measured
USB_SLOT_H = 10;        // through the depth

/* ---------------- RC522 ---------------- */
RF_W = 60;  RF_H = 40;  // MEASURE (typical)
RF_FLOOR = 1.2;         // plastic over the antenna
RFID_CY = -43;
LABEL = "RFID";

/* ---------------- Case ---------------- */
W = 126;  H = 174;
DEPTH = 38;             // front face -> rear rim
BACK_T = 3;
WALL = 3.2;             // side wall (2.0 left under the trim recess)
FRONT_T = 2.4;
CH = 3;                 // front edge chamfer (printed as 0.5 mm steps)
ROUND = 2;              // corner rounding of the silhouette
LIP_H = 3;  LIP_W = 2;

// Silhouette (concept shape)
TOP_CH   = 12;          // top corner chamfer
WAIST_Y1 = -5;          // where the sides start stepping in
WAIST_Y2 = -20;         // where the step-in ends
WAIST_IN = 6;           // how far the lower sides step in
BOT_CH   = 16;          // bottom corner chamfer

// Side trims (silver band)
SEPARATE_TRIMS = false; // false = sides are part of the black shell (paint them silver)
                        // true  = recesses + separate "trim" parts in another colour
TRIM_T  = 1.2;
BAND_Z0 = 18;           // trims start this far back from the front face

// Light lines
LED_W  = 3;
BAR_Y  = 14;  BAR_LEN = 56;
WING   = [[50, -8], [46, -24], [46, -58]];   // right wing line (mirrored for left)

// Screws
BOSS_D = 8;  BOSS_BORE = 2.8;               // M3 self-tapping
COVER_SCREW_D = 3.4;  COVER_CS_D = 7;
PAD_W = 7;  PAD_H = 9;                      // solid display pads: drill your own pilot holes
BOSS_POS = [[-56, 64], [56, 64], [-44, -70], [44, -70]];

KEYHOLES = [[0, 58], [0, -48]];             // device slides DOWN onto 2 wall screws

$fn = 48;

/* ---------------- Derived ---------------- */
STAND_H = LCD_STACK + 1.5;                  // extra room; fill any gap with foam tape
PCB_Z   = FRONT_T + STAND_H;
USB_Z   = PCB_Z + PCB_T + 1.6;              // connector sits on the rear of the PCB
HOLES   = [for (sx = [-1, 1], sy = [-1, 1]) [sx*HOLE_X, DISPLAY_CY + sy*HOLE_Y]];
BAR_PTS = [[-BAR_LEN/2, BAR_Y], [BAR_LEN/2, BAR_Y]];
WING_L  = [for (p = WING) [-p[0], p[1]]];

PAD_X   = GLASS_W/2 + abs(GLASS_OFF_X) + 0.7 + PAD_W/2;   // pads start 0.7 mm outside the glass
echo(str("Display pads cover hole X from ", PAD_X - PAD_W/2 + 1.5, " to ", PAD_X + PAD_W/2 - 1.5,
         " (estimated hole X = ", HOLE_X, ")"));
echo(str("Board top to top wall: ", H/2 - WALL - (DISPLAY_CY + PCB_H/2), " mm"));
echo(str("Board side to side wall: ", W/2 - WALL - PCB_W/2, " mm"));

/* ---------------- 2D helpers ---------------- */
function sil_pts() = let(r = [
    [W/2 - TOP_CH, H/2], [W/2, H/2 - TOP_CH],
    [W/2, WAIST_Y1], [W/2 - WAIST_IN, WAIST_Y2],
    [W/2 - WAIST_IN, -H/2 + BOT_CH], [W/2 - WAIST_IN - BOT_CH, -H/2]
]) concat(r, [for (i = [len(r) - 1 : -1 : 0]) [-r[i][0], r[i][1]]]);

module sil2d(d = 0) {
    offset(delta = d) offset(r = ROUND) offset(delta = -ROUND) polygon(sil_pts());
}

module rrect2d(w, h, r) { offset(r) square([w - 2*r, h - 2*r], center = true); }

module path2d(pts, w) {
    for (i = [0 : len(pts) - 2]) hull() {
        translate(pts[i]) circle(d = w);
        translate(pts[i + 1]) circle(d = w);
    }
}

module trim_zone2d() {
    for (s = [-1, 1])
        translate([s > 0 ? W/2 - WAIST_IN - 6 : -(W/2 + 1), -H/2 + BOT_CH])
            square([WAIST_IN + 7, H - TOP_CH - BOT_CH]);
}

module trim_ring2d() {
    intersection() {
        difference() { sil2d(); sil2d(-TRIM_T); }
        trim_zone2d();
    }
}

module ring2d(r_out, w) { difference() { circle(r_out); circle(r_out - w); } }

module rfid_icon2d() {
    translate([5, 2]) rotate(-15) difference() {
        offset(2) square([20, 12], center = true);
        offset(0.8) square([20, 12], center = true);
    }
    translate([-9, 2]) intersection() {
        for (r = [5, 9, 13]) ring2d(r, 1.5);
        translate([-16, -10]) square([16, 20]);
    }
    translate([0, -14])
        text(LABEL, size = 5.5, halign = "center", valign = "center",
             font = "Liberation Sans:style=Bold");
}

/* ---------------- Front shell ---------------- */
module shell_outer() {
    // stepped chamfer (works for the non-convex silhouette)
    for (i = [0 : 5])
        translate([0, 0, i*CH/6]) linear_extrude(CH/6 + 0.01) sil2d(-(CH - (i + 1)*CH/6));
    translate([0, 0, CH]) linear_extrude(BAND_Z0 - CH + 0.01) sil2d();
    // rear section with recesses for the side trims
    translate([0, 0, BAND_Z0]) linear_extrude(DEPTH - BAND_Z0)
        difference() { sil2d(); if (SEPARATE_TRIMS) trim_ring2d(); }
}

module front_cuts() {
    // cavity
    translate([0, 0, FRONT_T]) linear_extrude(DEPTH) sil2d(-WALL);
    // screen window with 45 deg bevel
    ww = ACTIVE_W + 2*WIN_MARGIN;  wh = ACTIVE_H + 2*WIN_MARGIN;
    translate([GLASS_OFF_X + ACTIVE_OFF_X, DISPLAY_CY, 0]) hull() {
        translate([0, 0, -0.01]) linear_extrude(0.01) rrect2d(ww + 3, wh + 3, 2.5);
        translate([0, 0, 1.5])   linear_extrude(FRONT_T) rrect2d(ww, wh, 1);
    }
    // light lines
    translate([0, 0, -1]) linear_extrude(FRONT_T + 2) {
        path2d(BAR_PTS, LED_W);
        path2d(WING, LED_W);
        path2d(WING_L, LED_W);
    }
    // thin skin over the RC522
    translate([0, RFID_CY, RF_FLOOR]) linear_extrude(FRONT_T) rrect2d(RF_W + 3, RF_H + 3, 1);
    // engraved icon
    translate([0, RFID_CY, -0.01]) linear_extrude(0.5) rfid_icon2d();
    // USB-C side opening
    translate([USB_SIDE*W/2, DISPLAY_CY + USB_Y, USB_Z])
        cube([2*WALL + 6, USB_SLOT_W, USB_SLOT_H], center = true);
    // convection vents: bottom wall (air in) and top wall (air out)
    for (x = [-16 : 8 : 16], y = [-H/2, H/2])
        translate([x, y, (BAND_Z0 + DEPTH)/2]) cube([2.2, 2*WALL + 4, 12], center = true);
}

module front_adds() {
    // rear-cover screw bosses
    for (p = BOSS_POS) translate([p[0], p[1], FRONT_T - 0.01])
        difference() { cylinder(d = BOSS_D, h = DEPTH - FRONT_T); cylinder(d = BOSS_BORE, h = DEPTH); }
    // display support pads: solid, placed just outside the glass, under the board's corner holes.
    // Mark the real hole positions through the board and drill 2.5 mm pilots (or use foam tape).
    for (sx = [-1, 1], sy = [-1, 1])
        translate([sx*PAD_X, DISPLAY_CY + sy*HOLE_Y, FRONT_T - 0.01 + STAND_H/2])
            cube([PAD_W, PAD_H, STAND_H], center = true);
    // corner guides that centre the board (flush with its rear surface)
    for (sx = [-1, 1], sy = [-1, 1])
        translate([sx*(PCB_W/2 + 0.5), DISPLAY_CY + sy*(PCB_H/2 + 0.5), FRONT_T - 0.01])
            mirror([sx < 0 ? 1 : 0, 0, 0]) mirror([0, sy < 0 ? 1 : 0, 0])
                translate([0, -8, 0]) { cube([1.2, 9.2, STAND_H + PCB_T]); translate([-8, 8, 0]) cube([9.2, 1.2, STAND_H + PCB_T]); }
    // RC522 corner locators (outside the board outline, standing on the thin skin)
    for (sx = [-1, 1], sy = [-1, 1])
        translate([sx*(RF_W/2 + 0.3), RFID_CY + sy*(RF_H/2 + 0.3), RF_FLOOR - 0.01])
            mirror([sx < 0 ? 1 : 0, 0, 0]) mirror([0, sy < 0 ? 1 : 0, 0])
                translate([0, -6, 0]) { cube([1.2, 7.2, 4]); translate([-6, 6, 0]) cube([7.2, 1.2, 4]); }
}

module front_shell() {
    mirror([1, 0, 0]) {             // built face-down: mirror so text and X read correctly from the front
        difference() { shell_outer(); front_cuts(); }
        front_adds();
    }
}

/* ---------------- Rear cover ---------------- */
module back_cover() {
    difference() {
        union() {
            linear_extrude(BACK_T) sil2d();
            translate([0, 0, BACK_T - 0.01]) linear_extrude(LIP_H) difference() {
                sil2d(-(WALL + 0.25));
                sil2d(-(WALL + 0.25 + LIP_W));
                for (p = BOSS_POS) translate(p) circle(d = BOSS_D + 1.5);   // clears the bosses
            }
        }
        for (p = BOSS_POS) {
            translate([p[0], p[1], -1]) cylinder(d = COVER_SCREW_D, h = BACK_T + LIP_H + 3);
            translate([p[0], p[1], -0.01])                              // 90 deg countersink
                cylinder(d1 = COVER_CS_D, d2 = COVER_SCREW_D, h = (COVER_CS_D - COVER_SCREW_D)/2);
        }
        // keyholes: narrow slot ABOVE the round hole
        for (k = KEYHOLES) translate([k[0], k[1], -1]) {
            cylinder(d = 8.5, h = BACK_T + 2);
            translate([-2.1, 0, 0]) cube([4.2, 9, BACK_T + 2]);
        }
        // vents
        for (i = [-2 : 2]) translate([0, 10 + i*6, -1]) linear_extrude(BACK_T + 2) rrect2d(42, 2.2, 1);
    }
}

/* ---------------- Side trims ---------------- */
module trims() {
    linear_extrude(DEPTH - BAND_Z0 - 0.2) offset(delta = -0.15) trim_ring2d();
}

/* ---------------- Diffusers ---------------- */
module diffuser(pts) {
    linear_extrude(1) path2d(pts, LED_W + 4);                          // flange (inside)
    translate([0, 0, 0.99]) linear_extrude(FRONT_T - 0.2) path2d(pts, LED_W - 0.3);
}
module diffusers_print() {
    translate([0, -BAR_Y]) diffuser(BAR_PTS);
    translate([-36, 70]) diffuser(WING);
    translate([36, 70]) diffuser(WING_L);
}

/* ---------------- Test fit ---------------- */
module test_fit() {
    intersection() {
        front_shell();
        translate([-W, -H, -1]) cube([2*W, 2*H, PCB_Z + 2.5]);
    }
}

/* ---------------- Assembly ---------------- */
module assembly() {
    color("#1b1d21") front_shell();
    if (SEPARATE_TRIMS)
        color("#d9dde2") mirror([1, 0, 0]) translate([0, 0, BAND_Z0 + 0.1]) trims();
    color("#24272c") translate([0, 0, DEPTH + BACK_T]) mirror([0, 0, 1]) back_cover();
    color("#4da3ff") mirror([1, 0, 0])
        for (pts = [BAR_PTS, WING, WING_L])
            translate([0, 0, FRONT_T + 1]) mirror([0, 0, 1]) diffuser(pts);
    mirror([1, 0, 0]) {
        color("#1e3a8a") translate([GLASS_OFF_X, DISPLAY_CY, FRONT_T]) linear_extrude(LCD_STACK - 0.01)
            square([GLASS_W, GLASS_H], center = true);
        color("#d5a51a") translate([0, DISPLAY_CY, PCB_Z]) linear_extrude(PCB_T)
            square([PCB_W, PCB_H], center = true);
        color("#2467b5") translate([0, RFID_CY, RF_FLOOR]) linear_extrude(PCB_T)
            square([RF_W, RF_H], center = true);
    }
}

/* ---------------- Output ---------------- */
if      (PART == "front")    front_shell();
else if (PART == "back")     back_cover();
else if (PART == "trim")     trims();
else if (PART == "diffuser") diffusers_print();
else if (PART == "test")     test_fit();
else                         assembly();
