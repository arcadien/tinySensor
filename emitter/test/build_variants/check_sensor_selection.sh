#!/usr/bin/env bash
# @req CONF-BUILD-002
# @req CONF-BUILD-013 (OREGON_NO_PRESSURE on a BMP280 build fails to compile)
# @req CONF-BUILD-018 (sleep corrected for temperature; SLEEP_DRIFT_PPM without
# SLEEP_TIME_MS or SLEEP_REFERENCE_TEMPERATURE fails to compile)
# Build-variant check: runs the test_main_cycle suite on sensor flag
# combinations no native_cycle_* env covers. The suite derives its expected
# HAL sequence from the same flags, so a passing run means the cycle honours
# the selection.
#
# The DS18B20 + BME280 case is compile+run only: the native Ds18b20 stub read
# fails by default and its tests are ignored, so which sensor provides the
# temperature is NOT verified.
#
# PLATFORMIO_BUILD_FLAGS is appended after the env build_flags, so -U undoes
# an env -D (gcc: last option wins).
#
# CONF-BUILD-013: the rejected case expects the include/config.h #error naming
# CONF-BUILD-013 (OREGON_NO_PRESSURE with USE_BMP280 and without USE_BME280).
#
# Usage: test/build_variants/check_sensor_selection.sh   (PIO=/path/to/pio to override)
set -u

PIO=${PIO:-pio}
cd "$(dirname "$0")/../.."
FAILED=0
LIGHT_FLAGS="-DUSE_BH1750 -DLACROSSE_ID=LacrosseWS7000::Address::TWO"

# $1: requirement ID, $2: case label, $3: native_cycle env, $4: extra build flags
check_rejected() {
  # Given: a native_cycle env with a forbidden flag combination
  local build_dir
  build_dir=$(mktemp -d)

  # When: building (not running) the test_main_cycle suite
  local output status
  output=$(PLATFORMIO_BUILD_DIR="$build_dir" PLATFORMIO_BUILD_FLAGS="$4" \
    "$PIO" test -e "$3" -f test_main_cycle --without-testing 2>&1)
  status=$?
  rm -rf "$build_dir"

  # Then: the build fails, on the #error naming the requirement
  if [ "$status" -eq 0 ]; then
    echo "FAIL $1 ($2): build succeeded"
    FAILED=1
  elif ! grep -q "#error.*$1" <<<"$output"; then
    echo "$output"
    echo "FAIL $1 ($2): build failed, but not on the $1 #error"
    FAILED=1
  else
    echo "PASS $1 ($2): rejected at compile time"
  fi
}

# $1: requirement ID, $2: case label, $3: native_cycle env, $4: extra build flags
check_variant() {
  # Given: a native_cycle env with the extra sensor flags
  local build_dir
  build_dir=$(mktemp -d)

  # When: building and running the test_main_cycle suite
  local output status
  output=$(PLATFORMIO_BUILD_DIR="$build_dir" PLATFORMIO_BUILD_FLAGS="$4" \
    "$PIO" test -e "$3" -f test_main_cycle 2>&1)
  status=$?
  rm -rf "$build_dir"

  # Then: the suite builds and passes for this flag combination
  if [ "$status" -ne 0 ]; then
    echo "$output"
    echo "FAIL $1 ($2)"
    FAILED=1
  else
    echo "PASS $1 ($2)"
  fi
}

check_variant CONF-BUILD-002 "BME280 takes precedence over BMP280" \
  native_cycle_oregon_vcc "-DUSE_BMP280=1"
check_variant CONF-BUILD-002 "no temperature sensor: no environment frame" \
  native_cycle_oregon "-UUSE_BMP280"
check_variant CONF-BUILD-002 "BH1750 without environment protocol" \
  native_cycle_x10 "$LIGHT_FLAGS"
check_variant CONF-BUILD-002 "BH1750 with Oregon" \
  native_cycle_oregon "$LIGHT_FLAGS"
check_variant CONF-BUILD-002 "DS18B20 + BME280 builds and runs (source not verified)" \
  native_cycle_oregon_vcc "-DUSE_DS18B20"
# offset 1.3 (redefines the env -0.5; -U would run after every -D): the
# DS18B20 cases of test_main_cycle are written for it
check_variant CONF-BUILD-002 "DS18B20 only with Lacrosse: temperature-only type 0x0 frame" \
  native_cycle_lacrosse \
  "-UUSE_BMP280 -DUSE_DS18B20 -DTEMPERATURE_OFFSET=1.3"
# CONF-BUILD-013: a BMP280 would send no pressure and a made-up humidity
check_rejected CONF-BUILD-013 "OREGON_NO_PRESSURE on a BMP280 build" \
  native_cycle_oregon "-DOREGON_NO_PRESSURE"
check_variant CONF-BUILD-013 "BME280 wins over BMP280: OREGON_NO_PRESSURE allowed" \
  native_cycle_oregon_divider "-DUSE_BMP280=1"
# CONF-BUILD-018: TEMPERATURE_OFFSET 1.3 checks that the correction uses the
# corrected temperature (the suite has range cases for 1.3)
SLEEP_FLAGS="-DSLEEP_TIME_MS=40314 -DSLEEP_DRIFT_PPM=518 \
-DSLEEP_REFERENCE_TEMPERATURE=20.7 -DTEMPERATURE_OFFSET=1.3"
check_variant CONF-BUILD-018 "sleep corrected for the BME280 temperature" \
  native_cycle_sleep_ms "$SLEEP_FLAGS"
check_variant CONF-BUILD-018 "sleep corrected for the DS18B20 temperature" \
  native_cycle_ds18b20 "$SLEEP_FLAGS"
check_rejected CONF-BUILD-018 "SLEEP_DRIFT_PPM without SLEEP_TIME_MS" \
  native_cycle_oregon "-DSLEEP_DRIFT_PPM=518 -DSLEEP_REFERENCE_TEMPERATURE=20.7"
check_rejected CONF-BUILD-018 \
  "SLEEP_DRIFT_PPM without SLEEP_REFERENCE_TEMPERATURE" \
  native_cycle_sleep_ms "-DSLEEP_DRIFT_PPM=518"
exit "$FAILED"
