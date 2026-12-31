// tinyDecoders receiver "tree stump" enclosure: same electronics, wiring, screws and bottom plate
// as the desk enclosure (../receiver/receiver.scad), screen in a knot on the side of the stump.
// Units: mm. Shell: wood fill, 0.4 nozzle. Plate: PLA/PETG (the desk plate, with a tongue under the moved Pro Micro).
//
// The plate recesses into the stump underside in the same rectangle as in the desk shell, with the
// same 4 bosses (M3x6). Around that rectangle a solid floor rises at 45° to the round cavity wall.
// Pro Micro moved back (pm_shift) on a plate tongue: its micro-USB socket sits just inside the rear bark, plug
// through a short tunnel; knock-out SMA hole at the rear, in the gap between roots.
//
// Underside: 3 shallow pockets (grip_*) for non-slip silicone dots.
//
// Parts (printable without support):
//   shell: stump, top on the bed                          x1
//   plate: the desk plate with the Pro Micro tongue         x1
// Export:
//   openscad -D 'part="shell"' -o stump_shell.stl stump.scad
//   openscad -D 'part="plate"' -o stump_plate.stl stump.scad
//
// Frame: the receiver's (X width, Y depth, screen side towards -Y, Z up, top of the plate at Z = 0);
// stump axis at the centre of the receiver rectangle. Angles around the axis from +X, counter-clockwise:
// rear (+Y) = 90°, front (screen) = 270°.

use <../receiver/receiver.scad>

/* [Render] */
part = "assembly"; // [assembly, open, cutaway, shell, plate]

/* [Stump] */
stump_r = 40;      // outer radius over the bark ridges (Ø80)
stump_h = 70;      // total height, plate included
top_skin = 3;      // top above the cavity: 2.4 left under the engraved rings
bark_depth = 1.8;  // ridge top -> furrow bottom
bark_ridges = 23;
bark_seed = 7;
bark_wall = 2.4;   // minimum wall, under the furrows (4 perimeters at 0.6; at 0.45 lines, 4 walls + infill)
bark_wander = [2, 4];   // sideways wander of a ridge (amplitude range, mm)...
bark_period = [45, 90]; // ...over this height (range, mm): lean well under 45°

/* [Boards] */
pm_shift = 11;     // Pro Micro moved towards the rear from its desk spot: micro-USB socket close to the bark (RXB6 stays put)

/* [Knot (screen)] */
knot_face = [46, 20]; // flat vertical face carrying the screen
knot_r = 6;           // corner radius of the face
knot_rise = 3.5;      // face proud of the bark ridges, at its centre
knot_side = 0.2;      // sideways spread of the knot per mm inwards (its sides face ±X: no overhang)
oled_lift = 2;        // knot bottom (on the bark) above the top of the antenna

/* [Top] */
ring_n = 7;
ring_depth = 0.6;
ring_w = 1.2;
ring_seed = 3;
pith = [3, -2];       // pith offset from the axis: inner rings off centre, outer ring centred
cracks = [[205, 20], [335, 11]]; // radial cracks from the bark edge: angle (°), length (mm)
crack_w = 1.8;        // width at the bark edge, tapering to a point

/* [Roots] */
roots_n = 4;
root_reach = 8;    // flare at the foot
root_h = 14;
root_hw = 25;      // angular half-width of a root (°)
root_gap_a = 40;   // free sector at the rear (+Y), for the USB plug and the SMA socket
root_seed = 5;

/* [Feet] */
grip_a = [30, 150, 270]; // non-slip silicone dots in the underside: angles (°), clear of the rear (USB, plate tongue)
grip_r = 32;       // centre distance from the axis, in the solid ring between the plate recess and the bark
grip_d = 8;
grip_depth = 0.5;

/* [Mesh] */
n_a = 240;         // points per turn
dz = 1.5;          // height between rings of points

eps = 0.01;

// ---------- from the desk enclosure ----------
box = rcv_box();
wall = rcv_wall();
plate_t = rcv_plate_t();
boss = rcv_boss();   // [boss_d, boss_h, pad_h, pilot_top, screw_pilot]
usb = rcv_usb();     // [pm_x, usb_port_z, usb_plug]
pm = rcv_pm(pm_shift);   // [centre X, width, rear edge Y, socket mouth Y], Pro Micro moved back
sma = rcv_sma();     // [[x, z], d, flat, skin]
oled = rcv_oled();   // [l, w, aa, aa_off, aa_off_y, pin_band, pin_relief, pad, win_m, pocket_clr, win_bevel]
rx = rcv_rx();       // [x0, l, y, w]
ant = rcv_ant();     // [l, d, z]

// ---------- derived ----------
axis = [box[0] / 2, box[1] / 2];
z0 = -plate_t;                       // underside, flush with the plate
z1 = stump_h - plate_t;              // top
r_furrow = stump_r - bark_depth;
r_cav = r_furrow - bark_wall;        // cavity
knot_dist = stump_r + knot_rise;     // knot face from the axis
knot_depth = knot_dist - r_cav / 2;  // knot body reaches into the cavity (cut away there)
oled_z = rcv_stack_top() + oled_lift + knot_face[1] / 2 + knot_rise;   // screen centre
sweep = knot_dist - r_cav + 8;       // board pocket opened inwards and down at 45°: board goes in from the cavity

function adist(a, b) = abs(((a - b) % 360 + 540) % 360 - 180);

// bark: ridges with fixed-seed width and position, wandering sideways with height
period = 360 / bark_ridges;
rj = rands(-0.12, 0.12, bark_ridges, bark_seed);
rh = rands(0.30, 0.42, bark_ridges, bark_seed + 1);   // half-width, in periods
ra = rands(bark_wander[0], bark_wander[1], bark_ridges, bark_seed + 2);
rp = rands(bark_period[0], bark_period[1], bark_ridges, bark_seed + 3);
rph = rands(0, 360, bark_ridges, bark_seed + 4);
function ridge_c(i, z) = (i + rj[i]) * period + ra[i] / stump_r * 180 / PI * sin(360 * z / rp[i] + rph[i]);
function bark(a, z) = max([for (i = [0 : bark_ridges - 1]) let(d = adist(a, ridge_c(i, z)) / (rh[i] * period)) d < 1 ? min(1, 0.8 * (1 + cos(180 * d))) : 0]);

// roots: smooth bumps at the foot, none in the rear gap
root_j = rands(-0.3, 0.3, roots_n, root_seed);
root_k = rands(0.7, 1, roots_n, root_seed + 1);
root_s = 90 + root_gap_a / 2 + root_hw;
root_span = 360 - root_gap_a - 2 * root_hw;
root_a = [for (i = [0 : roots_n - 1]) root_s + (i + 0.5 + root_j[i]) * root_span / roots_n];
function root(a, z) = let(t = (z - z0) / root_h) t >= 1 ? 0 :
  (1 + cos(180 * t)) / 2 * max([0, for (i = [0 : roots_n - 1]) let(d = adist(a, root_a[i]) / root_hw) d < 1 ? root_k[i] * root_reach * (1 + cos(180 * d)) / 2 : 0]);

function radius(a, z) = r_furrow + bark_depth * bark(a, z) + root(a, z);

// growth rings: scaled copies of one wobbly outline, centres drifting from the pith to the axis
ring_jit = rands(-0.15, 0.15, ring_n, ring_seed);
ring_ph = rands(0, 360, 2, ring_seed + 1);
function ring_wob(a) = 1 + 0.04 * sin(2 * a + ring_ph[0]) + 0.025 * sin(5 * a + ring_ph[1]);
ring_r0 = (r_furrow - 1.5 - ring_w / 2) / 1.065;   // outer ring 1.5 inside the furrows at its widest
function ring_r(i) = ring_r0 * pow((i + 1 + (i < ring_n - 1 ? ring_jit[i] : 0)) / ring_n, 0.9);

// ---------- shell ----------
module bark_body() {
  n_z = ceil((z1 - z0) / dz);
  pts = [for (k = [0 : n_z], j = [0 : n_a - 1]) let(z = z0 + k * (z1 - z0) / n_z, a = j * 360 / n_a, r = radius(a, z)) [axis[0] + r * cos(a), axis[1] + r * sin(a), z]];
  faces = concat(
    [[for (j = [0 : n_a - 1]) j]],
    [[for (j = [n_a - 1 : -1 : 0]) n_z * n_a + j]],
    [for (k = [0 : n_z - 1], j = [0 : n_a - 1]) let(j1 = (j + 1) % n_a) [k * n_a + j, (k + 1) * n_a + j, (k + 1) * n_a + j1, k * n_a + j1]]);
  polyhedron(pts, faces);
}

// knot frame: origin at the screen board centre on the knot face, X right, Y up, Z out (towards -Y)
module knot_xf() { translate([axis[0], axis[1] - knot_dist, oled_z]) rotate([90, 0, 0]) children(); }

module rrect(size, r) { offset(r) square([size[0] - 2 * r, size[1] - 2 * r], center = true); }

module knot() {   // top and bottom at 45° (the top becomes an overhang when printed upside down)
  intersection() {
    knot_xf() hull() {
      linear_extrude(eps) rrect(knot_face, knot_r);
      translate([0, 0, -knot_depth]) linear_extrude(eps) rrect([knot_face[0] + 2 * knot_side * knot_depth, knot_face[1] + 2 * knot_depth], knot_r);
    }
    translate([axis[0] - 2 * stump_r, axis[1] - 2 * stump_r, z0]) cube([4 * stump_r, 4 * stump_r, z1 - z0]);
  }
}

// air under the shell above the plate: the desk rectangle and the plate tongue under the moved Pro Micro,
// each widening at 45° from Z = 0 up to the cavity wall
module rect_air() {
  t = rcv_tongue(pm_shift);
  for (r = [[[wall, wall], [box[0] - wall, box[1] - wall]], [t[0] - [1, 1] * rcv_plate_clr(), t[1] + [1, 1] * rcv_plate_clr()]]) {
    in = r[1] - r[0];
    translate([r[0][0], r[0][1], z0 - 1]) cube([in[0], in[1], 1 - z0 + eps]);   // plate recess
    hull() {
      translate([r[0][0], r[0][1], 0]) cube([in[0], in[1], eps]);
      translate([r[0][0] - r_cav, r[0][1] - r_cav, r_cav]) cube([in[0] + 2 * r_cav, in[1] + 2 * r_cav, eps]);
    }
  }
}

module floor_ring() {
  difference() {
    translate([axis[0], axis[1], z0]) cylinder(r = r_cav + eps, h = r_cav, $fn = 120);
    rect_air();
  }
}

module bosses() {   // desk boss positions; each one joined to the cavity wall, full width, top at 45° (overhang-free upside down)
  for (p = rcv_bosses()) {
    r_in = norm(p - axis) - boss[0] / 2;   // rim nearest the axis: the shallowest line of the hull top
    hull() {
      translate([p[0], p[1], boss[2]]) cylinder(d = boss[0], h = boss[1] - boss[2]);
      // slab sunk 2 into the wall (from its facets), as wide as the boss, up to where the 45° line from the rim meets the wall
      translate([axis[0], axis[1], boss[2]]) rotate(atan2(p[1] - axis[1], p[0] - axis[0]))
        translate([r_cav - 0.1, -boss[0] / 2, 0]) cube([2, boss[0], boss[1] - boss[2] + r_cav - 0.1 - r_in]);
    }
  }
}

module shell() {
  difference() {
    union() {
      difference() {
        union() { bark_body(); knot(); }
        translate([axis[0], axis[1], z0 - 1]) cylinder(r = r_cav, h = z1 - top_skin - z0 + 1, $fn = 120);
      }
      floor_ring();
      bosses();
    }
    for (p = rcv_bosses()) translate([p[0], p[1], boss[2] - eps]) cylinder(d = boss[4], h = boss[3] - boss[2]);
    // screen window, pocket and pin groove as on the desk face, bevel on all 4 edges; the pocket opens down into the cavity at 45°
    knot_xf() {
      oled_cuts(bevel_bottom = true);
      hull() { oled_pocket(); translate([0, -sweep, -sweep]) oled_pocket(); }
    }
    // micro-USB plug: tunnel from the socket out through the rear
    translate([usb[0] - usb[2][0] / 2, pm[3] - 1, usb[1] - usb[2][1] / 2]) cube([usb[2][0], stump_r + root_reach + 10, usb[2][1]]);
    // knock-out SMA socket at the rear: hole with a flat, skin left under the furrows
    translate([sma[0][0], axis[1], sma[0][1]]) rotate([-90, 0, 0]) intersection() {
      cylinder(d = sma[1], h = sqrt(r_furrow ^ 2 - (sma[0][0] - axis[0]) ^ 2) - sma[3]);
      translate([-sma[1] / 2, -sma[2] / 2, 0]) cube([sma[1], sma[2], stump_r]);
    }
    // non-slip dots: shallow pockets in the underside for silicone
    for (a = grip_a) translate([axis[0] + grip_r * cos(a), axis[1] + grip_r * sin(a), z0 - 1]) cylinder(d = grip_d, h = 1 + grip_depth, $fn = 48);
    // growth rings and cracks on the top
    translate([axis[0], axis[1], z1 - ring_depth]) linear_extrude(ring_depth + 1) { rings(); cracks(); }
  }
}

module rings() {
  for (i = [0 : ring_n - 1]) {
    c = pith * (1 - (i + 1) / ring_n);
    r = ring_r(i);
    difference() {
      polygon([for (j = [0 : 119]) let(a = j * 3) c + (r * ring_wob(a) + ring_w / 2) * [cos(a), sin(a)]]);
      polygon([for (j = [0 : 119]) let(a = j * 3) c + (r * ring_wob(a) - ring_w / 2) * [cos(a), sin(a)]]);
    }
  }
}

module cracks() {
  for (k = cracks) rotate(k[0]) polygon([
    [stump_r - k[1], 0], [stump_r - k[1] / 2, 1 + crack_w / 4], [stump_r + root_reach + 1, crack_w / 2],
    [stump_r + root_reach + 1, -crack_w / 2], [stump_r - k[1] / 2, 1 - crack_w / 4]]);
}

module oled_gauge() { knot_xf() oled_board(); }

module gauges() {   // plate and boards in place
  color("#c8c0a8") plate(pm_shift);
  promicro(pm_shift); rxb6(); oled_gauge();
}

module assembled() {
  color("#8a6a48", 0.45) shell();
  gauges();
}

// ---------- checks ----------
function in_rrect(p, size, r, m) = let(q = [max(abs(p[0]) - (size[0] / 2 - r), 0), max(abs(p[1]) - (size[1] / 2 - r), 0)])
  norm(q) <= r - m && abs(p[0]) <= size[0] / 2 - m && abs(p[1]) <= size[1] / 2 - m;
win = [oled[2][0] + 2 * oled[8], oled[2][1] + 2 * oled[8]];
win_x = [oled[3] - win[0] / 2 - oled[10], oled[3] + win[0] / 2 + oled[10]];   // window + bevel on the face
win_y = [oled[4] - win[1] / 2 - oled[10], oled[4] + win[1] / 2 + oled[10]];
pocket = [oled[0] / 2 + oled[9], oled[1] / 2 + oled[9]];
usb_a = asin((max(abs(usb[0] - usb[2][0] / 2 - axis[0]), abs(usb[0] + usb[2][0] / 2 - axis[0]))) / r_furrow);
sma_a = asin((abs(sma[0][0] - axis[0]) + sma[1] / 2) / r_furrow);

for (p = rcv_bosses()) assert(norm(p - axis) + boss[0] / 2 + 1 <= r_cav, "Boss outside the cavity");
for (x = [rx[0], rx[0] + rx[1]], y = [rx[2], rx[2] + rx[3]]) assert(norm([x, y] - axis) + 1 <= r_cav, "RXB6 against the inner wall");
for (x = [rx[0] + rx[1] - ant[0], rx[0] + rx[1]]) assert(norm([x, rx[2] + rx[3] / 2] - axis) + ant[1] / 2 + 1 <= r_cav, "Antenna against the inner wall");
assert(oled_z - knot_face[1] / 2 - knot_rise >= rcv_stack_top() + oled_lift, "Knot not above the antenna");
assert(oled_z + knot_face[1] / 2 + knot_rise + 2 <= z1 - top_skin, "Knot too high: reaches the top");
for (x = win_x, y = win_y) assert(in_rrect([x, y], knot_face, knot_r, 2), "Screen window outside the knot face");
for (x = [-1, 1] * pocket[0], y = [-1, 1] * pocket[1]) assert(in_rrect([x, y], knot_face, knot_r, 1.5), "Screen pocket outside the knot");
for (a = root_a) assert(adist(a, 90) >= root_gap_a / 2 + root_hw, "Root in the rear gap");
assert(usb_a <= root_gap_a / 2, "USB tunnel outside the rear gap");
assert(sma_a <= root_gap_a / 2 || sma[0][1] - sma[1] / 2 > z0 + root_h, "SMA hole on a root");
for (x = [-1, 1] * pm[1] / 2) assert(norm([pm[0] + x, pm[2]] - axis) + 1 <= r_cav, "Pro Micro against the inner wall");
for (x = [-1, 1] * usb[2][0] / 2) assert(norm([pm[0] + x, pm[3]] - axis) + 0.3 <= r_cav, "USB socket in the inner wall");
for (x = [0, 1], y = [0, 1]) let(t = rcv_tongue(pm_shift)) assert(norm([t[x][0], t[y][1]] - axis) + 2 * rcv_plate_clr() <= r_cav, "Plate tongue outside the cavity");
function rect_gap(c, r) = norm([max(r[0][0] - c[0], 0, c[0] - r[1][0]), max(r[0][1] - c[1], 0, c[1] - r[1][1])]);
for (a = grip_a) let(c = axis + grip_r * [cos(a), sin(a)], t = rcv_tongue(pm_shift)) {
  assert(rect_gap(c, [[wall, wall], [box[0] - wall, box[1] - wall]]) >= grip_d / 2 + 1, "Non-slip dot in the plate recess");
  assert(rect_gap(c, t) >= grip_d / 2 + 1 + rcv_plate_clr(), "Non-slip dot in the plate tongue recess");
  assert(grip_r + grip_d / 2 + 1 <= r_furrow, "Non-slip dot through the bark");
}
assert(2 * PI * bark_wander[1] / bark_period[0] <= 1, "Bark ridges lean over 45°");
assert(root_reach * PI / (2 * root_h) <= 1, "Root flare over 45°");
assert(2 * (stump_r + root_reach) <= 220, "Larger than the Ender 3 plate");
echo(str("Stump Ø", 2 * stump_r, " x ", stump_h, " mm, bounding box ", 2 * (stump_r + root_reach), " x ", 2 * (stump_r + root_reach), " x ", stump_h,
  " mm; screen centre at ", oled_z, " mm; cavity Ø", 2 * r_cav, "; USB plug goes ", axis[1] + r_furrow - pm[3], " to ",
  axis[1] + stump_r - pm[3], " mm into the bark"));

if (part == "shell") translate([0, 0, z1]) rotate([180, 0, 0]) shell();   // top on the bed
else if (part == "plate") translate([0, 0, plate_t]) plate(pm_shift);
else if (part == "open") {   // shell lifted above the plate and the boards
  translate([0, 0, stump_h + 10]) { color("#8a6a48") shell(); oled_gauge(); }
  color("#c8c0a8") plate(pm_shift);
  promicro(pm_shift); rxb6();
}
else if (part == "cutaway") {   // shell cut through the axis, front to back: inner layout
  color("#8a6a48") difference() { shell(); translate([axis[0] - 2 * stump_r, axis[1] - 2 * stump_r, z0 - 1]) cube([2 * stump_r, 4 * stump_r, stump_h + 2]); }
  color("#c8c0a8") plate(pm_shift);
  promicro(pm_shift); rxb6(); oled_gauge();
}
else assembled();
