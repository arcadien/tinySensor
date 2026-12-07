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
 */

#include <WatchdogSleep.h>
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

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(Expect_step_table_to_be_the_nominal_watchdog_timeouts);
  RUN_TEST(Expect_sleep_split_greedily_over_watchdog_steps);
  return UNITY_END();
}
