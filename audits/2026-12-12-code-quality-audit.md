# Code quality audit — 2026-12-12

Audited commit: 13fb1348c5673f41490e588dbb64747504d1f5af

**What this repo does:** firmware for an ATtiny84 weather probe (temperature, humidity, pressure, battery) that transmits on 433 MHz in Oregon, Lacrosse and X10, plus a Pro Mini / Pro Micro receiver (`tinyDecoders`). One cycle: wake up, measure, transmit, sleep.

**Assumed load:** a handful of battery-powered outdoor probes and one receiver. "Holding the load" here means running for months untouched: no lock-up, battery life, frames the base accepts.

## Must fix

1. **A probe can freeze forever, with no restart** (`lib/hal/Attiny84aHal.cpp:31-34`, `:162-163`)
   - **What this is:** the watchdog (hardware timer that can restart the chip) is only used as a wake-up timer: interrupt-only mode, re-armed by its own ISR.
   - **Problem:** the I2C library waits without limit for SCL to go high (`TinyI2CMaster.cpp:29,97,131`: `while (!(PIN_USI_CL & ...))`). Case: a bad BME280 contact, a broken pull-up or moisture on the bus holds SCL low; the loop never ends and the watchdog never resets the chip, since the ISR re-arms it. The probe stays silent until the battery is pulled, i.e. the mushroom is opened.
   - **Fix:** watchdog in interrupt + reset mode (`WDE | WDIE`); the ISR re-arms `WDIE` only when a `volatile bool sleeping` flag (set around `sleep_cpu()` in `PowerDown`) is true. An awake cycle lasts less than 8 s, so a lock-up gives a reset within 8 to 16 s. About 5 lines, plus a bench sheet (I2C bus forced to ground, wait for the restart).
   - **If we skip it:** the first I2C glitch removes the probe from HA and the RAR502 until someone steps in.
   - **Status:** fixed, [PLAT-WATCHDOG-001](../requirements/platform.md#plat-watchdog-001), 7b1a3e3 (PR 100); bench sheet not run yet.

## Should fix

2. **Aberrant temperatures are transmitted** (`emitter/src/main.cpp:94-103`, `lib/oregon/Oregon_v3.cpp:136-140`)
   - **What this is:** `Begin()` only checks the chip ID; the reading is then sent as is, only clamped to ±99.9 °C.
   - **Problem:** if the bus drops between `Begin()` and `readTempC()`, the bytes read are 0xFF; the Bosch compensation gives an absurd value, clamped but sent. Base station and HA store it as a real reading.
   - **Fix:** do not transmit a temperature outside -20…+50 °C (user request, 2026-12-11): one range check in `ReadEnvironment` before `SetTemperature`, through `/rbd`.
   - **If we skip it:** false spikes in HA, nonsense on the RAR502.
   - **Status:** fixed, [FUNC-SENSOR-005](../requirements/functional.md#func-sensor-005), 8562a52 and 9a688b9 (PR 100).

3. **The DS18B20 path loses the whole band around 0 °C** (`emitter/include/Ds18b20.h:21-24`, `emitter/src/main.cpp:105-112`)
   - **What this is:** `Read()` returns whole degrees (`temp / 16`), and 0 means "read error".
   - **Problem:** integer division truncates toward zero: any reading from -0.94 °C to +0.94 °C gives 0, treated as an error, so no frame goes out, exactly at freezing. 2.9 °C is sent as 2.0 °C, and the 85 °C power-on value goes through.
   - **Fix:** no physical environment uses `USE_DS18B20` (only `native_cycle_ds18b20`): delete the path. Otherwise `Read()` returns a status and tenths (`temp * 10 / 16`).
   - **If we skip it:** the next DS18B20 board is silent every frosty night.
   - **Status:** fixed, [FUNC-SENSOR-002](../requirements/functional.md#func-sensor-002), f6b6ed5, f6de903 and 2d6d5a0.

4. **BMP280 + Lacrosse sends an invalid frame type** (`lib/LacrosseWS7000/LacrosseWS7000.cpp`, `SendType`)
   - **What this is:** the frame type comes from the fields present: 1 (T), 3 (T+H), 7 (T+H+P), 8 (light).
   - **Problem:** a BMP280 gives temperature + pressure without humidity, `availableData = 5`: no match, the frame goes out as type 0xF and receivers drop it.
   - **Fix:** no physical environment uses `USE_BMP280`: delete the option (and its build variant in `check_sensor_selection.sh`), or reject the combination with `#error`.
   - **If we skip it:** the first Lacrosse BMP280 board sends frames nobody reads.
   - **Status:** fixed, [FUNC-SENSOR-001](../requirements/functional.md#func-sensor-001) (BMP280 sends temperature, humidity 0 % and pressure), 4f6a47d and 60045a0.

5. **Unused X10 API, tested for nothing** (`lib/x10/x10rf.cpp:83-250`)
   - **What this is:** the firmware only calls `RFXmeter(id, 0x00, value)`.
   - **Problem:** `RFXsensor`, `x10Security`, `x10SecurityParity` and the 15 other `RFXmeter` packet types (two interval `switch`es that do nothing) only serve `test_x10`. About 140 lines to read and keep.
   - **Fix:** keep `RFXmeter` with type 0x00 only (`setMeterValue` + parity), delete the rest and its tests.
   - **If we skip it:** no bug, but dead code that looks like a feature.
   - **Status:** fixed, [FUNC-X10-001](../requirements/functional.md#func-x10-001) (packet type 0 only; [FUNC-X10-002](../requirements/functional.md#func-x10-002) and [FUNC-X10-004](../requirements/functional.md#func-x10-004) deprecated), a0980dc and 40b5993. Flash: 2 B saved on release targets, the linker already dropped the unused code.

## Nice to have

6. **LED switched twice per X10 frame** (`lib/x10/x10rf.cpp:31-52`, `emitter/src/main.cpp:57-63`): `SendCommand` turns the LED on and off, and `TRANSMIT_WITH_LED` does it again around the call. Remove the two LED lines from `SendCommand`. **Status:** fixed, 44877b7 (PR 100).
7. **Unused parameter** (`lib/hal/Attiny84aHal.cpp:277`): `AdcRead(Hal &hal, ...)` never uses `hal`. Remove it from the function and its 3 calls. **Status:** fixed, 333a364 (PR 100).

2 smaller points left out: the inner `i` of `SendCommand` shadows the outer loop, and `ComputeVccMv` divides by zero if the ADC reads 0 (does not happen in practice).

**Verdict:** sound, well-tested code. Fix #1 (watchdog never restarts the probe) first: it is the only defect that can take a probe out until someone opens it.

**Lean:** about -200 lines possible (X10 + DS18B20 + BMP280 if deleted), 0 dependencies.

**Not checked:** KiCad/OpenSCAD scripts (`hardware/`, `enclosing/`), receiver formatting and source storage (`PageFormatter`, `SourceTable`, `RflinkFormatter`, `AtmegaReceiverHal`), Lacrosse/X10 decoders. Tests and builds were not run. TinyI2C was read from the pinned copy in `.pio/libdeps`.

## Open: mushroom battery drain

Battery (X10 meter 7) drops about 7 mV/day near 3.96 V (HA history 2026-12-03 → 12-11), an estimated 0.7–1.3 mA against a 25–50 µA budget. The buck-boost power LED is already desoldered and the firmware sleep path is clean (power-down, ADC off, BOD off in sleep). Next: measure the sleep current on B+, check TPS63020 PS/SYNC tied to GND, then isolate the module output.
