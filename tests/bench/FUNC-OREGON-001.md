<!-- @req FUNC-OREGON-001 -->
<!-- @req FUNC-OREGON-002 -->
# Bench test FUNC-OREGON-001 — Oregon half-bit and full bit durations on air

Requirements: [FUNC-OREGON-001](../../requirements/functional.md#func-oregon-001), [FUNC-OREGON-002](../../requirements/functional.md#func-oregon-002). Manual test, run before each release, at step **B9** ([bring-up.md](bring-up.md)); add a line to *Results* for each release.

## Equipment
- The board under test, flashed with an Oregon build (THGR228N frames).
- A Pro Micro with an RXB6 433 MHz receiver running the *pulse-width debug firmware*: for each decoded Oregon frame it prints the mean width of the short highs, short lows, long highs and long lows of that frame, in µs.
- Optional: a real Oregon sensor (THGN132N) as a reference.

**Gap:** the pulse-width debug firmware is not in the repository yet (it lives in a scratchpad). Until it is committed, any receiver firmware that prints those four means per frame will do.

## Setup
1. Board and receiver 1–3 m apart, indoors.
2. Receiver on USB, serial monitor open.

## Steps
1. Let the board send at least 3 frames; note the four means of each frame.
2. Optional: note the same for a real THGN132N to check the receiver.

## Pass criteria
The RXB6 shortens highs and lengthens lows by the same amount, so a duration is the mean of an adjacent high and low of the same length:
- half-bit = (short high + short low) / 2, between **478 and 498 µs** (488 µs ± 2 %);
- full bit = (long high + long low) / 2, between **956 and 996 µs** (976 µs ± 2 %);
- on every frame noted.

## Results
| Date | Release (tag / commit) | Board | Half-bit (short H + L) / 2 | Full bit (long H + L) / 2 | Pass | By | Notes |
|---|---|---|---|---|---|---|---|
| 2026-12-01 | — (reference) | real THGN132N | (352 + 623) / 2 = 487.5 µs | — | reference | — | Receiver check |
| 2026-12-01 | firmware before the fix | mushroom (v2.2) | (556 + 564) / 2 = 560 µs | — | FAIL | — | Bits at ~893 Hz, not 1024 Hz |
