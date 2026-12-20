/*
 * This file is part of the TinySensor distribution
 * (https://github.com/arcadien/TinySensor)
 *
 * Copyright (c) 2019 Aurélien Labrosse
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
#if defined(NATIVE)

/*
 * TECH-MAIN-001: one cycle is `void runCycle(Hal *hal)`.
 * Runs only in the native_cycle_* envs (one per build variant family); the
 * #ifdef blocks below mirror each env's build_flags.
 *
 * Production side must provide (not created here):
 *   - include/main.h declaring `void runCycle(Hal *hal);`
 *   - src/main.cpp defining runCycle, with main() compiled out under UNIT_TEST
 */

#include <TestHal.h>
#include <WatchdogSleep.h>
#include <config.h>
#include <conversionTools.h>
#include <main.h>
#include <algorithm>
#include <cmath>
#include <unity.h>
#include <vector>

#include <EnvironmentEncoder.h>
#include <Measurements.h>
#include <x10rf.h>

#if defined(USE_BMP280) || defined(USE_BME280)
/*
 * FUNC-SENSOR-004. Production side must provide (not created here), in the
 * native branch of include/BMx280.h:
 *   - `bool Begin()`: true when the chip identifies itself (0x58 / 0x60)
 *   - a test hook `static int NativeFailuresBeforeId` (default 0): number of
 *     Begin() calls returning false before one returns true, each failing
 *     call decrementing it; a negative value means Begin() never succeeds
 *     (sensor unplugged).
 */
#include <BMx280.h>
#define BMX280_FITTED
#endif

/*
 * FUNC-SENSOR-005. Production side must provide (not created here), test
 * hooks in the native branches of the sensor wrappers, so a cycle can be run
 * with a given sensor reading:
 *   - include/BMx280.h: `static inline float NativeTemperature = 0;`,
 *     returned by GetTemperature()
 *
 * FUNC-SENSOR-001. Production side must provide (not created here), in the
 * native branch of include/BMx280.h:
 *   - `static inline float NativePressure = 0;`: the reading in Pa, returned
 *     by GetPressure()
 *   - `static inline float NativeHumidity = 0;`: the reading in %, returned
 *     by GetHumidity()
 * and read the pressure on a BMP280 build too, with a humidity of 0 %.
 *
 * FUNC-SENSOR-002. Production side must provide (not created here), in the
 * native branch of include/Ds18b20.h, replacing `NativeTemperature`:
 *   - `static inline int16_t NativeRaw = 0;`: the reading in 1/16 °C
 *   - `static inline bool NativeReadOk = false;`: the read status, apart from
 *     the value (false = no presence pulse, CRC mismatch or all-zero
 *     scratchpad on AVR), so raw 0 (0.0 °C) is a valid reading.
 * The cycle then uses NativeRaw / 16 °C, unrounded, only when NativeReadOk.
 */
#if defined(USE_DS18B20)
#include <Ds18b20.h>
#endif

#if defined(USE_OREGON) || defined(USE_LACROSSE)
#define ENVIRONMENT_PROTOCOL
#define ENVIRONMENT_FRAMES 2  // FUNC-MAIN-001: environment frame sent twice
#endif

// An environment frame needs a protocol and a temperature. On native builds
// only the BMx280 stub yields one by default: the Ds18b20 stub read fails.
#if defined(ENVIRONMENT_PROTOCOL) && \
    (defined(USE_BMP280) || defined(USE_BME280))
#define EXPECT_ENVIRONMENT_FRAME
// FUNC-MAIN-001: Delay30ms added between the two copies, on top of the
// transmission's own trailing Delay30ms (9 x 30 = 270 ms of silence).
#define ENVIRONMENT_GAP_EXTRA_30MS 8
#if defined(USE_OREGON)
#define ENVIRONMENT_MIN_GAP_US 246000UL  // one Oregon frame
#else
#define ENVIRONMENT_MIN_GAP_US 98000UL  // one Lacrosse frame
#endif
#endif

#if defined(USE_BH1750)
#define LIGHT_FRAMES 2  // luminosity frame is sent twice
#endif

// CONF-BUILD-016: production config.h must default TEMPERATURE_OFFSET to 0;
// this fallback only keeps the reference buildable before it does.
#if !defined(TEMPERATURE_OFFSET)
#define TEMPERATURE_OFFSET 0
#endif

// CONF-BUILD-018: built by test/build_variants/check_sensor_selection.sh. The
// incomplete flag combinations must fail on the config.h #error, not here.
#if defined(SLEEP_DRIFT_PPM) && defined(SLEEP_TIME_MS) && \
    defined(SLEEP_REFERENCE_TEMPERATURE)
#define SLEEP_CORRECTED
#endif

// Recorded by TestHal_::Init() (TECH-HAL-006).
static const unsigned char INIT = 'I';

// Extra tokens, on top of TestHal_'s radio/delay tokens.
static const unsigned char POWER_ON = '+';
static const unsigned char POWER_OFF = '-';
static const unsigned char HIBERNATE = 'Z';
static const unsigned char LED_ON = 'O';
static const unsigned char LED_OFF = 'o';
static const unsigned char DELAY_30MS = 'M';

// Plausible ADC readings: VCC ~3 V, battery ~2.3 V, both above
// LOW_BATTERY_VOLTAGE so every frame of the variant is sent.
static void SetNominalReadings(TestHal_ &hal) {
  hal.rawInternal11ref = 375;
  hal.rawBattery = 800;
  hal.rawAnalogSensor = 512;
}

// Also records power, LED, Delay30ms and hibernate calls in Orders, so the
// cycle order is visible; Delay30ms and Hibernate do not sleep.
class CycleSpyHal : public TestHal_ {
 public:
  int hibernateCalls = 0;
  uint16_t hibernateSeconds = 0xFFFF;
  int hibernateMsCalls = 0;
  uint32_t hibernateMs = 0xFFFFFFFF;

  CycleSpyHal() { SetNominalReadings(*this); }

  void PowerOnSensors() override {
    TestHal_::PowerOnSensors();
    Orders.push_back(POWER_ON);
  }
  void PowerOffSensors() override {
    TestHal_::PowerOffSensors();
    Orders.push_back(POWER_OFF);
  }
  void LedOn() override {
    TestHal_::LedOn();
    Orders.push_back(LED_ON);
  }
  void LedOff() override {
    TestHal_::LedOff();
    Orders.push_back(LED_OFF);
  }
  void Delay30ms() override { Orders.push_back(DELAY_30MS); }
  void Hibernate(uint16_t seconds) override {
    hibernateCalls++;
    hibernateSeconds = seconds;
    Orders.push_back(HIBERNATE);
  }
  // CONF-BUILD-017. Production side must add to Hal (and implement in
  // TestHal_ and Attiny84aHal): `virtual void HibernateMs(uint32_t ms) = 0;`
  void HibernateMs(uint32_t ms) override {
    hibernateMsCalls++;
    hibernateMs = ms;
    Orders.push_back(HIBERNATE);
  }
};

// Frames one cycle must send for this build variant, in order.
static int ExpectedFrameCount() {
  int frames = 1;  // BATTERY_VOLTAGE_X10_ID is set in every native_cycle env
#if defined(ANALOG1_X10_ID)
  frames++;
#endif
#if defined(USE_BH1750)
  frames += LIGHT_FRAMES;
#endif
#if defined(EXPECT_ENVIRONMENT_FRAME)
  frames += ENVIRONMENT_FRAMES;
#endif
  return frames;
}

// Appends one TRANSMIT_WITH_LED transmission recorded on `ref` (which
// includes the encoder's own LED calls, e.g. x10rf::SendCommand).
static void AppendFrame(std::vector<unsigned char> &expected,
                        CycleSpyHal &ref) {
  expected.push_back(LED_ON);
  expected.insert(expected.end(), ref.Orders.begin(), ref.Orders.end());
  expected.push_back(LED_OFF);
  expected.push_back(DELAY_30MS);
  ref.ClearOrders();
}

// One TRANSMIT_WITH_LED ends with LedOff then Delay30ms; the BMx280 settle
// delay and x10rf's inner LedOff do not match this pair.
static int CountTransmissions(const std::vector<unsigned char> &orders) {
  int n = 0;
  for (size_t i = 1; i < orders.size(); i++) {
    n += (orders[i - 1] == LED_OFF && orders[i] == DELAY_30MS);
  }
  return n;
}

#if defined(ENVIRONMENT_PROTOCOL)
// Orders of one environment encoder Send(), without the LED/delay wrapper.
// Default: native BMx280 stub values; CONF-BUILD-016: offset on the
// temperature only. FUNC-SENSOR-001: a BMx280 (BMP280 included) gives
// humidity and pressure (hPa).
static std::vector<unsigned char> EnvironmentFrameOrders(
    bool lowBattery = false, float temperature = 0 + TEMPERATURE_OFFSET,
    float humidity = 0, float pressureHpa = 0) {
  CycleSpyHal ref;
  Measurements m;
  m.SetTemperature(temperature);
#if defined(BMX280_FITTED)
  m.SetHumidity(humidity);
#if !defined(OREGON_NO_PRESSURE)
  m.SetPressure(pressureHpa);  // CONF-BUILD-013: without -> THGR228N frame
#endif
#endif
  EnvironmentEncoder environment(&ref);
  ConfigureEncoder(environment);
  ApplyMeasurements(environment, m, lowBattery);
  environment.Send();
  return ref.Orders;
}
#endif

#if defined(EXPECT_ENVIRONMENT_FRAME)
// Duration of a recorded token in microseconds; non-delay tokens take 0.
static unsigned long TokenDurationUs(unsigned char token) {
  switch (token) {
    case DELAY_30MS:
      return 30000;
    case 'D':
      return 512;
    case 'P':
      return 1024;
    case 'A':
      return 400;
    default:
      return 0;
  }
}
#endif

// HAL sequence of one iteration of the former while(1) loop, rebuilt with
// direct encoder calls on a separate HAL.
static std::vector<unsigned char> ReferenceCycleOrders() {
  CycleSpyHal ref;
  std::vector<unsigned char> expected;
  expected.push_back(INIT);  // TECH-HAL-006
  expected.push_back(POWER_ON);
#if defined(USE_BMP280) || defined(USE_BME280)
  expected.push_back(DELAY_30MS);  // BMx280 settle delay in ReadEnvironment
#endif

  x10rf x10(&ref, 2);
  uint16_t vccMv = ref.ComputeVccMv(INTERNAL_1v1);
#if defined(BATTERY_IS_VCC)
  uint16_t batteryMv = vccMv;
#else
  uint16_t batteryMv = ref.ConvertAnalogValueToMv(ref.GetRawBattery(), vccMv);
#if defined(BATTERY_DIVIDER)
  batteryMv *= BATTERY_DIVIDER;  // FUNC-BATTERY-002: PA1 reads battery / ratio
#endif
#endif
  x10.RFXmeter(BATTERY_VOLTAGE_X10_ID, ConversionTools::dec16ToHex(batteryMv));
  AppendFrame(expected, ref);

#if defined(ANALOG1_X10_ID)
  uint16_t analogMv =
      ref.ConvertAnalogValueToMv(ref.GetRawAnalogSensor(), vccMv);
  x10.RFXmeter(ANALOG1_X10_ID, ConversionTools::dec16ToHex(analogMv));
  AppendFrame(expected, ref);
#endif

#if defined(USE_BH1750)
  LacrosseWS7000 light(&ref);
  light.SetAddress(LACROSSE_ID);
  light.SetLuminosity(0);  // native LightSensor stub value
  for (int i = 0; i < LIGHT_FRAMES; i++) {
    light.Send();
    AppendFrame(expected, ref);
  }
#endif

#if defined(EXPECT_ENVIRONMENT_FRAME)
  std::vector<unsigned char> frame = EnvironmentFrameOrders();
  for (int i = 0; i < ENVIRONMENT_FRAMES; i++) {
    if (i > 0) {
      expected.insert(expected.end(), ENVIRONMENT_GAP_EXTRA_30MS, DELAY_30MS);
    }
    ref.Orders = frame;
    AppendFrame(expected, ref);
  }
#endif

  expected.push_back(POWER_OFF);
  expected.push_back(HIBERNATE);
  return expected;
}

// Orders of the X10 battery meter frame, without the LED/delay wrapper.
static std::vector<unsigned char> BatteryFrameOrders() {
  CycleSpyHal ref;
  x10rf x10(&ref, 2);
  uint16_t vccMv = ref.ComputeVccMv(INTERNAL_1v1);
#if defined(BATTERY_IS_VCC)
  uint16_t batteryMv = vccMv;
#else
  uint16_t batteryMv =
      ref.ConvertAnalogValueToMv(ref.GetRawBattery(), vccMv) * BATTERY_DIVIDER;
#endif
  x10.RFXmeter(BATTERY_VOLTAGE_X10_ID, ConversionTools::dec16ToHex(batteryMv));
  return ref.Orders;
}

static bool Contains(const std::vector<unsigned char> &orders,
                     const std::vector<unsigned char> &frame) {
  return std::search(orders.begin(), orders.end(), frame.begin(),
                     frame.end()) != orders.end();
}

static int Count(const std::vector<unsigned char> &orders, unsigned char c) {
  int n = 0;
  for (unsigned char o : orders) {
    n += (o == c);
  }
  return n;
}

// @req TECH-MAIN-001
// @req PLAT-POWER-002 (sensor power on first, off before hibernate)
void Expect_cycle_powers_sensors_first_then_powers_off_and_hibernates_last() {
  // Given
  CycleSpyHal spy;

  // When
  runCycle(&spy);

  // Then
  const std::vector<unsigned char> &orders = spy.Orders;
  TEST_ASSERT_TRUE(orders.size() >= 4);
  TEST_ASSERT_EQUAL_CHAR(POWER_ON, orders[1]);  // orders[0] is Init()
  TEST_ASSERT_EQUAL_CHAR(POWER_OFF, orders[orders.size() - 2]);
  TEST_ASSERT_EQUAL_CHAR(HIBERNATE, orders.back());
  TEST_ASSERT_EQUAL_INT(1, Count(orders, POWER_ON));
  TEST_ASSERT_EQUAL_INT(1, Count(orders, POWER_OFF));
  TEST_ASSERT_EQUAL_INT(1, Count(orders, HIBERNATE));
  TEST_ASSERT_FALSE(spy.SensorIsPowered);
}

// @req CONF-BUILD-017 (SLEEP_TIME_MS set: HibernateMs, not Hibernate)
// @req CONF-BUILD-006 (otherwise Hibernate(SLEEP_TIME_IN_SECONDS))
// @req CONF-BUILD-018 (without SLEEP_DRIFT_PPM: exactly SLEEP_TIME_MS)
void Expect_cycle_sleeps_SLEEP_TIME_MS_when_set_else_SLEEP_TIME_IN_SECONDS() {
  // Given
  CycleSpyHal spy;

  // When
  runCycle(&spy);

  // Then
#if defined(SLEEP_TIME_MS)
  TEST_ASSERT_EQUAL_INT(0, spy.hibernateCalls);
  TEST_ASSERT_EQUAL_INT(1, spy.hibernateMsCalls);
#if !defined(SLEEP_CORRECTED)  // corrected value: CONF-BUILD-018 tests
  TEST_ASSERT_EQUAL_UINT32(SLEEP_TIME_MS, spy.hibernateMs);
#endif
#else
  TEST_ASSERT_EQUAL_INT(0, spy.hibernateMsCalls);
  TEST_ASSERT_EQUAL_INT(1, spy.hibernateCalls);
  TEST_ASSERT_EQUAL_UINT16(SLEEP_TIME_IN_SECONDS, spy.hibernateSeconds);
#endif
}

// @req TECH-HAL-006
void Expect_cycle_initialises_hal_once_before_any_other_hal_call() {
  // Given
  CycleSpyHal spy;

  // When
  runCycle(&spy);

  // Then
  TEST_ASSERT_TRUE(spy.Orders.size() > 0);
  TEST_ASSERT_EQUAL_CHAR(INIT, spy.Orders.front());
  TEST_ASSERT_EQUAL_INT(1, Count(spy.Orders, INIT));
}

// @req TECH-MAIN-001
void Expect_cycle_drives_io_through_the_injected_hal_only() {
  // Given
  TestHal.ClearOrders();
  CycleSpyHal spy;

  // When
  runCycle(&spy);

  // Then
  TEST_ASSERT_TRUE(spy.Orders.size() > 3);
  TEST_ASSERT_EQUAL_size_t(0, TestHal.Orders.size());
}

#if !defined(SLEEP_TIME_MS)
// TestHal_::HibernateMs really sleeps SLEEP_TIME_MS: run in the other envs.
// @req TECH-MAIN-001
void Expect_cycle_on_TestHal_records_orders_on_TestHal() {
  // Given
  SetNominalReadings(TestHal);
  TestHal.ClearOrders();

  // When
  runCycle(&TestHal);

  // Then
  TEST_ASSERT_TRUE(TestHal.Orders.size() > 0);
  TEST_ASSERT_FALSE(TestHal.SensorIsPowered);
  TEST_ASSERT_FALSE(TestHal.IsLedOn);
}
#endif

// @req TECH-MAIN-001
// @req CONF-BUILD-001 (native_cycle_x10: no protocol, no environment frame)
// @req CONF-BUILD-002 (no temperature sensor: no environment frame)
// @req CONF-BUILD-016 (native_cycle_ds18b20: failed read + offset, no frame)
// @req FUNC-MAIN-001 (environment frame sent twice)
void Expect_cycle_sends_one_frame_per_enabled_output_of_the_variant() {
  // Given
  CycleSpyHal spy;

  // When
  runCycle(&spy);

  // Then
  TEST_ASSERT_EQUAL_INT(ExpectedFrameCount(), CountTransmissions(spy.Orders));
}

// @req TECH-MAIN-001
// @req CONF-BUILD-002 (BMx280: temperature + pressure; humidity from a
// BME280, 0 % on a BMP280)
// @req FUNC-SENSOR-001 (native_cycle_oregon / _lacrosse: BMP280 full frame)
// @req FUNC-BATTERY-002 (battery meter = PA1 voltage x divider ratio)
// @req CONF-BUILD-012 (native_cycle_oregon_divider: BATTERY_DIVIDER=2)
// @req CONF-BUILD-013 (OREGON_NO_PRESSURE: THGR228N temperature+humidity)
// @req CONF-BUILD-016 (TEMPERATURE_OFFSET: +1.3 Oregon divider, -0.5
// Lacrosse, 0 elsewhere; humidity not corrected)
// @req FUNC-MAIN-001 (environment frame sent twice)
// @req FUNC-X10-006 (battery meter: BCD mV at BATTERY_VOLTAGE_X10_ID)
// @req FUNC-X10-007 (analog meter: BCD mV at ANALOG1_X10_ID)
// @req FUNC-ANALOG-001 (PA0 reading converted to mV against VCC)
// @req CONF-BUILD-005 (VCC from INTERNAL_1v1)
// @req CONF-BUILD-008 (battery meter address)
// @req CONF-BUILD-009 (analog meter only with ANALOG1_X10_ID)
// @req CONF-BUILD-010 (native_cycle_oregon_vcc: battery = VCC)
// @req PLAT-POWER-004 (every frame: LED on, frame, LED off, 30 ms)
void Expect_cycle_hal_sequence_unchanged_from_former_main_loop() {
  // Given
  CycleSpyHal spy;
  std::vector<unsigned char> expected = ReferenceCycleOrders();

  // When
  runCycle(&spy);

  // Then
  TEST_ASSERT_EQUAL_size_t_MESSAGE(expected.size(), spy.Orders.size(),
                                   "Cycle sequence differs in length");
  TEST_ASSERT_EQUAL_CHAR_ARRAY(expected.data(), spy.Orders.data(),
                               expected.size());
}

#if defined(EXPECT_ENVIRONMENT_FRAME)
// @req FUNC-MAIN-001
void Expect_environment_frame_sent_twice_with_a_silence_one_frame_long() {
  // Given
  CycleSpyHal spy;
  std::vector<unsigned char> frame = EnvironmentFrameOrders();

  // When
  runCycle(&spy);

  // Then
  const std::vector<unsigned char> &o = spy.Orders;
  auto first = std::search(o.begin(), o.end(), frame.begin(), frame.end());
  TEST_ASSERT_TRUE_MESSAGE(first != o.end(), "No environment frame");
  auto gapStart = first + frame.size();
  auto second = std::search(gapStart, o.end(), frame.begin(), frame.end());
  TEST_ASSERT_TRUE_MESSAGE(second != o.end(), "Only one environment frame");
  unsigned long gapUs = 0;
  for (auto it = gapStart; it != second; ++it) {
    TEST_ASSERT_NOT_EQUAL_MESSAGE('H', *it, "Radio high between the copies");
    gapUs += TokenDurationUs(*it);
  }
  TEST_ASSERT_TRUE_MESSAGE(gapUs >= ENVIRONMENT_MIN_GAP_US,
                           "Silence shorter than one frame");
}
#endif

// @req CONF-BUILD-002
void Expect_i2c_derived_when_an_i2c_sensor_is_selected() {
  // Given
#if defined(USE_BMP280) || defined(USE_BME280) || defined(USE_BH1750)
  bool needsI2c = true;
#else
  bool needsI2c = false;
#endif

  // When (USE_I2C is derived by config.h, included above)
#if defined(USE_I2C)
  bool hasI2c = true;
#else
  bool hasI2c = false;
#endif

  // Then
  TEST_ASSERT_TRUE(!needsI2c || hasI2c);
}

// @req FUNC-BATTERY-003
void Expect_low_battery_cycle_sends_only_the_environment_frame_with_its_flag() {
  // Given: VCC ~1.1 V and no battery reading, below LOW_BATTERY_VOLTAGE on
  // every variant (battery = VCC or divided PA1 reading)
  CycleSpyHal spy;
  spy.rawInternal11ref = 1023;
  spy.rawBattery = 0;

  // When
  runCycle(&spy);

  // Then: no X10 meter frame, no luminosity frame, only the environment
  // frame (with the battery-low flag on Oregon; Lacrosse has none)
#if defined(EXPECT_ENVIRONMENT_FRAME)
  TEST_ASSERT_EQUAL_INT(ENVIRONMENT_FRAMES, CountTransmissions(spy.Orders));
  std::vector<unsigned char> frame = EnvironmentFrameOrders(true);
  TEST_ASSERT_TRUE(std::search(spy.Orders.begin(), spy.Orders.end(),
                               frame.begin(), frame.end()) != spy.Orders.end());
#if defined(USE_OREGON)
  TEST_ASSERT_FALSE(frame == EnvironmentFrameOrders(false));
#endif
#else
  TEST_ASSERT_EQUAL_INT(0, CountTransmissions(spy.Orders));
#endif
}

#if defined(BMX280_FITTED)
// Delay30ms calls between sensor power-on and the first transmission (or the
// power-off when nothing is sent): the BMx280 identification waits.
static int WaitsBeforeFirstFrame(const std::vector<unsigned char> &orders) {
  auto on = std::find(orders.begin(), orders.end(), POWER_ON);
  auto end = std::find(on, orders.end(), LED_ON);
  if (end == orders.end()) {
    end = std::find(on, orders.end(), POWER_OFF);
  }
  return (int)std::count(on, end, DELAY_30MS);
}

// Failing Begin() calls before identification, each followed by a 30 ms wait:
// attempts at 0, 30, 60, 90 ms all fall within the 120 ms bound.
static const int MAX_FAILURES_WITHIN_100MS = 3;
// 120 ms of Delay30ms (FUNC-SENSOR-004 bound).
static const int MAX_IDENTIFICATION_WAITS = 4;

// @req FUNC-SENSOR-004
void Expect_sensor_identified_on_first_attempt_sends_the_environment_frame() {
  // Given
  BMx280::NativeFailuresBeforeId = 0;
  CycleSpyHal spy;
  std::vector<unsigned char> expected = ReferenceCycleOrders();

  // When
  runCycle(&spy);

  // Then: same cycle as before FUNC-SENSOR-004, offset value included
  TEST_ASSERT_EQUAL_size_t(expected.size(), spy.Orders.size());
  TEST_ASSERT_EQUAL_CHAR_ARRAY(expected.data(), spy.Orders.data(),
                               expected.size());
}

// @req FUNC-SENSOR-004
void Expect_sensor_identified_after_retries_within_100ms_sends_the_frame() {
  // Given
  BMx280::NativeFailuresBeforeId = MAX_FAILURES_WITHIN_100MS;
  CycleSpyHal spy;
  std::vector<unsigned char> frame = EnvironmentFrameOrders();

  // When
  runCycle(&spy);

  // Then
  TEST_ASSERT_EQUAL_INT_MESSAGE(0, BMx280::NativeFailuresBeforeId,
                                "Begin() not retried until identified");
  TEST_ASSERT_TRUE_MESSAGE(
      WaitsBeforeFirstFrame(spy.Orders) >= MAX_FAILURES_WITHIN_100MS,
      "No 30 ms wait between attempts");
  TEST_ASSERT_TRUE_MESSAGE(
      WaitsBeforeFirstFrame(spy.Orders) <= MAX_IDENTIFICATION_WAITS + 1,
      "Waited more than 120 ms (plus the settle delay)");
  TEST_ASSERT_EQUAL_INT(ExpectedFrameCount(), CountTransmissions(spy.Orders));
#if defined(EXPECT_ENVIRONMENT_FRAME)
  TEST_ASSERT_TRUE_MESSAGE(
      std::search(spy.Orders.begin(), spy.Orders.end(), frame.begin(),
                  frame.end()) != spy.Orders.end(),
      "No environment frame with the offset value");
#endif
}

// @req FUNC-SENSOR-004
// @req CONF-BUILD-016 (the offset never turns a missing reading into a value)
void Expect_sensor_never_identified_sends_no_environment_frame_but_x10() {
  // Given
  BMx280::NativeFailuresBeforeId = -1;
  CycleSpyHal spy;
  std::vector<unsigned char> battery = BatteryFrameOrders();

  // When
  runCycle(&spy);

  // Then
  int waits = WaitsBeforeFirstFrame(spy.Orders);
  TEST_ASSERT_TRUE_MESSAGE(waits >= 1, "Begin() not retried");
  TEST_ASSERT_TRUE_MESSAGE(waits <= MAX_IDENTIFICATION_WAITS,
                           "Retries exceed 120 ms");
  int environmentFrames = 0;
#if defined(EXPECT_ENVIRONMENT_FRAME)
  environmentFrames = ENVIRONMENT_FRAMES;
#endif
  TEST_ASSERT_EQUAL_INT(ExpectedFrameCount() - environmentFrames,
                        CountTransmissions(spy.Orders));
  TEST_ASSERT_TRUE_MESSAGE(Contains(spy.Orders, battery),
                           "No X10 battery frame");
  TEST_ASSERT_EQUAL_CHAR(HIBERNATE, spy.Orders.back());
}
#endif

#if defined(ENVIRONMENT_PROTOCOL) && defined(BMX280_FITTED)
// BMx280 reading and the humidity the frame carries: the chip's on a BME280,
// 0 % on a BMP280 whatever the stub returns (the chip has no humidity).
struct Bmx280ReadingCase {
  const char *id;
  float temperature;  // °C, before TEMPERATURE_OFFSET
  float pressurePa;
  float humidity;
  float humiditySent;
};

static const Bmx280ReadingCase bmx280ReadingCases[] = {
#if defined(USE_BME280)
    {"bme280-21.3C-1013.4hPa-55pct", 21.3f, 101340, 55, 55},
    {"bme280-1013.6hPa-not-truncated", 21.3f, 101360, 55, 55},
#else
    {"bmp280-21.3C-1013.4hPa-sends-0pct", 21.3f, 101340, 55, 0},
    {"bmp280-1013.6hPa-not-truncated", 21.3f, 101360, 55, 0},
#endif
};

// @req FUNC-SENSOR-001
void Expect_bmx280_frame_carries_temperature_pressure_and_humidity() {
#if defined(USE_DS18B20)
  // the DS18B20 gives the temperature: covered by check_sensor_selection.sh
  TEST_IGNORE_MESSAGE("DS18B20 + BMx280: temperature source not modelled");
#endif
  for (const Bmx280ReadingCase &c : bmx280ReadingCases) {
    // Given
    BMx280::NativeTemperature = c.temperature;
    BMx280::NativePressure = c.pressurePa;
    BMx280::NativeHumidity = c.humidity;
    CycleSpyHal spy;

    // When
    runCycle(&spy);

    // Then: Lacrosse type 0x4 / Oregon BTHR918 (THGR228N with
    // OREGON_NO_PRESSURE), hPa = Pa / 100 unrounded, the encoder rounds
    std::vector<unsigned char> frame =
        EnvironmentFrameOrders(false, c.temperature + TEMPERATURE_OFFSET,
                               c.humiditySent, c.pressurePa / 100);
    TEST_ASSERT_EQUAL_INT_MESSAGE(ExpectedFrameCount(),
                                  CountTransmissions(spy.Orders), c.id);
    TEST_ASSERT_TRUE_MESSAGE(Contains(spy.Orders, frame), c.id);
  }
}
#endif

#if defined(ENVIRONMENT_PROTOCOL) && \
    (defined(BMX280_FITTED) || defined(USE_DS18B20))
static const float NOT_SENT = NAN;

// Sensor reading (DS18B20: raw 1/16 °C), under the build's TEMPERATURE_OFFSET,
// and the temperature the environment frame carries (NOT_SENT: no environment
// frame).
struct TemperatureRangeCase {
  const char *id;
  double offset;  // rows run only in the env built with this offset
  float reading;
  float sent;
};

static const TemperatureRangeCase temperatureRangeCases[] = {
#if defined(USE_DS18B20)
    // raw 1/16 °C; native_cycle_ds18b20 has TEMPERATURE_OFFSET=1.3
    {"ds-21-sends-22.3", 1.3, 21 * 16, 22.3f},
    {"ds-48-sends-49.3", 1.3, 48 * 16, 49.3f},
    {"ds-49-corrected-50.3-not-sent", 1.3, 49 * 16, NOT_SENT},
    {"ds-85-power-on-value-not-sent", 1.3, 85 * 16, NOT_SENT},
    {"ds-minus-21-sends-minus-19.7", 1.3, -21 * 16, -19.7f},
    {"ds-minus-22-corrected-minus-20.7-not-sent", 1.3, -22 * 16, NOT_SENT},
#else
    {"21.3-sends-21.3", 0, 21.3f, 21.3f},
    {"minus-20.0-bound-sent", 0, -20.0f, -20.0f},
    {"50.0-bound-sent", 0, 50.0f, 50.0f},
    {"minus-20.01-not-sent", 0, -20.01f, NOT_SENT},
    {"50.01-not-sent", 0, 50.01f, NOT_SENT},
    {"185-not-sent", 0, 185.0f, NOT_SENT},
    {"offset+1.3-48.7-sends-50.0", 1.3, 48.7f, 50.0f},
    {"offset+1.3-49.0-corrected-50.3-not-sent", 1.3, 49.0f, NOT_SENT},
    {"offset+1.3-minus-21.3-sends-minus-20.0", 1.3, -21.3f, -20.0f},
    {"offset+1.3-minus-21.31-not-sent", 1.3, -21.31f, NOT_SENT},
    {"offset+1.3-185-not-sent", 1.3, 185.0f, NOT_SENT},
    {"offset-0.5-21.3-sends-20.8", -0.5, 21.3f, 20.8f},
    {"offset-0.5-50.5-sends-50.0", -0.5, 50.5f, 50.0f},
    {"offset-0.5-50.51-not-sent", -0.5, 50.51f, NOT_SENT},
    {"offset-0.5-minus-19.5-sends-minus-20.0", -0.5, -19.5f, -20.0f},
    {"offset-0.5-minus-19.51-not-sent", -0.5, -19.51f, NOT_SENT},
    {"offset-0.5-185-not-sent", -0.5, 185.0f, NOT_SENT},
#endif
};

static void InjectTemperatureReading(float reading) {
#if defined(USE_DS18B20)
  Ds18b20::NativeRaw = (int16_t)reading;
  Ds18b20::NativeReadOk = true;
#else
  BMx280::NativeTemperature = reading;
#endif
}

// Frames other than the environment frame: X10 meters, luminosity.
static int OtherFrameCount() {
#if defined(EXPECT_ENVIRONMENT_FRAME)
  return ExpectedFrameCount() - ENVIRONMENT_FRAMES;
#else
  return ExpectedFrameCount();
#endif
}

// Then part of the temperature tables: X10 meters and luminosity go out as
// usual; the environment frame carries `sent`, or none goes out (NOT_SENT).
static void AssertEnvironmentFrame(const std::vector<unsigned char> &orders,
                                   float sent, const char *id) {
  TEST_ASSERT_TRUE_MESSAGE(Contains(orders, BatteryFrameOrders()), id);
  if (std::isnan(sent)) {
    TEST_ASSERT_EQUAL_INT_MESSAGE(OtherFrameCount(), CountTransmissions(orders),
                                  id);
  } else {
    TEST_ASSERT_EQUAL_INT_MESSAGE(OtherFrameCount() + ENVIRONMENT_FRAMES,
                                  CountTransmissions(orders), id);
    TEST_ASSERT_TRUE_MESSAGE(
        Contains(orders, EnvironmentFrameOrders(false, sent)), id);
  }
}

// @req FUNC-SENSOR-005
void Expect_temperature_outside_minus20_plus50_sends_no_environment_frame() {
#if defined(USE_DS18B20) && (defined(USE_BME280) || defined(USE_BMP280))
  // both sensors set the temperature: the source is not modelled
  // (check_sensor_selection.sh, compile+run only)
  TEST_IGNORE_MESSAGE("DS18B20 + BMx280: temperature source not modelled");
#endif
  int casesRun = 0;
  for (const TemperatureRangeCase &c : temperatureRangeCases) {
    if (c.offset != TEMPERATURE_OFFSET) {
      continue;
    }
    casesRun++;
    // Given
    InjectTemperatureReading(c.reading);
    CycleSpyHal spy;

    // When
    runCycle(&spy);

    // Then
    AssertEnvironmentFrame(spy.Orders, c.sent, c.id);
  }
  TEST_ASSERT_TRUE_MESSAGE(casesRun > 0, "No case for this TEMPERATURE_OFFSET");
}

#if defined(USE_DS18B20)
// Raw reading in 1/16 °C and read status; frame temperature with
// native_cycle_ds18b20's TEMPERATURE_OFFSET=1.3, rounded to the tenth
// (halves away from zero) after the offset.
struct Ds18b20ReadCase {
  const char *id;
  int16_t raw;
  bool readOk;
  float sent;
};

static const Ds18b20ReadCase ds18b20ReadCases[] = {
    {"raw-0-is-0.0-a-reading-sends-1.3", 0, true, 1.3f},
    {"raw-minus-8-minus-0.5-sends-0.8", -8, true, 0.8f},
    {"raw-46-2.875-corrected-4.175-sends-4.2", 46, true, 4.2f},
    {"raw-401-25.0625-sends-26.4", 401, true, 26.4f},
    {"raw-minus-163-minus-10.1875-sends-minus-8.9", -163, true, -8.9f},
    {"raw-minus-68-corrected-minus-2.95-sends-minus-3.0", -68, true, -3.0f},
    {"read-failed-raw-0-not-sent", 0, false, NOT_SENT},
    {"read-failed-value-ignored-not-sent", 46, false, NOT_SENT},
};

// @req FUNC-SENSOR-002
void Expect_ds18b20_read_at_1_16_and_failed_read_sends_no_frame() {
#if defined(USE_BME280) || defined(USE_BMP280)
  // check_sensor_selection.sh, compile+run only
  TEST_IGNORE_MESSAGE("DS18B20 + BMx280: temperature source not modelled");
#endif
  for (const Ds18b20ReadCase &c : ds18b20ReadCases) {
    // Given
    Ds18b20::NativeRaw = c.raw;
    Ds18b20::NativeReadOk = c.readOk;
    CycleSpyHal spy;

    // When
    runCycle(&spy);

    // Then
    AssertEnvironmentFrame(spy.Orders, c.sent, c.id);
  }
}
#endif
#endif

#if defined(SLEEP_CORRECTED)
/*
 * runCycle keeps the rounding carry and the last valid temperature from one
 * cycle, and one test, to the next. Only the test of the cycles before the
 * first valid temperature depends on the order: main() runs it first. The
 * others accept any carry (at most half a step): each sleep is within 1 step
 * of the exact value, and so is the sum of many.
 */

// Makes the next cycles read `celsius` after TEMPERATURE_OFFSET; returns the
// value really given (the DS18B20 reads in 1/16 °C).
static float InjectCorrectedTemperature(float celsius) {
#if defined(USE_DS18B20)
  float raw = std::round((celsius - TEMPERATURE_OFFSET) * 16);
  InjectTemperatureReading(raw);
  return raw / 16 + TEMPERATURE_OFFSET;
#else
  BMx280::NativeFailuresBeforeId = 0;
  InjectTemperatureReading(celsius - TEMPERATURE_OFFSET);
  return celsius;
#endif
}

static void InjectMissingSensor() {
#if defined(USE_DS18B20)
  Ds18b20::NativeReadOk = false;
#else
  BMx280::NativeFailuresBeforeId = -1;
#endif
}

// Sensor fault (FUNC-SENSOR-005): read, but out of range once corrected.
static void InjectOutOfRangeTemperature() {
  InjectCorrectedTemperature(50.3f);
}

struct NoTemperatureCase {
  const char *id;
  void (*inject)();
};

static const NoTemperatureCase noTemperatureCases[] = {
    {"sensor-missing", InjectMissingSensor},
    {"temperature-out-of-range", InjectOutOfRangeTemperature},
};

// Real length in 16 ms steps of the sleep one cycle asks for (8 s = 512).
static uint32_t SleepStepsOfOneCycle() {
  CycleSpyHal spy;
  runCycle(&spy);
  uint16_t counts[WATCHDOG_STEP_COUNT];
  SplitWatchdogSleep(spy.hibernateMs, counts);
  uint32_t steps = 0;
  for (int i = 0; i < WATCHDOG_STEP_COUNT; i++) {
    steps += (uint32_t)counts[i] * (512 >> i);
  }
  return steps;
}

// Runs 200 cycles and checks their sleeps against the exact correction.
static void AssertSleepsCorrectedFor(float celsius, const char *id) {
  const int cycles = 200;
  const double exact =
      2580 * (1 - SLEEP_DRIFT_PPM * 1e-6 *
                      (celsius - (double)SLEEP_REFERENCE_TEMPERATURE));
  double total = 0;
  for (int i = 0; i < cycles; i++) {
    uint32_t steps = SleepStepsOfOneCycle();
    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(1.01f, (float)exact, (float)steps, id);
    total += steps;
  }
  TEST_ASSERT_TRUE_MESSAGE(std::fabs(total - cycles * exact) < 1.01, id);
}

// Must run before any other test: needs a runCycle without temperature yet.
// @req CONF-BUILD-018
void Expect_sleep_not_corrected_before_the_first_valid_temperature() {
  for (const NoTemperatureCase &c : noTemperatureCases) {
    // Given
    c.inject();
    CycleSpyHal spy;

    // When
    runCycle(&spy);

    // Then
    TEST_ASSERT_EQUAL_UINT32_MESSAGE(SLEEP_TIME_MS, spy.hibernateMs, c.id);
  }
}

struct SleepTemperatureCase {
  const char *id;
  float celsius;  // after TEMPERATURE_OFFSET
};

// Far apart in a row, so a correction late by one cycle fails.
static const SleepTemperatureCase sleepTemperatureCases[] = {
    {"17.7C-2584-steps", 17.7f},
    {"22.7C-2577.3-steps", 22.7f},
    {"0C-2607.7-steps", 0.0f},
    {"20.7C-reference-2580-steps", 20.7f},
};

// @req CONF-BUILD-018
void Expect_sleep_follows_the_temperature_measured_in_the_same_cycle() {
  for (const SleepTemperatureCase &c : sleepTemperatureCases) {
    // Given
    float celsius = InjectCorrectedTemperature(c.celsius);

    // When / Then
    AssertSleepsCorrectedFor(celsius, c.id);
  }
}

// @req CONF-BUILD-018
void Expect_cycle_without_temperature_sleeps_for_the_last_valid_one() {
  for (const NoTemperatureCase &c : noTemperatureCases) {
    // Given: 10 °C then 30 °C measured, then no valid temperature
    InjectCorrectedTemperature(10.0f);
    SleepStepsOfOneCycle();
    float last = InjectCorrectedTemperature(30.0f);
    SleepStepsOfOneCycle();
    c.inject();

    // When / Then
    AssertSleepsCorrectedFor(last, c.id);
  }
}
#endif

void setUp() {
#if defined(BMX280_FITTED)
  BMx280::NativeFailuresBeforeId = 0;  // stub identifies itself by default
  BMx280::NativeTemperature = 0;
  BMx280::NativePressure = 0;
  BMx280::NativeHumidity = 0;
#endif
#if defined(USE_DS18B20)
  Ds18b20::NativeRaw = 0;
  Ds18b20::NativeReadOk = false;  // read fails by default
#endif
}
void tearDown() {}

int main(int, char **) {
  UNITY_BEGIN();
#if defined(SLEEP_CORRECTED)
  // first: runCycle keeps the last valid temperature across tests
  RUN_TEST(Expect_sleep_not_corrected_before_the_first_valid_temperature);
  RUN_TEST(Expect_sleep_follows_the_temperature_measured_in_the_same_cycle);
  RUN_TEST(Expect_cycle_without_temperature_sleeps_for_the_last_valid_one);
#endif
  RUN_TEST(
      Expect_cycle_powers_sensors_first_then_powers_off_and_hibernates_last);
  RUN_TEST(
      Expect_cycle_sleeps_SLEEP_TIME_MS_when_set_else_SLEEP_TIME_IN_SECONDS);
  RUN_TEST(Expect_cycle_initialises_hal_once_before_any_other_hal_call);
  RUN_TEST(Expect_cycle_drives_io_through_the_injected_hal_only);
#if !defined(SLEEP_TIME_MS)
  RUN_TEST(Expect_cycle_on_TestHal_records_orders_on_TestHal);
#endif
  RUN_TEST(Expect_cycle_sends_one_frame_per_enabled_output_of_the_variant);
  RUN_TEST(Expect_cycle_hal_sequence_unchanged_from_former_main_loop);
#if defined(EXPECT_ENVIRONMENT_FRAME)
  RUN_TEST(Expect_environment_frame_sent_twice_with_a_silence_one_frame_long);
#endif
  RUN_TEST(Expect_i2c_derived_when_an_i2c_sensor_is_selected);
  RUN_TEST(
      Expect_low_battery_cycle_sends_only_the_environment_frame_with_its_flag);
#if defined(BMX280_FITTED)
  RUN_TEST(
      Expect_sensor_identified_on_first_attempt_sends_the_environment_frame);
  RUN_TEST(Expect_sensor_identified_after_retries_within_100ms_sends_the_frame);
  RUN_TEST(Expect_sensor_never_identified_sends_no_environment_frame_but_x10);
#endif
#if defined(ENVIRONMENT_PROTOCOL) && defined(BMX280_FITTED)
  RUN_TEST(Expect_bmx280_frame_carries_temperature_pressure_and_humidity);
#endif
#if defined(ENVIRONMENT_PROTOCOL) && \
    (defined(BMX280_FITTED) || defined(USE_DS18B20))
  RUN_TEST(
      Expect_temperature_outside_minus20_plus50_sends_no_environment_frame);
#if defined(USE_DS18B20)
  RUN_TEST(Expect_ds18b20_read_at_1_16_and_failed_read_sends_no_frame);
#endif
#endif
  return UNITY_END();
}

#endif
