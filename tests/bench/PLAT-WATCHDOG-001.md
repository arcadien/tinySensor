<!-- @req PLAT-WATCHDOG-001 -->
# Bench test PLAT-WATCHDOG-001 — a hung awake part resets the chip, sleep is unaffected

Requirement: [PLAT-WATCHDOG-001](../../requirements/platform.md#plat-watchdog-001). Manual test, run before each release, at step **B12** ([bring-up.md](bring-up.md)); add a line to *Results* for each release.

## Equipment
- The board under test with its BME280 (v3.0, and the mushroom's v2.2 board once reflashed).
- A 2-channel scope (or the receiver alone for a rough check), a Dupont F wire to GND, the receiver ([PLAT-DECODE-003](PLAT-DECODE-003.md)) or the RAR502 / Home Assistant.

## Setup
1. Board flashed with its environment; note its period (`SLEEP_TIME_IN_SECONDS` or `SLEEP_TIME_MS`, `docs/environments.md`).
2. Scope CH1 on SENSOR_VCC (PA2): it rises at the start of the awake part and falls at its end or at a reset. CH2 on the radio data pin (or watch the LED and the receiver).

## Steps
1. Hang: during a sleep, tie SCL (then, in a second run, SDA) to GND at the sensor connector. Watch 3 rises of SENSOR_VCC.
2. Recovery: keep the wire until a SENSOR_VCC rise, release it within 2 s, and time the first frame from that rise.
3. Normal run: no wire, let the board run 5 cycles; time the frames on the receiver and watch SENSOR_VCC during the sleeps.

## Pass criteria
- Step 1: no frame is sent while the line is held; SENSOR_VCC stays high from each rise until a drop 8 to 16 s later (the reset), then rises again at once (the next cycle starts without sleeping first). Same with SDA, unless the cycle ends on its own with SDA held (frames at the normal period, no hang): then no reset is expected; note it.
- Step 2: frames come out within the normal awake time after the rise (a few seconds, no sleep period before them), then at the board's normal period.
- Step 3: the frame interval is the one of [PLAT-POWER-001](PLAT-POWER-001.md) / [CONF-BUILD-017](../../requirements/configuration.md#conf-build-017) (unchanged from the previous release); SENSOR_VCC never rises during a sleep (no reset), including sleeps longer than 16 s.

## Results
| Date | Release (tag / commit) | Board | SCL / SDA held: rise → reset | First frame after release | Interval, 5 cycles | Pass | By | Notes |
|---|---|---|---|---|---|---|---|---|
