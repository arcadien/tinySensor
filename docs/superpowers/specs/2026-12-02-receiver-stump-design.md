# Receiver "tree stump" enclosure: design

## Intent

A rustic enclosure for the tinyDecoders receiver (Pro Micro, RXB6, OLED 0.91" 128×32), shaped like a tree stump to sit with the mushroom sensor, printed in wood-fill filament. It is a variant: the desk enclosure (`enclosing/receiver/`) stays.

## Goals

- Reads at eye level, on a shelf: screen vertical, on the side of the stump.
- Looks like a stump: irregular bark, growth rings engraved on the cut top, small root flare at the foot.
- Same electronics, wiring and screws as the desk enclosure.

## Non-goals

- Outdoor use, weatherproofing.
- Changing the receiver electronics or firmware.
- Holding the mushroom or any other part.

## Anti-goals

- Fine details that wood fill cannot print (it needs a 0.6 nozzle and clogs on small features).
- Threads tapped in wood fill: the screws go into a standard PLA part.
- Supports on the visible bark.

## Approaches

| | Approach | Trade-off |
|---|---|---|
| **A (chosen)** | Screen set in an oval **knot** standing out of the bark | Reads as a real stump feature; screen flush, readable at an angle; no overhang |
| B | Patch of stripped bark (smooth veined wood), screen in it | Simpler, but looks like a label |
| C | Hollow (owl hole), screen recessed 8–10 mm | Very rustic, but narrow viewing angle on a 0.91" screen, and the hollow roof overhangs |

## Design

- New file `enclosing/stump/stump.scad`, parts `shell` (wood fill, 0.6 nozzle) and the existing `plate` (PLA/PETG).
- **Plate reused, Pro Micro moved back** (2026-12-23): the desk plate with its Pro Micro rails moved 11 mm towards the rear on a tongue (`plate(pm_shift)`), so the micro-USB socket sits just inside the rear bark (plug 3.5–5.3 mm into the bark instead of ~16 mm). The RXB6 stays put: its supports flank the Pro Micro in X. Otherwise **plate reused unchanged**: `use <../receiver/receiver.scad>` and call `plate()`. The stump underside has a rectangular recess with the same footprint as the desk shell and the same 4 bosses (M3 × 6). `receiver.scad` gets small accessor functions (box size, boss positions, board heights) so the stump does not copy its formulas.
- **Size**: about Ø80 × 70 mm (my call, to adjust once the screen height is placed): the rectangle (48 × 52) fits inside a Ø~72 circle plus walls; the screen sits above the RXB6 and the antenna.
- **Bark**: radial profile with irregular vertical ridges (fixed-seed noise), depth 1.5–2 mm, ridges ≥ 2 mm wide; walls ≥ 2.4 mm under the furrows (4 perimeters at 0.6).
- **Knot**: oval boss on the front, ~50 × 26 mm, rising 3–4 mm from the bark, flat vertical face carrying the OLED window (window, bevel, pin groove taken from the desk shell). Slopes of the boss ≤ 45°.
- **Top**: closed, growth rings engraved 0.6 mm deep, a radial crack or two.
- **Roots**: 3–5 flares at the foot, slopes ≤ 45°, one gap at the rear for the micro-USB plug; the SMA knock-out stays at the rear.
- **Print**: shell upside down, top on the bed (like the desk shell): flat face, rings come out on the first layers, no support. Every overhang ≤ 45° (root flare, knot, boss blending).
- README in `enclosing/stump/` with renders, Orca project `stump.3mf` (warn before regenerating any 3MF).

## Left to the builder

- Exact noise and ridge pattern, ring spacing, knot outline.
- How the OLED is held in the vertical knot (pocket from inside, as in the desk shell, plus a drop of glue).
- Final height, as long as the screen centre stays above the RXB6/antenna and the antenna stays clear of the walls.
- Bounding box checked against the Ender 3 plate (trivial at this size).

## Later

Presence sensor eye, 2 × AAA bay and standalone battery receiver: `tinyDecoders/BACKLOG.md`, section *Standalone battery receiver*. Not in this enclosure version.

**Mushroom on the stump** (idea, 2026-12-23): the mushroom sensor stands on top of the stump.
- Fits as modelled: the stump top is flat, Ø76.4–80 (furrows–ridges); the mushroom's bed face is Ø50–57 (lopsided), about 10 mm margin all round when centred. Its bulb reaches Ø74–79 only at ~22 mm up, flush with the stump edge seen from above.
- The top skin (3 mm, 2.4 under the rings, printed on the bed: solid layers) over the Ø71.6 cavity carries a few hundred grams without trouble.
- Only without the mushroom's ground disc (`ground`, ~146 × 149 mm): twice the stump top.
- To try: the mushroom's emitter ~5 cm from the RXB6 antenna; check its frames still decode (screen, RFLink), the RXB6 may saturate.
- Option: a centring recess at the foot's diameter in the stump top (0.5–1 mm deep), at the cost of part of the inner rings; or silicone dots under the mushroom against sliding.
