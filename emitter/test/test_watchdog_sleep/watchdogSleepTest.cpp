/*
 * This file is part of the TinySensor distribution
 * (https://github.com/arcadien/TinySensor)
 *
 * Copyright (c) 2026 Aurélien Labrosse
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

/*
 * CONF-BUILD-017: SLEEP_TIME_MS split over the nominal watchdog timeouts.
 *
 * Production side must provide (not created here), in lib/hal/WatchdogSleep.h
 * (pure, no AVR header, compiles natively; Attiny84aHal::HibernateMs uses it):
 *
 *   static const uint8_t WATCHDOG_STEP_COUNT = 10;
 *   // 8000, 4000, 2000, 1000, 500, 250, 125, 64, 32, 16 ms (index = WDP 9..0)
 *   extern const uint16_t WATCHDOG_STEP_MS[WATCHDOG_STEP_COUNT];
 *   // Greedy split: counts[i] = number of WATCHDOG_STEP_MS[i] periods; a
 *   // remainder under 16 ms is dropped. Every entry of counts is written.
 *   void SplitWatchdogSleep(uint32_t ms, uint16_t counts[WATCHDOG_STEP_COUNT]);
 *
 * (The table may be a header `static const` or defined in a .cpp of lib/hal;
 * the function may be inline.)
 *
 * CONF-BUILD-018: temperature correction of the sleep, in real watchdog steps
 * (16 ms step = 1, 8 s step = 512). Production side must provide (not created
 * here), same header, pure inline:
 *
 *   uint32_t WatchdogStepsFromMs(uint32_t ms);
 *   uint32_t WatchdogMsFromSteps(uint32_t steps);
 *   // carry: part of the correction finer than a step, owned by the caller
 *   uint32_t CompensateSleepMs(uint32_t ms, float ppmPerDegree,
 *                              float degreesAboveReference, float &carry);
 */

#include <WatchdogSleep.h>
#include <cmath>
#include <unity.h>

void setUp(void) {}
void tearDown(void) {}

// @req CONF-BUILD-017
void Expect_step_table_to_be_the_nominal_watchdog_timeouts() {
  // Given
  const uint16_t expected[10] = {8000, 4000, 2000, 1000, 500,
                                 250,  125,  64,   32,   16};

  // When
  const uint16_t *table = WATCHDOG_STEP_MS;

  // Then
  TEST_ASSERT_EQUAL_UINT8(10, WATCHDOG_STEP_COUNT);
  TEST_ASSERT_EQUAL_UINT16_ARRAY(expected, table, 10);
}

struct SplitCase {
  const char *id;
  uint32_t ms;
  // counts for 8000, 4000, 2000, 1000, 500, 250, 125, 64, 32, 16 ms
  uint16_t counts[10];
};

static const SplitCase splitCases[] = {
    {"40250-is-5x8000-250", 40250, {5, 0, 0, 0, 0, 1, 0, 0, 0, 0}},
    {"300000-is-37x8000-4000", 300000, {37, 1, 0, 0, 0, 0, 0, 0, 0, 0}},
    {"43000-is-5x8000-2000-1000", 43000, {5, 0, 1, 1, 0, 0, 0, 0, 0, 0}},
    {"16-is-one-16", 16, {0, 0, 0, 0, 0, 0, 0, 0, 0, 1}},
    {"15-sleeps-nothing", 15, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}},
    {"0-sleeps-nothing", 0, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}},
    {"8015-drops-15", 8015, {1, 0, 0, 0, 0, 0, 0, 0, 0, 0}},
    {"7999-uses-every-short-step", 7999, {0, 1, 1, 1, 1, 1, 1, 1, 1, 1}},
};

// @req CONF-BUILD-017
void Expect_sleep_split_greedily_over_watchdog_steps() {
  for (const SplitCase &c : splitCases) {
    // Given: counts pre-filled so every entry must be written
    uint16_t counts[10];
    for (uint16_t &n : counts) n = 0xBEEF;

    // When
    SplitWatchdogSleep(c.ms, counts);

    // Then
    TEST_ASSERT_EQUAL_UINT16_ARRAY_MESSAGE(c.counts, counts, 10, c.id);
  }
}

// Real length, in 16 ms steps, of the periods HibernateMs(ms) sleeps.
static uint32_t RealSteps(uint32_t ms) {
  uint16_t counts[10];
  SplitWatchdogSleep(ms, counts);
  uint32_t steps = 0;
  for (int i = 0; i < 10; i++) {
    steps += (uint32_t)counts[i] * (512 >> i);
  }
  return steps;
}

struct StepsFromMsCase {
  const char *id;
  uint32_t ms;
  uint32_t steps;
};

static const StepsFromMsCase stepsFromMsCases[] = {
    {"0-is-0", 0, 0},
    {"15-is-0", 15, 0},
    {"16-is-1", 16, 1},
    {"125-is-8", 125, 8},
    {"250-is-16", 250, 16},
    {"8000-is-512-not-500", 8000, 512},
    {"40250-is-2576", 40250, 2576},
    {"40314-is-2580", 40314, 2580},
    {"300000-is-19200", 300000, 19200},
};

// @req CONF-BUILD-018
void Expect_nominal_sleep_converted_to_its_real_watchdog_steps() {
  for (const StepsFromMsCase &c : stepsFromMsCases) {
    // Given
    uint32_t ms = c.ms;

    // When
    uint32_t steps = WatchdogStepsFromMs(ms);

    // Then
    TEST_ASSERT_EQUAL_UINT32_MESSAGE(c.steps, steps, c.id);
  }
}

struct MsFromStepsCase {
  const char *id;
  uint32_t steps;
  uint32_t ms;
};

static const MsFromStepsCase msFromStepsCases[] = {
    {"0-is-0", 0, 0},
    {"1-is-16", 1, 16},
    {"512-is-8000", 512, 8000},
    {"2577-is-40266", 2577, 40266},
    {"2578-is-40282", 2578, 40282},
    {"2580-is-40314", 2580, 40314},
    {"2584-is-40375", 2584, 40375},
};

// @req CONF-BUILD-018
void Expect_watchdog_steps_converted_to_their_nominal_sleep() {
  for (const MsFromStepsCase &c : msFromStepsCases) {
    // Given
    uint32_t steps = c.steps;

    // When
    uint32_t ms = WatchdogMsFromSteps(steps);

    // Then
    TEST_ASSERT_EQUAL_UINT32_MESSAGE(c.ms, ms, c.id);
  }
}

// @req CONF-BUILD-018
void Expect_every_step_count_slept_exactly_after_the_split() {
  // 0 to 6000 covers every combination of short steps, with 0 to 11 x 8 s
  for (uint32_t steps = 0; steps <= 6000; steps++) {
    // Given / When
    uint32_t ms = WatchdogMsFromSteps(steps);

    // Then
    TEST_ASSERT_EQUAL_UINT32(steps, RealSteps(ms));
    TEST_ASSERT_EQUAL_UINT32(steps, WatchdogStepsFromMs(ms));
  }
}

// Steps slept at a constant temperature, starting with no carry.
struct CompensationCase {
  const char *id;
  uint32_t ms;
  uint32_t steps;  // real length of ms
  float ppm;
  float degrees;  // above the reference
  uint32_t first;
  uint32_t min;
  uint32_t max;
};

static const CompensationCase compensationCases[] = {
    {"20.7C-reference", 40314, 2580, 518, 20.7f - 20.7f, 2580, 2580, 2580},
    // 2584.009 on average: the carry adds a 2585 about every 107 cycles
    {"17.7C", 40314, 2580, 518, 17.7f - 20.7f, 2584, 2584, 2585},
    {"22.7C-mean-2577.3", 40314, 2580, 518, 22.7f - 20.7f, 2577, 2577, 2578},
    {"0C-mean-2607.7", 40314, 2580, 518, 0.0f - 20.7f, 2608, 2607, 2608},
    {"300s-5C-above", 300000, 19200, 518, 5.0f, 19150, 19150, 19151},
    {"no-drift", 40314, 2580, 0, 10.0f, 2580, 2580, 2580},
};

// @req CONF-BUILD-018
void Expect_first_sleep_corrected_to_the_nearest_step() {
  for (const CompensationCase &c : compensationCases) {
    // Given
    float carry = 0;

    // When
    uint32_t ms = CompensateSleepMs(c.ms, c.ppm, c.degrees, carry);

    // Then
    TEST_ASSERT_EQUAL_UINT32_MESSAGE(c.first, RealSteps(ms), c.id);
  }
}

// @req CONF-BUILD-018
void Expect_mean_sleep_without_rounding_bias_over_many_cycles() {
  const int cycles = 1000;
  for (const CompensationCase &c : compensationCases) {
    // Given
    float carry = 0;
    double total = 0;
    uint32_t min = 0xFFFFFFFF;
    uint32_t max = 0;

    // When
    for (int i = 0; i < cycles; i++) {
      uint32_t steps =
          RealSteps(CompensateSleepMs(c.ms, c.ppm, c.degrees, carry));
      total += steps;
      min = steps < min ? steps : min;
      max = steps > max ? steps : max;
      TEST_ASSERT_TRUE_MESSAGE(std::fabs(carry) <= 0.5f, c.id);
    }

    // Then: after 1000 cycles, less than one step away from the exact sum
    double exact = cycles * c.steps * (1.0 - c.ppm * 1e-6 * c.degrees);
    TEST_ASSERT_EQUAL_UINT32_MESSAGE(c.min, min, c.id);
    TEST_ASSERT_EQUAL_UINT32_MESSAGE(c.max, max, c.id);
    TEST_ASSERT_TRUE_MESSAGE(std::fabs(total - exact) < 1.0, c.id);
  }
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(Expect_step_table_to_be_the_nominal_watchdog_timeouts);
  RUN_TEST(Expect_sleep_split_greedily_over_watchdog_steps);
  RUN_TEST(Expect_nominal_sleep_converted_to_its_real_watchdog_steps);
  RUN_TEST(Expect_watchdog_steps_converted_to_their_nominal_sleep);
  RUN_TEST(Expect_every_step_count_slept_exactly_after_the_split);
  RUN_TEST(Expect_first_sleep_corrected_to_the_nearest_step);
  RUN_TEST(Expect_mean_sleep_without_rounding_bias_over_many_cycles);
  return UNITY_END();
}
