# Receiver tree-stump enclosure Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A tree-stump shaped shell for the tinyDecoders receiver, screen in a bark knot at eye level, reusing the desk enclosure's bottom plate.

**Architecture:** New `enclosing/stump/stump.scad` that `use`s `receiver/receiver.scad` for `plate()` and for its geometry through small accessor functions; the stump shell carries a rectangular recess + 4 bosses identical to the desk shell's under its bark, and the OLED pocket on a vertical knot face.

**Tech Stack:** OpenSCAD (`"/c/Program Files/OpenSCAD/openscad.com"`, `OPENSCAD` env var for `update_3mf.py`), Python `update_3mf.py`, OrcaSlicer.

**Spec:** `docs/superpowers/specs/2026-12-02-receiver-stump-design.md`

## Global Constraints

- Shell printed in wood fill, 0.6 nozzle: no feature under 2 mm wide, wall ≥ 2.4 mm under the bark furrows.
- Shell printed upside down (top on the bed), no support; every overhang ≤ 45°.
- Plate: `receiver.scad` `plate()` unchanged, M3 × 6 screws, PLA/PETG.
- Size ~Ø80 × 70 mm; must fit an Ender 3 (220 × 220).
- Never `mirror()` for print orientation: `rotate([180, 0, 0])`.
- Parameters at the top of the file, named; English comments and docs.
- Render every part with `openscad -o` without errors or warnings before claiming done.
- Warn the user before regenerating any 3MF (wipes Orca plate layout; here a new project, `receiver.3mf` untouched).
- Commits: `hw:` prefix for `enclosing/`, push after each.

## Review Focus

1. Desk enclosure regression: `receiver.scad` renders the same shell/plate after the accessors are added (same STL size/volume).
2. Plate fit: plate recess and bosses in the stump line up with `plate()` (assembly shows no interference; `assert` on boss positions coming from the accessors, not copies).
3. Antenna/RXB6 clearance: helical antenna and RXB6 ends stay ≥ 1 mm from the bark inner wall (assert).
4. OLED window above the RXB6/antenna stack and inside the knot face (assert).
5. USB plug gap and SMA knock-out not blocked by a root (assert on root angles vs rear direction).

---

### Task 1: Accessors in `receiver.scad`

**Files:**
- Modify: `enclosing/receiver/receiver.scad` (after the derived block, ~line 128)

**Interfaces:**
- Produces (functions, evaluated in `receiver.scad` scope when `use`d):
  - `rcv_box() = [box_w, box_d, box_h]`
  - `rcv_wall() = wall`, `rcv_plate_t() = plate_t`, `rcv_plate_clr() = plate_clr`
  - `rcv_bosses() = bosses` (list of `[x, y]`), `rcv_boss() = [boss_d, boss_h, pad_h, pilot_top, screw_pilot]`
  - `rcv_usb() = [pm_x, usb_port_z, usb_plug]`, `rcv_sma() = [sma_pos, sma_d, sma_flat, sma_skin]`
  - `rcv_stack_top() = ant_z + ant[1] / 2` (top of the antenna)
  - `rcv_oled() = [oled_l, oled_w, oled_aa, oled_aa_off, oled_aa_off_y, oled_pin_band, oled_pin_relief, oled_pad, win_m, pocket_clr]`
  - `rcv_rx() = [rx_x0, rx_l, rx_y, rx_w]`, `rcv_ant() = [ant[0], ant[1], ant_z]`
- Also extract modules `promicro()`, `rxb6()`, `oled()` already exist: used as gauges by the stump assembly.

- [x] **Step 1: Baseline**: export `part="shell"` and `part="plate"` to `out/rcv_shell_before.stl`, `out/rcv_plate_before.stl`.
- [x] **Step 2: Add the functions** (one block `// ---------- accessors (used by stump/stump.scad) ----------`).
- [x] **Step 3: Verify**: re-export, `cmp` with the before STLs → identical. Expected: no diff, no warning. (Done 2026-12-23: plate byte-identical; shell same volume 14490.269 mm³ and bounding box, triangulation differs because OpenSCAD output depends on the source text, not only the geometry.)
- [x] **Step 4: Commit** `hw: receiver.scad accessors for the stump enclosure`, push.

### Task 2: Stump shell geometry (`stump.scad`)

**Files:**
- Create: `enclosing/stump/stump.scad`

**Interfaces:**
- Consumes: Task 1 accessors, `plate()`, `promicro()`, `rxb6()`, `oled()` via `use <../receiver/receiver.scad>`.
- Produces: `part = "assembly"; // [assembly, open, cutaway, shell, plate]` like `receiver.scad`; `shell` exported top on the bed (`rotate([180,0,0])`), `plate` = `plate()` as receiver exports it.

Frame: same as `receiver.scad` (X width, Y depth, face at Y = 0, Z up, top of plate at Z = 0); stump axis at the centre of the receiver rectangle `[box_w/2, box_d/2]`.

Parameters (top of file): `stump_r = 40`, `stump_h = 70`, `bark_depth = 1.8`, `bark_ridges = 23`, `bark_seed = 7`, `bark_wall = 2.4` (min, under furrows), `knot = [50, 26]` (oval outer size), `knot_rise = 3.5`, `ring_n = 7`, `ring_depth = 0.6`, `ring_w = 1.2`, `crack` (1–2 radial grooves, width 1.2), `roots_n = 4`, `root_reach = 8`, `root_h = 14`, `root_gap_a = 40` (rear gap, degrees, around +Y), `oled_z` (screen centre height, computed: ≥ `rcv_stack_top()` + half the knot + 2, asserted).

- [x] **Step 1: Body**: polyhedron (rings of points over Z): radius `stump_r + bark(a, z) + roots(a, z)`; `bark` = sum of ridges with fixed-seed `rands` phase/width, slowly wandering with Z (≤ 45° lean per ridge so the furrows print); `roots` = smooth bumps at the foot fading to 0 at `root_h`, slope ≤ 45°, none within `root_gap_a/2` of +Y. Inner cavity: cylinder `stump_r - bark_depth - bark_wall`, open at the bottom, flat ceiling under the top (printed on the bed, so it's a floor: no bridge issue) leaving ≥ 2.4 mm top skin.
- [x] **Step 2: Bottom interface**: inside the cavity, a rectangular frame identical to the desk shell's bottom: recess `box_w × box_d` minus walls for the plate (`plate_t`, `plate_clr`), 4 bosses at `rcv_bosses()` with pilot holes `screw_pilot` up to `pilot_top`, each boss joined to the bark wall with 45° blends (printed upside down they hang from the ceiling side: cone them as in `receiver.scad`). The plate is flush with the stump underside. Below the rectangle-to-circle gap the stump is closed by a solid floor ring whose inner face rises from the rectangle to the cavity wall at 45° (no bridge when printed upside down); room check: plate half-diagonal ~32.4 mm < cavity radius ~35.8 mm.
- [x] **Step 3: Knot + OLED**: oval boss on −Y (front), `knot_rise` proud of the bark, slopes ≤ 45°, flat vertical face; cut the window/bevel/pocket/pin groove using `rcv_oled()` values (same geometry as `receiver.scad` shell, on a vertical face frame). Bevel square on the edge that becomes a ceiling when printed upside down (the top edge of the window).
- [x] **Step 4: Top**: `ring_n` concentric wobbly grooves (irregular spacing, fixed seed), `ring_depth` deep, plus the crack(s), on the top face.
- [x] **Step 5: Rear openings**: micro-USB plug opening and SMA knock-out from `rcv_usb()` / `rcv_sma()`, cut radially through the bark at +Y.
- [x] **Step 6: Asserts** (Review Focus 2–5): bosses inside the cavity footprint; RXB6 ends and antenna ≥ 1 mm from the inner wall; OLED window inside the knot face and above `rcv_stack_top()`; rear openings inside the root gap; bounding box ≤ 220 × 220.
- [x] **Step 7: Render** `part="shell"`, `part="plate"`, `part="assembly"` with `openscad.com -o out/stump_*.stl` → no error, no warning, asserts pass. Echo the bounding box and the shell volume (wood fill grams at 1.15 g/cm³).
- [x] **Step 8: Commit** `hw: tree-stump receiver enclosure (stump.scad)`, push.
- Done 2026-12-23: Ø80 × 70, bounding box 96 × 96 × 70, screen centre at Z 38.5, shell 89 cm³ (~103 g wood fill). Interference: plate, Pro Micro and RXB6 only touch the shell where the bosses rest on the plate pads. Overhangs beyond 45°: bridges only (screen window bottom edge 30 mm, USB tunnel 12 mm, SMA hole, ring grooves). The screen pocket opens down into the cavity at 45° (board goes in from inside, no 39 mm bridge). Screen cuts reused through `oled_cuts()` / `oled_pocket()` extracted from `receiver.scad`. The desk `oled()` gauge sits 0.8 mm into the face wall (glass vs pocket depth), in both enclosures: to check on the printed desk shell.

### Task 3: Renders, README, Orca project

**Files:**
- Create: `enclosing/stump/README.md`, `enclosing/stump/rendu_souche*.png`
- Modify: `enclosing/update_3mf.py` (PROJECTS entry), `enclosing/README.md` (table + 3MF table), `enclosing/export.sh` comment (project list)

- [x] **Step 1: Renders** (done 2026-12-23; outside views with the shell opaque, commands in the README) (`openscad --render --imgsize`): front (knot), rear (USB/roots), top (rings), cutaway, open. Strip EXIF (`strip_exif.py --check`).
- [x] **Step 2: README** (done 2026-12-23): same layout as `receiver/README.md`: what it is, parts, print notes (shell: wood fill, 0.6 nozzle, top on the bed, no support, walls ≥ 4 perimeters; plate: PLA/PETG), screws table (4 × M3 × 6), wiring link `hardware/receiver/WIRING.md`.
- Change 2026-12-23 (user request): Pro Micro moved 11 mm towards the rear (`pm_shift`), plate tongue under its rails, recess and 45° floor follow the tongue, USB tunnel starts at the new socket. Desk shell and plate byte-identical.
- [x] **Step 3: Orca project** (done 2026-12-23, on request; two plates Souche and Fond instead of one, the two parts use different filaments): add `"stump.3mf": {"scad": "stump/stump.scad", "parts": {"Souche": ['part="shell"'], "Fond": ['part="plate"']}, "plates": [("Souche", ["Souche", "Fond"])]}`; **ask the user before running** `OPENSCAD="/c/Program Files/OpenSCAD/openscad.com" ./export.sh stump/stump.3mf` (new project only, `receiver.3mf` untouched). Note in README: set the 0.6 nozzle / wood fill profile on Souche in Orca.
- [ ] **Step 4: Commit** `hw: stump enclosure renders, README and Orca project`, push; open PR to master.
