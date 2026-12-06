# tinyDecoders backlog

Ideas for later. None is a validated requirement yet: each goes through the RBD workflow (`/rbd`) before any code.

## Standalone battery receiver (tree-stump display)

Context: the receiver becomes a standalone display set next to the mushroom, in the tree-stump enclosure (`docs/superpowers/specs/2026-12-02-receiver-stump-design.md`), no longer only the Home Assistant gateway. Recorded 2026-12-02.

- **Presence-gated screen**: a mini PIR (AM312: Ø10 lens, ~15 µA, 2.7–12 V, 3 V logic output) turns the OLED on when someone is in front, off after N seconds without presence. Worth it on USB power too: avoids OLED burn-in. Enclosure: the lens sits in a second small knot (the stump's "eye") near the screen.
- **2 × AAA power**: the current hardware gives 2–4 days only (RXB6 listening ~5 mA, software decoding keeps the MCU awake, Pro Micro 5 V/16 MHz 15–20 mA, not rated at 3 V). Months need a new receiver:
  - 3.3 V / 8 MHz MCU (Pro Mini 3.3 V, regulator and LED removed, ~5 µA asleep);
  - boost converter to 3.3 V for the OLED and the RXB6 (2 AAA drop to ~2 V);
  - **synchronised listening**: learn each sensor's transmit period, power the RXB6 only ~1 s around each expected frame (~0.1–0.3 mA average instead of ~5 mA); missed frame → listen continuously until resynchronised. Risk: the mushroom's ~5 min 16 s interval and its clock drift.
  - Enclosure: 2 × AAA bay (~21 × 45 mm flat) with a hatch under the bottom plate; stump probably Ø85–90 instead of Ø80.
- **Low battery message**: when the battery voltage is too low, the screen shows `plus de pile :(` (threshold to set: before the boost converter or the OLED drops out).
- **RFLink lines kept**: the received frames still go out as RFLink lines (USB CDC on the Pro Micro, hardware UART TX on a Pro Mini: 3-pin TX/GND/VCC header reachable at the rear, read with a USB-serial adapter). Costs nothing when nobody listens.
- **USB-serial adapter at hand** (measured 2026-12-02): CH340G, 6-pin header `3V3, DTR, RX, TX, GND, 5V`, pins bent at 90° in the board plane. PCB 15.71 × 20.6 × 3.80 mm (components included, header excluded); micro-USB socket 7.65 × 5.9 × 2.80 mm, centred, sticking out < 1 mm.
  - Pin order differs from the Pro Mini FTDI header (`GND, CTS, VCC, RX, TX, DTR`): needs a crossed cable or an adapter strip, not a direct plug. Adapter TX → Pro Mini RX.
  - DTR present: auto-reset for flashing through the Pro Mini's on-board 100 nF.
  - 3V3 pin = CH340G V3 pin, no regulator on the board (checked): decoupling only, a few mA. It cannot power the receiver: power it from its own battery or through the 5V pin and a 3.3 V regulator.
  - To check: TX logic level (idle high: measure TX–GND; ~5 V means the CH340G runs at 5 V, so no direct link to a 3.3 V Pro Mini RX without a divider).
- **ATmega328P + CH340G board at hand** (measured 2026-12-06): 18.30 × 43.85 × 5.70 mm, micro-USB sticking out 1.5 mm: Arduino Nano footprint (18 × 45). One board for flashing and RFLink lines over USB, no external adapter, no level shifting. On 2 × AAA:
  - 16 MHz is out of spec at 3 V (328P needs ~3.8 V at 16 MHz): prescale the clock (CKDIV8 fuse or `clock_prescale_set`) to 4–8 MHz, still plenty for 488 µs Oregon half-bits.
  - Standing drains to remove: power LED (1–3 mA, desolder), 5 V regulator quiescent current (~5 mA on an AMS1117: feed the 5V pin directly), CH340G if it sits on the board 5 V rail (a few mA without USB: measure, isolate).
  - **Ruled out for battery use**: CH340G VCC tied to the board 5V and Vin rails through a via (checked 2026-12-06), too small to isolate. These boards stay for permanently USB-powered links; the battery receiver needs a Pro Mini 3.3 V (or a bare 328P) and an external adapter for flashing.
