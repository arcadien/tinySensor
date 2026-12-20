# Feedback journal

Dated field and bench observations behind the requirements. Requirements state the timeless what and why; the
observations that led to them live here, newest last. A requirement may link here when useful, but never copies a
date or a bench narrative.

## 2026-11-11 — Home Assistant pressure vs captured byte 8

Home Assistant `sensor.oregonbth_5a23` (an early tinySensor, old firmware, through the RFLink gateway) showed
975 hPa while the receiver captured byte 8 = `0xB4` (180 + 795) in the same frame. This fixed the hPa − 795 offset.

Requirements: [FUNC-OREGON-008](../requirements/functional.md#func-oregon-008)

## 2026-11-12 — Weak commercial THGN132N on the RXB6

A weak commercial THGN132N received by the RXB6 gave highs ~80 µs short and lows ~80 µs long (short lows up to
649 µs, long highs from 800 µs). The former 600 µs short/long threshold rejected them: 5 frames decoded vs 203 by
an RFLink gateway over 2 h. The threshold moved to 732 µs.

Requirements: [FUNC-DECODE-004](../requirements/functional.md#func-decode-004)

## 2026-11-25 → 2026-12-01 — Mushroom BME280 against reference thermometers

The mushroom BME280 sat side by side with two reference thermometers (Home Assistant history). It read 0.9 °C low,
within the BME280 tolerance. `TEMPERATURE_OFFSET` was first set to 1.3, then to 0.9 at the end of the comparison.

Requirements: [CONF-BUILD-014](../requirements/configuration.md#conf-build-014),
[CONF-BUILD-016](../requirements/configuration.md#conf-build-016)

## 2026-12-01 — Mushroom first frame after power-up

The mushroom sent 0.9 °C after a flash and 99.9 °C after a battery reconnect, then correct values on the next
cycles: the BME280 was read before it was ready.

Requirements: [FUNC-SENSOR-004](../requirements/functional.md#func-sensor-004)

## 2026-12-01/02 — RAR502 base station bench

- Missing CRC and 15 % slow bits fixed: still refused.
- Symmetric high/low pulses: refused.
- Bench run-length firmware with a THGN132N-like high/low split: accepted.
- Per-level delays with per-bit emission (H-D-L-P-H-D per zero bit): decoded nothing (double trim). With a
  rising-edge shift: decoded but refused. Mean widths matched, but a long pulse was either one `P` or two `D` joined
  across a bit boundary with loop overhead, giving two pulse populations.
- The RXB6 quantizes ~38 µs and drifts ~25 µs between sessions: not precise enough to calibrate against.
- Pin-level capture (0.5 µs) found two outliers: a 1121 µs low at the payload/postamble call boundary and a 333 µs
  last high.
- eb3157c (one frame buffer, last run flushed like the others): accepted twice, base reset in between.
- Constant-time bit shift (`b >>= 1`) variant: refused, cause unknown; the variable shift is kept.
- The base shows "--" when the interval is too long: the mushroom interval moved to ~43 s.

Requirements: [FUNC-OREGON-001](../requirements/functional.md#func-oregon-001),
[FUNC-OREGON-016](../requirements/functional.md#func-oregon-016),
[FUNC-OREGON-017](../requirements/functional.md#func-oregon-017),
[CONF-BUILD-014](../requirements/configuration.md#conf-build-014)

## 2026-12-02 — RAR502 listens in a window: interval matters

- Production firmware 6038 bytes, real BME280, on battery: frames valid (RFLink/HA decode 22.6 °C / 54 %, battery
  4000 mV), pulses inside the FUNC-OREGON-001 bounds, but with SLEEP_TIME_IN_SECONDS=50 (6 watchdog periods,
  51.2 s between frames) the RAR502 never showed the unit, even after a reset.
- With SLEEP_TIME_IN_SECONDS=40 (5 periods, 42.7 s measured): shown at once after a reset, 22.9 °C / 54 %.
- On battery a watchdog period is ~8.3 s; the earlier ~34 s for 40 was measured with the board powered from the
  programmer side, so the watchdog rate depends on the supply.
- Likely cause: the base listens for each channel only in a window around the expected next frame (THGN132N
  channel 3: ~43 s).

Requirements: [CONF-BUILD-014](../requirements/configuration.md#conf-build-014),
[FUNC-OREGON-017](../requirements/functional.md#func-oregon-017)

## 2026-12-02 (afternoon) — RAR502 acceptance is intermittent

- After the 14:58 success, the same production firmware (722f3d4, battery, real BME280, 42.7 s) was never shown
  again, base next to the emitter, several full resets (base and emitter). Frames decoded by RFLink/HA and tinyDecoders.
- Bench builds with a fake value rising 0.1 °C each frame (to see tracking, not only detection): copies 265 ms apart
  (like a THGN132N, 242 ms) at 42.7 s, then copies 500 ms apart at 34.2 s (the period of the morning successes):
  not shown either.
- So the window/interval explanation of the previous entry is not confirmed. The morning successes all used a
  constant fake value: they showed detection, never tracking.
- A real THGN132N (Basile, channel 1) sends every 39.0 s, its two copies 242 ms apart.
- Not checked yet: base batteries (sensitivity), a SEARCH button on the base.

Requirements: [FUNC-OREGON-017](../requirements/functional.md#func-oregon-017),
[CONF-BUILD-014](../requirements/configuration.md#conf-build-014)

## 2026-12-02 (evening) — RAR502: frame shape for detection, period for tracking

- Real references captured with the debug receiver: THGN132N (Basile) ch 1 period 38.998 s, ch 3 42.998 s;
  THGR122N (Nord) ch 2 40.999 s. Two copies ~240 ms apart. Both send 76 bits ending with the CRC (init 0x42),
  ~16 decoded preamble ones; nothing after the CRC. THGR122N pulses are symmetric (488/976 µs), THGN132N not.
- Basile moved to channel 3 was shown at once by the RAR502: base and channel 3 are fine.
- Bench builds with a fake value rising 0.1 °C per frame (detection and tracking visible):
  - production frame (24-bit preamble, byte 10, postamble), period 42.94 s: never shown;
  - Basile shape (16-bit preamble, ends with the CRC), copies 250 or 455 ms, period 42.93 s: shown and tracked;
  - Basile shape, period 42.66 s: shown, tracking lost after 6 frames (~2 s cumulated drift);
  - Basile shape, 42.927 s measured over 62 frames: tracked ~21 min (~2 s drift), lost, recovered alone in < 4 min.
- The base keeps its own 43.000 s timeline per channel and tolerates about 2 s of cumulated drift.
- The watchdog is free-running: the period is a whole number of watchdog periods, active time does not count.
  Mushroom watchdog period ~8.53 s; SLEEP_TIME_MS=40314 (5 x 8 s + 250 + 64 ms) measured 43.003 s.
- Production 4c0c807 on battery, real BME280: shown at once (20.9 °C / 58 %); RFLink/HA and tinyDecoders decode it.
- The original connectingstuff library sent a 16-bit preamble; the 24-bit one came in 2020.

Requirements: [FUNC-OREGON-004](../requirements/functional.md#func-oregon-004),
[FUNC-OREGON-016](../requirements/functional.md#func-oregon-016),
[FUNC-OREGON-017](../requirements/functional.md#func-oregon-017),
[CONF-BUILD-014](../requirements/configuration.md#conf-build-014),
[CONF-BUILD-017](../requirements/configuration.md#conf-build-017)

## 2026-12-20 — Mushroom period follows the temperature: 518 ppm/°C

- The RAR502 still loses the mushroom (firmware 4c0c807). Period computed from the Home Assistant reception times,
  2026-12-10 to 12-20: 19 485 X10 frames, 245 one-hour regressions, indoors at 16.6–21 °C, on battery.
- Period = 43.000 s at 20.7 °C, +22.3 ms/°C (518 ppm/°C), correlation 0.998; median 42.931 s, range 42.903–43.001 s.
  No visible effect of the battery voltage (the buck-boost holds VCC). The temperature includes `TEMPERATURE_OFFSET=0.9`.
- At the median the 2 s tolerance of the base is used up in about 21 min, which matches the bench run of 2026-12-02.
- Simulation on the last 5 days, law fitted on the first 5, base losing the channel at 2 s of cumulated drift:
  about 65 losses per day uncorrected, 12 with `SLEEP_TIME_MS` recalibrated, 0.4 with the sleep corrected for temperature.
- Not measured: the law outside 16–21 °C (winter outdoors), and the corrected firmware on the board.

Requirements: [CONF-BUILD-014](../requirements/configuration.md#conf-build-014),
[CONF-BUILD-017](../requirements/configuration.md#conf-build-017),
[CONF-BUILD-018](../requirements/configuration.md#conf-build-018)
