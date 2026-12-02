<!-- @req FUNC-OREGON-001 -->
<!-- @req FUNC-OREGON-002 -->
# Bench test FUNC-OREGON-001 — Oregon pulse durations at the radio data pin

Requirements: [FUNC-OREGON-001](../../requirements/functional.md#func-oregon-001), [FUNC-OREGON-002](../../requirements/functional.md#func-oregon-002). Manual test, run before each release, at step **B9** ([bring-up.md](bring-up.md)); add a line to *Results* for each release.

## Equipment
- The board under test, flashed with an Oregon build (THGR228N frames).
- A Pro Micro (16 MHz) running the pin capture firmware [`tools/pincap`](tools/pincap/) (build and flash: `uvx --from platformio pio run -d tests/bench/tools/pincap --target upload`). For each frame it prints the mean [min–max], standard deviation and count of the short highs (SH), long highs (LH), short lows (SL) and long lows (LL) in µs, then the `odd` pulses outside the per-pulse bounds below, with their index.
- An AVR Dragon (ISP) to flash the board under test.

## Setup
1. Wire the data input of the emitter's radio module to the Pro Micro, leaving the radio module in place on J1 (tap the line in parallel):

   | From (board under test) | To (Pro Micro 16 MHz, ATmega32U4) | Wire |
   |---|---|---|
   | J1.3 DATA = ATtiny84A PB0, package pin 2 | pin 7 (PE6/INT6) | green, Dupont F (board) – mini-grabber clip (Pro Micro), ~20 cm, not critical |
   | J1.1 GND | GND | black, Dupont F (board) – mini-grabber clip (Pro Micro), ~20 cm, not critical |

   PB0 high is 3.3 V, above the 3.0 V input-high threshold of the 5 V Pro Micro. Pin 7 is free: pin 4 (ICP1) stays on the RXB6 of the decoder.
2. Pro Micro on USB, serial monitor at 57600 baud. The `hb edges=.. pin=..` line every 5 s shows the edge count rising while the board sends.

## Steps
1. Let the board send at least 3 frames; note the four means, the min–max of each class and the `odd` line of each frame.

## Pass criteria
On every frame noted:
- frame means, each ± 10 µs: SH **391–411 µs** (401), SL **556–576 µs** (566), LH **889–909 µs** (899), LL **1042–1062 µs** (1052);
- SH + SL between **956 and 996 µs** (976 µs ± 2 %); LH + LL between **1913 and 1991 µs** (1952 µs ± 2 %);
- no `odd` pulse: every pulse within SH 350–430, SL 540–590, LH 865–945, LL 1000–1095 µs.

## Results
Rows before 2026-12-02 were measured on air with an RXB6 receiver, against the previous symmetric criteria (half-bit (SH + SL) / 2 in 478–498 µs, full bit (LH + LL) / 2 in 956–996 µs); they are kept as written. New rows use the pin-level table.

| Date | Release (tag / commit) | Board | Half-bit (short H + L) / 2 | Full bit (long H + L) / 2 | Pass | By | Notes |
|---|---|---|---|---|---|---|---|
| 2026-12-01 | — (reference) | real THGN132N | (352 + 623) / 2 = 487.5 µs | — | reference | — | Receiver check |
| 2026-12-01 | firmware before the fix | mushroom (v2.2) | (556 + 564) / 2 = 560 µs | — | FAIL | — | Bits at ~893 Hz, not 1024 Hz |

| Date | Release (tag / commit) | Board | SH (µs) | SL (µs) | LH (µs) | LL (µs) | SH + SL | LH + LL | Odd | Pass | By | Notes |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 2026-12-02 | eb3157c (+ b8a94ca, comments only) | mushroom (v2.2) | 401.2 [357.5–421.0] | 566.1 [548.0–585.5] | 899.3 [875.0–941.5] | 1051.9 [1010.5–1090.5] | 967 | 1951 | 0 | yes | — | Lowest high 357.5 µs (last high), within 350–430 |
