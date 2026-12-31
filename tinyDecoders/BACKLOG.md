# tinyDecoders backlog

Ideas for later. None is a validated requirement yet: each goes through the RBD workflow (`/rbd`) before any code.

## Standalone battery receiver (tree-stump display)

Context: the receiver becomes a standalone display set next to the mushroom, in the tree-stump enclosure (`docs/superpowers/specs/2026-12-02-receiver-stump-design.md`), no longer only the Home Assistant gateway. Recorded 2026-12-02.

- **Presence-gated screen**: a mini PIR (AM312: Ø10 lens, ~15 µA, 2.7–12 V, 3 V logic output) turns the OLED on when someone is in front, off after N seconds without presence. Worth it on USB power too: avoids OLED burn-in. Enclosure: the lens sits in a second small knot (the stump's "eye") near the screen.
- **2 × AAA power**: the current hardware gives 2–4 days only (RXB6 listening ~5 mA, software decoding keeps the MCU awake, Pro Micro 5 V/16 MHz 15–20 mA, not rated at 3 V). Months need a new receiver:
  - 3.3 V / 8 MHz MCU (Pro Mini 3.3 V, regulator and LED removed, ~5 µA asleep);
  - boost converter to 3.3 V for the OLED and the RXB6 (2 AAA drop to ~2 V);
  - **synchronised listening**: learn each sensor's transmit period, power the RXB6 only ~1 s around each expected frame (~0.1–0.3 mA average instead of ~5 mA); missed frame → listen continuously until resynchronised. Risk: the mushroom's ~5 min 16 s interval and its clock drift.
    - Not a fixed duty cycle ("1 min every 5 min"): the sensors are not in step with each other, so a fixed window misses most frames and still costs ~1 mA. One window per sensor and per expected frame.
    - Radio cost per sensor (RXB6 5 mA, 1 s window): ~0.017 mA for a 300 s sensor, ~0.12 mA for a ~43 s one (`SLEEP_TIME_MS` 40250/40314 boards). The total is the sum over the sensors, plus the MCU awake during each window.
    - The window is realigned on every received frame (expected time = last frame + period averaged over the last frames), so slow drift (temperature) is followed.
    - After a miss, widen the window instead of listening continuously: the uncertainty grows with the periods since the last sync (±0.5 s, ±1 s, ±2 s…); back to the minimum on the next frame; continuous listening only after 3–5 misses in a row.
    - Before writing the requirement: measure each sensor's period jitter from the timestamps of the RFLink lines already in the Home Assistant history.
  - Enclosure: 2 × AAA bay (~21 × 45 mm flat) with a hatch under the bottom plate; stump probably Ø85–90 instead of Ø80.
- **LiPo instead of 2 × AAA** (discussed 2026-12-23): the Ø80 stump has room above the boards (cavity Ø71.6, free from Z ≈ 26 to the ceiling at Z 65, except the screen pocket at the front), so the stump stays Ø80.
  - Cell: flat pouch against the rear wall or on a shelf, e.g. 503450 (1000 mAh, 34 × 50 × 5 mm) or 103450 (2000 mAh, 34 × 50 × 10 mm). Keep it ≥ 10 mm above the antenna top (Z 23): the foil wrap can detune or shadow the antenna.
  - Runtime: current hardware (~25–35 mA) ~1–1.5 days on 1000 mAh, ~2–3 days on 2000 mAh; low-power receiver (above) ~2 months on 1000 mAh, 4+ months on 2000 mAh.
  - Current Pro Micro 5 V/16 MHz: needs 5 V after the charger, e.g. an IP5306-type charge + boost module (one board). Low-power receiver: a low-dropout 3.3 V regulator from the cell instead of the boost.
  - Charger: a plain TP4056 does not separate the load from the cell; with the receiver running during charge it may never end the charge. Needs load sharing (charge + boost module, or a MOSFET + diode path). Charging input: its own USB opening, or the Pro Micro's USB 5 V routed to the charger input. The "4050" charger the user named is still to identify (TP4056 like the mushroom's, or another chip).
- **OLED brightness**: the SSD1306 init sequence (PLAT-DECODE-004) sets contrast `0x81 0x8F`, pre-charge `0xD9 0xF1`, VCOMH `0xDB 0x40`. Dimmer: contrast `0x01`–`0x20`; deepest dimming with pre-charge `0x22` and VCOMH `0x00` as well (module-dependent, some clones look uneven: judge by eye). Contrast alone has a narrow visible range (still lit at `0x00`). Less brightness means less current and slower burn-in. Option: a night level, or brightness set at build time. Compare the levels on the bench with a throwaway sketch first.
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
