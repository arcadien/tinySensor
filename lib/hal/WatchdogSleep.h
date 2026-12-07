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

#endif
