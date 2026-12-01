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
1. Board and receiver antenna less than 1 m apart, indoors (the RXB6 high/low split depends on signal strength).
2. Receiver on USB, serial monitor open.

## Steps
1. Let the board send at least 3 frames; note the four means of each frame.
2. Optional: note the same for a real THGN132N to check the receiver.

## Pass criteria
On every frame noted, with SH / SL / LH / LL the frame means of the short highs, short lows, long highs and long lows:
- half-bit pair SH + SL between **956 and 996 µs** (976 µs ± 2 %);
- full-bit pair LH + LL between **1913 and 1991 µs** (1952 µs ± 2 %);
- THGN132N split, each ± 25 µs:
  - SH between **368 and 418 µs** (393 µs);
  - SL between **552 and 602 µs** (577 µs);
  - LH between **863 and 913 µs** (888 µs);
  - LL between **1041 and 1091 µs** (1066 µs).

## Results
The rows of the first table were checked against the previous symmetric criteria (half-bit (SH + SL) / 2 in 478–498 µs, full bit (LH + LL) / 2 in 956–996 µs, receiver 1–3 m); their columns are kept as written. New rows use the second table.

| Date | Release (tag / commit) | Board | Half-bit (short H + L) / 2 | Full bit (long H + L) / 2 | Pass | By | Notes |
|---|---|---|---|---|---|---|---|
| 2026-12-01 | — (reference) | real THGN132N | (352 + 623) / 2 = 487.5 µs | — | reference | — | Receiver check |
| 2026-12-01 | firmware before the fix | mushroom (v2.2) | (556 + 564) / 2 = 560 µs | — | FAIL | — | Bits at ~893 Hz, not 1024 Hz |

| Date | Release (tag / commit) | Board | SH / SL / SH + SL (µs) | LH / LL / LH + LL (µs) | Pass | By | Notes |
|---|---|---|---|---|---|---|---|
