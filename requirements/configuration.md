# Configuration Requirements

<!-- Requirements are added here during Phase 2 of the RBD workflow. -->
<!-- Format: req(ID): title -->
<!-- Configuration requirements state build flags, environments and their effect; the code that reads them belongs in docs/architecture.md. -->

### CONF-BUILD-001
**Title:** Select at most one environment protocol per build

**Status:** validated

**Dependencies:** —

**Description:** A build selects at most one environment protocol, `USE_OREGON` or `USE_LACROSSE`; selecting both fails at compile time. With neither, the sensor sends no environment frame; the X10 meters and the luminosity are still sent.

### CONF-BUILD-002
**Title:** Select temperature and luminosity sensors via build flags

**Status:** validated

**Dependencies:** [FUNC-SENSOR-001](functional.md#func-sensor-001), [FUNC-SENSOR-003](functional.md#func-sensor-003)

**Description:** `USE_BMP280` or `USE_BME280` selects a BMx280 sensor for the temperature and the pressure; `USE_BME280` adds the humidity and wins when both are set. A BMP280 sends a humidity of 0 % ([FUNC-SENSOR-001](functional.md#func-sensor-001)). `USE_DS18B20` selects the DS18B20; combined with a BMx280, the DS18B20 gives the temperature and the BMx280 the pressure and the humidity. With no temperature sensor, no environment frame is sent. `USE_BH1750` adds luminosity reporting, whatever the temperature sensor and the environment protocol. `USE_BMP280`, `USE_BME280` or `USE_BH1750` turns on the I2C bus (`USE_I2C`) when the build does not set it.

### CONF-BUILD-003
**Title:** Set Oregon channel and rolling code per environment

**Status:** validated

**Dependencies:** [CONF-BUILD-001](#conf-build-001)

**Verification:** inspection — each Oregon environment of `emitter/platformio.ini` sets both flags within range

**Description:** An Oregon build sets `OREGON_CHANNEL` to 1, 2 or 3 and `OREGON_RCODE` to a rolling code 0x00–0xFF ([FUNC-OREGON-010](functional.md#func-oregon-010); the old 0xA5 limit came from the former layout that split the code over bytes 2 and 3). Every Oregon frame carries them ([FUNC-OREGON-009](functional.md#func-oregon-009), [FUNC-OREGON-010](functional.md#func-oregon-010)).

### CONF-BUILD-004
**Title:** Set Lacrosse device address per environment

**Status:** validated

**Dependencies:** [CONF-BUILD-001](#conf-build-001), [FUNC-SENSOR-003](functional.md#func-sensor-003)

**Description:** A build with `USE_LACROSSE` or `USE_BH1750` sets `LACROSSE_ID` to a Lacrosse address, whatever the environment protocol. Without it, the build fails at compile time with an error naming [CONF-BUILD-004](#conf-build-004).

### CONF-BUILD-005
**Title:** Supply individually calibrated internal 1.1 V reference per board

**Status:** validated

**Dependencies:** [FUNC-BATTERY-001](functional.md#func-battery-001)

**Description:** Each physical board's environment sets `INTERNAL_1v1` to the measured voltage, in mV, of that chip's internal 1.1 V reference, which varies from chip to chip. The VCC measurement uses it ([FUNC-BATTERY-001](functional.md#func-battery-001)).

### CONF-BUILD-006
**Title:** Configure hibernate duration via SLEEP_TIME_IN_SECONDS

**Status:** validated

**Dependencies:** —

**Description:** `SLEEP_TIME_IN_SECONDS` sets how long, in seconds, the sensor sleeps between two cycles. The default is 32 s.

### CONF-BUILD-007
**Title:** Configure low-battery threshold via LOW_BATTERY_VOLTAGE

**Status:** validated

**Dependencies:** [FUNC-BATTERY-003](functional.md#func-battery-003)

**Verification:** inspection — the default and the per-environment values in `emitter/platformio.ini`

**Description:** `LOW_BATTERY_VOLTAGE` sets the battery voltage, in mV, below which the battery is low ([FUNC-BATTERY-003](functional.md#func-battery-003)). The default is 2000 mV.

### CONF-BUILD-008
**Title:** Assign a unique X10 meter address for battery voltage reporting

**Status:** validated

**Dependencies:** [FUNC-X10-006](functional.md#func-x10-006)

**Description:** `BATTERY_VOLTAGE_X10_ID` sets the X10 meter address of the battery voltage ([FUNC-X10-006](functional.md#func-x10-006)). It is set on every board and is unique among the boards heard by the same receiver.

### CONF-BUILD-009
**Title:** Optionally assign an X10 meter address for auxiliary analog reporting

**Status:** validated

**Dependencies:** [FUNC-X10-007](functional.md#func-x10-007), [FUNC-ANALOG-001](functional.md#func-analog-001)

**Description:** `ANALOG1_X10_ID`, when set, turns on the auxiliary analog measurement on PA0 and sets its X10 meter address ([FUNC-ANALOG-001](functional.md#func-analog-001), [FUNC-X10-007](functional.md#func-x10-007)). Without it, nothing is measured or sent for that input. The address is unique among the boards heard by the same receiver.

### CONF-BUILD-010
**Title:** Signal direct VCC battery measurement via BATTERY_IS_VCC

**Status:** validated

**Dependencies:** [FUNC-BATTERY-002](functional.md#func-battery-002)

**Description:** `BATTERY_IS_VCC` marks a board with no divider on PA1, where the battery powers the chip: it selects the VCC case of [FUNC-BATTERY-002](functional.md#func-battery-002).

### CONF-BUILD-011
**Title:** Document charge-pump sensor rail via USE_CHARGE_PUMP

**Status:** validated

**Dependencies:** —

**Verification:** inspection — no firmware source reads `USE_CHARGE_PUMP`

**Description:** `USE_CHARGE_PUMP` only records that the board's sensor rail is boosted by a charge pump. It changes nothing in the firmware.

### CONF-BUILD-012
**Title:** BATTERY_DIVIDER sets the battery divider ratio on PA1

**Status:** validated

**Dependencies:** [FUNC-BATTERY-002](functional.md#func-battery-002)

**Description:** `BATTERY_DIVIDER` sets the divider ratio of [FUNC-BATTERY-002](functional.md#func-battery-002) on boards with a resistor divider on PA1: 2 for the 1 MΩ / 1 MΩ divider of the v2.2 rework and of v3.0, which closes BACKLOG F1.

### CONF-BUILD-013
**Title:** OREGON_NO_PRESSURE makes a BME280 Oregon sensor send temperature and humidity only

**Status:** validated

**Dependencies:** [CONF-BUILD-001](#conf-build-001), [CONF-BUILD-002](#conf-build-002), [FUNC-OREGON-012](functional.md#func-oregon-012)

**Description:** With `OREGON_NO_PRESSURE`, a BME280 board drops the pressure reading. It sends a THGR228N temperature-and-humidity frame, like the commercial outdoor sensors, instead of a BTHR918 frame. Setting the flag on a build without the Oregon protocol fails at compile time. Setting it on a BMP280 build (`USE_BMP280` without `USE_BME280`) fails at compile time: that board would send no pressure and a made-up humidity.

### CONF-BUILD-014
**Title:** `mushroom` environment builds the 18650-powered BME280 Oregon sensor in the mushroom enclosure

**Status:** validated

**Dependencies:** [CONF-BUILD-003](#conf-build-003), [CONF-BUILD-005](#conf-build-005), [CONF-BUILD-007](#conf-build-007), [CONF-BUILD-008](#conf-build-008), [CONF-BUILD-012](#conf-build-012), [CONF-BUILD-013](#conf-build-013), [CONF-BUILD-016](#conf-build-016), [CONF-BUILD-017](#conf-build-017), [CONF-BUILD-018](#conf-build-018)

**Verification:** build — `pio run -d emitter -e mushroom`

**Description:** The `mushroom` board is a cut-down v2.2 with a BME280. Its 18650 is charged by a TP4056, and a 3.3 V buck-boost supplies VCC, so VCC is not the battery voltage and PA1 reads half of it. It sends Oregon temperature and humidity without pressure on channel 3 with rolling code 0x3C. The mushroom unit sends a measurement every 43.0 s (42.9–43.1 s measured at room temperature), the period of a THGN132N on channel 3. Reason: the RAR502 base station tracks each channel on that period and loses an emitter that drifts by about 2 s. Its sleep is corrected for temperature ([CONF-BUILD-018](#conf-build-018)) with a drift of 518 ppm/°C around 20.7 °C, measured between 16 and 21 °C. The X10 meter 7 reports the battery through a divider of 2. The low-battery threshold is 3000 mV, so the discharge stays tracked down to 3.0 V while the buck-boost keeps VCC steady. The 1.1 V reference is calibrated at 1104 mV (4040 mV measured on J13 against 4026 mV reported). The temperature is corrected by +0.9 °C (`TEMPERATURE_OFFSET=0.9`): side by side with two reference thermometers, the BME280 reads 0.9 °C low, which is within its tolerance. The environment is part of the default build, and the environment docs list it with its battery and threshold.

### CONF-BUILD-015
**Title:** CI runs every emitter native test environment and builds every emitter board environment

**Status:** validated

**Dependencies:** [CONF-BUILD-014](#conf-build-014), [TECH-MAIN-001](technical.md#tech-main-001)

**Verification:** build — the CI workflow against `emitter/platformio.ini`, and its run

**Description:** The CI (`.github/workflows/main.yml`) runs `pio test -d emitter` on `native_debug` and on every `native_cycle_*` environment of `emitter/platformio.ini`: `native_cycle_oregon`, `native_cycle_oregon_vcc`, `native_cycle_oregon_divider`, `native_cycle_lacrosse`, `native_cycle_x10`, `native_cycle_ds18b20` and `native_cycle_sleep_ms`. It builds every environment in `default_envs`: `S_02`, `S_03`, `S_04`, `S_05`, `robot`, `devmodule`, `SOLAR_TEST` and `mushroom`. It publishes each board firmware (`.hex`, `.elf`) as `firmware-<env>`, and the release waits for these builds.

### CONF-BUILD-016
**Title:** TEMPERATURE_OFFSET corrects the measured temperature per board

**Status:** validated

**Dependencies:** [CONF-BUILD-002](#conf-build-002), [FUNC-SENSOR-001](functional.md#func-sensor-001), [FUNC-SENSOR-002](functional.md#func-sensor-002), [FUNC-OREGON-005](functional.md#func-oregon-005), [FUNC-LACROSSE-004](functional.md#func-lacrosse-004)

**Description:** `TEMPERATURE_OFFSET` is a per-board correction in °C, decimal and possibly negative, added to the measured temperature before the environment frame rounds and clamps it. Like `INTERNAL_1v1`, it calibrates a sensor whose error is constant from one reading to the next. It applies to whichever sensor gives the temperature ([CONF-BUILD-002](#conf-build-002)), with Oregon and Lacrosse alike. When it is not set, it is 0. A failed temperature read stays unsent: the offset never creates a temperature. Humidity, pressure, luminosity and the X10 meters are not corrected.

**Examples:** with `TEMPERATURE_OFFSET=1.3`, a BME280 reading of 20.96 °C sends 22.3 °C; a DS18B20 reading of 21 °C sends 22.3 °C; −1.0 °C sends 0.3 °C; 48.0 °C sends 49.3 °C; a failed DS18B20 read sends no environment frame. With `TEMPERATURE_OFFSET=-0.5`, 21.0 °C sends 20.5 °C.

### CONF-BUILD-017
**Title:** Sleep time can be set in nominal watchdog milliseconds

**Status:** validated

**Dependencies:** [CONF-BUILD-006](#conf-build-006)

**Description:** An environment can set the sleep between two cycles with `SLEEP_TIME_MS`, in nominal watchdog milliseconds, resolved to 16 ms; it takes precedence over `SLEEP_TIME_IN_SECONDS`. Reason: the watchdog runs at a board-specific rate, so matching an Oregon channel period needs a bench-calibrated value finer than 8 s. Example: `SLEEP_TIME_MS=40250` sleeps five 8 s periods then one 250 ms period.

### CONF-BUILD-018
**Title:** The sleep time is corrected for the watchdog's temperature drift

**Status:** validated

**Dependencies:** [CONF-BUILD-016](#conf-build-016), [CONF-BUILD-017](#conf-build-017), [FUNC-SENSOR-005](functional.md#func-sensor-005)

**Description:** An environment that sets `SLEEP_TIME_MS` can also set `SLEEP_DRIFT_PPM`, the lengthening of its watchdog period in ppm per °C, and `SLEEP_REFERENCE_TEMPERATURE`, the temperature in °C at which `SLEEP_TIME_MS` was calibrated. Each sleep is then shortened by that drift above the reference and lengthened below it, using the temperature measured in the same cycle, after `TEMPERATURE_OFFSET`. The part of the correction finer than the 16 ms resolution is carried over to the next sleeps, so the mean sleep has no rounding bias. The correction counts the real length of each watchdog step (the 8 s step lasts 512 times the 16 ms step), not its rounded name. When a cycle has no valid temperature, the last valid one is used; before the first one, the sleep is not corrected. Without `SLEEP_DRIFT_PPM`, sleeps are unchanged. Setting it without `SLEEP_TIME_MS` or without `SLEEP_REFERENCE_TEMPERATURE` fails at compile time. Reason: a base station tracks each channel on a fixed period and loses an emitter that drifts by about 2 s in total, which an uncorrected watchdog does within tens of minutes when the temperature moves by a few °C.

**Examples:** with `SLEEP_TIME_MS=40314` (2580 steps of 16 ms), `SLEEP_DRIFT_PPM=518` and `SLEEP_REFERENCE_TEMPERATURE=20.7`: at 20.7 °C, 2580 steps; at 17.7 °C, 2584 steps; at 22.7 °C, 2577 or 2578 steps, 2577.3 on average.

### CONF-DECODE-002
**Title:** CI and pre-commit cover tinyDecoders: lint, native tests and the promini and promicro builds

**Status:** validated

**Dependencies:** [CONF-DECODE-003](#conf-decode-003), [CONF-DECODE-004](#conf-decode-004)

**Verification:** build — the CI workflow and its run

**Description:** The CI (`.github/workflows/main.yml`) lints `tinyDecoders` with the `.rbd/config.yml` linter command (build trees `*/.pio` skipped), runs the `tinyDecoders` native tests, and builds the `promini` and `promicro` environments. It publishes the promicro firmware (`.hex`, `.elf`, production) as `firmware-tinydecoders-promicro` and the promini one as `firmware-tinydecoders-promini`, and the release waits for these builds. The PlatformIO cache follows changes to `tinyDecoders/platformio.ini`. The pre-commit clang-format hook covers `tinyDecoders/src`, `tinyDecoders/lib` and `tinyDecoders/test`.

### CONF-DECODE-003
**Title:** tinyDecoders promicro environment builds the production receiver for the Pro Micro 5 V / 16 MHz (ATmega32U4)

**Status:** validated

**Dependencies:** [FUNC-DECODE-009](functional.md#func-decode-009), [PLAT-DECODE-003](platform.md#plat-decode-003), [PLAT-DECODE-004](platform.md#plat-decode-004), [PLAT-DECODE-005](platform.md#plat-decode-005)

**Verification:** build — `pio run -d tinyDecoders -e promicro`

**Description:** The production tinyDecoders receiver is a standalone viewer on a Pro Micro 5 V / 16 MHz (ATmega32U4), powered and flashed through its micro-USB. Its native USB needs no USB-serial (FTDI) adapter, and its RFLink lines go out on the USB CDC serial port. Its wiring is in [PLAT-DECODE-003](platform.md#plat-decode-003) to 005. The Pro Mini is the alternative build ([CONF-DECODE-004](#conf-decode-004)). `tinyDecoders/platformio.ini` has `[env:promicro]`: `platform = atmelavr`, `board = sparkfun_promicro16`, `framework = arduino`, the default upload (`avr109`, Caterina bootloader over USB) and no `lib_deps`. It builds the same receiver firmware as the Pro Mini; the Arduino core keeps the Pro Micro USB stack running.

### CONF-DECODE-004
**Title:** tinyDecoders promini environment builds the alternative receiver for the Pro Mini 5 V / 16 MHz (ATmega328P)

**Status:** validated

**Dependencies:** [FUNC-DECODE-007](functional.md#func-decode-007), [FUNC-DECODE-009](functional.md#func-decode-009), [PLAT-DECODE-003](platform.md#plat-decode-003), [PLAT-DECODE-004](platform.md#plat-decode-004), [PLAT-DECODE-005](platform.md#plat-decode-005)

**Verification:** build — `pio run -d tinyDecoders -e promini`

**Description:** The alternative tinyDecoders receiver is a standalone viewer on an Arduino Pro Mini 5 V / 16 MHz (ATmega328P), fed USB 5 V on its VCC pin, bypassing the onboard regulator. The production receiver is the Pro Micro ([CONF-DECODE-003](#conf-decode-003)). The Pro Mini has no native USB: flashing it needs a USB-serial adapter on its programming header, and its RFLink lines go out on the debug UART. Its wiring is in [PLAT-DECODE-003](platform.md#plat-decode-003) to 005. `tinyDecoders/platformio.ini` has `[env:promini]`: `platform = atmelavr`, `board = pro16MHzatmega328`, `framework = arduino`, the default upload (`arduino` protocol through the Pro Mini bootloader, over a USB-serial adapter on the programming header), no `lib_deps`, and `build_flags = -DSERIAL_TX_BUFFER_SIZE=128`: the core default of 64 B leaves 63 free bytes, exactly the longest RFLink line plus `\r\n`, and 128 B leaves room for a second line. It builds the same receiver firmware as the Pro Micro ([CONF-DECODE-003](#conf-decode-003)).