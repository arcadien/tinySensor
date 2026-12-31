# Receiver tree-stump enclosure (`stump.scad`)

Standalone display enclosure of the tinyDecoders receiver: same Pro Micro, RXB6 and 0.91" OLED 128×32 as the desk enclosure ([`receiver.scad`](../receiver/README.md)), in a Ø80 × 70 mm tree stump with the screen in a knot on its side. Design: [`docs/superpowers/specs/2026-12-02-receiver-stump-design.md`](../../docs/superpowers/specs/2026-12-02-receiver-stump-design.md). Details in the `stump.scad` header.

Wiring: [`hardware/receiver/WIRING.md`](../../hardware/receiver/WIRING.md).

Orca project: `stump.3mf`, plates Souche (object Souche) and Fond (object Fond), see [export](../README.md#export).

![Front: the screen in the knot](rendu_souche.png)

| Rear: USB between the roots | Top: rings and cracks |
|---|---|
| ![Rear](rendu_souche_arriere.png) | ![Top](rendu_souche_dessus.png) |

| Cutaway | Open |
|---|---|
| ![Cutaway](rendu_souche_coupe.png) | ![Open](rendu_souche_ouvert.png) |

## Parts

| Part | Material | Print |
|---|---|---|
| Souche (shell) | wood fill, 0.4 nozzle | top on the bed, no support, 4 walls and 0.2 mm layers (set on the object in the project); the bark is 2.4 mm under the furrows, the walls fill about 1.8 mm of it |
| Fond (plate) | PLA/PETG | as printed; the desk plate with a tongue under the Pro Micro, moved 11 mm back (`pm_shift`) |

The two parts use different filaments, hence one plate each. In Orca, set the 0.4 nozzle and wood fill profile on Souche.

The micro-USB plug goes 3.5–5.3 mm into the bark through a short tunnel at the rear. Not yet test-fitted with a real cable.

Underside: 3 pockets Ø8 × 0.5 mm for non-slip silicone dots (`grip_*` in `stump.scad`).

## Screws and fixings

| Use | Qty | Reference |
|---|---|---|
| plate → shell | 4 | M3 × 6 cylinder-head machine screw |

## Renders

`rendu_souche_coupe.png` and `rendu_souche_ouvert.png`: `openscad --backend=manifold --render -D 'part="cutaway"'` (or `"open"`) `--camera=24,26,35,75,0,-90,240` (open: `24,26,45,65,0,30,380`) `--imgsize=1000,1000 --colorscheme=Tomorrow -o <png> stump.scad`. The outside views draw the shell opaque (the `assembly` part shows it translucent): a file with `use <stump.scad>`, `color("#8a6a48") shell(); gauges();`, cameras `24,26,35,70,0,0,260` (front), `24,26,35,70,0,180,260` (rear), `24,26,35,25,0,20,260` (top).
