<!-- @req FUNC-OREGON-017 -->
# Bench test FUNC-OREGON-017 — tinySensor shown by an original Oregon base station

Requirement: [FUNC-OREGON-017](../../requirements/functional.md#func-oregon-017). Manual test, run before each release, at step **B10** ([bring-up.md](bring-up.md)); add a line to *Results* for each release.

## Equipment
- The board under test, flashed with an Oregon build sending THGR228N frames (temperature + humidity), on channel 3.
- An Oregon Scientific RAR502 base station (it already shows a THGN132N on channel 1 and a THGR122N on channel 2).
- An RFLink gateway / Home Assistant, or the receiver (step A), to read the frame values.

## Setup
1. Board within 3 m of the base station.

## Steps
1. Power-cycle the base station (batteries out, then in): it searches for sensors for a few minutes.
2. Within 1 minute, reset the board (power-cycle it).
3. Wait up to 10 minutes, watching channel 3 on the base station.
4. Note the temperature and humidity shown, and those of the same frame on RFLink / Home Assistant.

## Pass criteria
- Channel 3 shows the board within 10 minutes.
- Its temperature and humidity match the RFLink / Home Assistant values of the frame (temperature ± 0.1 °C, humidity ± 1 %).

Informative: a firmware variant that shifted every pulse by a constant time was tried and rejected; the accepted timing is the one of FUNC-OREGON-001.

## Results
| Date | Release (tag / commit) | Board | Shown on ch 3 | T / H (base) | T / H (RFLink / HA) | Pass | By | Notes |
|---|---|---|---|---|---|---|---|---|
| 2026-12-01 | firmware before the fix | mushroom (v2.2) | no | — | — | FAIL | — | Suspected: no CRC in byte 9, bits at ~893 Hz |
| 2026-12-02 | eb3157c | mushroom (v2.2) | yes | 12.3 °C / 45 % | 12.3 °C / 45 % (fake values the bench build sends) | yes | — | Shown after a base reset, twice |
| 2026-12-02 | 722f3d4 | mushroom (v2.2), on battery, real BME280 | yes | 22.9 °C / 54 % | 23.1 °C / 53 % (HA, previous frame) | yes | — | Shown at once after a base reset; interval 42.7 s. Same firmware at 51.2 s interval (6 watchdog periods) was not shown |
| 2026-12-02 | 722f3d4 and bench variants | mushroom (v2.2) | no | — | frames decoded by RFLink/HA and tinyDecoders | FAIL | — | After 15:15 not shown again, base next to the emitter, several full resets: production on battery at 42.7 s; bench builds with a rising fake value at 42.7 s (copies 265 ms apart) and at 34.2 s (copies 500 ms apart). Acceptance is intermittent; base batteries not checked |
| 2026-12-02 | 4c0c807 | mushroom (v2.2), on battery, real BME280 | yes | 20.9 °C / 58 % | 21.5 °C / 56 % (HA, next frame) | yes | — | Shown at once after a reset. Frame FF FF + bytes 0-9 (ends with the CRC), period 43.003 s. Bench build of the same shape with a rising fake value tracked for ~21 min at 42.93 s before the fix to 43.0 s |
