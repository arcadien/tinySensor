#ifndef __WATCHDOG_SLEEP__
#define __WATCHDOG_SLEEP__

#include <stdint.h>

// CONF-BUILD-017: nominal watchdog timeouts in ms, index i = WDP value 9 - i
static const uint8_t WATCHDOG_STEP_COUNT = 10;
static const uint16_t WATCHDOG_STEP_MS[WATCHDOG_STEP_COUNT] = {
    8000, 4000, 2000, 1000, 500, 250, 125, 64, 32, 16};

// Greedy split of `ms`: counts[i] periods of WATCHDOG_STEP_MS[i]; a remainder
// under 16 ms is dropped. Subtraction, not division: no 32-bit divide on AVR.
inline void SplitWatchdogSleep(uint32_t ms,
                               uint16_t counts[WATCHDOG_STEP_COUNT]) {
  for (uint8_t i = 0; i < WATCHDOG_STEP_COUNT; i++) {
    counts[i] = 0;
    while (ms >= WATCHDOG_STEP_MS[i]) {
      ms -= WATCHDOG_STEP_MS[i];
      counts[i]++;
    }
  }
}

// CONF-BUILD-018: real length of a nominal sleep in 16 ms steps. The timeouts
// double exactly (8 s step = 512 x 16 ms step), their nominal names do not.
inline uint32_t WatchdogStepsFromMs(uint32_t ms) {
  uint32_t steps = 0;
  uint16_t length = 512;
  for (uint8_t i = 0; i < WATCHDOG_STEP_COUNT; i++, length >>= 1) {
    while (ms >= WATCHDOG_STEP_MS[i]) {
      ms -= WATCHDOG_STEP_MS[i];
      steps += length;
    }
  }
  return steps;
}

// Inverse: the nominal ms that SplitWatchdogSleep splits into `steps`.
inline uint32_t WatchdogMsFromSteps(uint32_t steps) {
  uint32_t ms = 0;
  uint16_t length = 512;
  for (uint8_t i = 0; i < WATCHDOG_STEP_COUNT; i++, length >>= 1) {
    while (steps >= length) {
      steps -= length;
      ms += WATCHDOG_STEP_MS[i];
    }
  }
  return ms;
}

// `ms` corrected for a watchdog period that lengthens by ppmPerDegree. `carry`
// keeps the part finer than a step (at most half of one) for the next sleep.
inline uint32_t CompensateSleepMs(uint32_t ms, float ppmPerDegree,
                                  float degreesAboveReference, float &carry) {
  uint32_t steps = WatchdogStepsFromMs(ms);
  float exact = carry - steps * (ppmPerDegree * 1e-6f) * degreesAboveReference;
  int32_t whole = (int32_t)(exact < 0 ? exact - 0.5f : exact + 0.5f);
  carry = exact - whole;
  return WatchdogMsFromSteps(steps + whole);
}

#endif
