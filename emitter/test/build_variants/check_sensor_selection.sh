#!/usr/bin/env bash
# @req CONF-BUILD-002
# @req CONF-BUILD-013 (OREGON_NO_PRESSURE on a BMP280 build fails to compile)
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
# CONF-BUILD-013. Production side must provide (not created here), in
# include/config.h, an #error naming CONF-BUILD-013 when OREGON_NO_PRESSURE is
# set with USE_BMP280 and without USE_BME280.
#
# Usage: test/build_variants/check_sensor_selection.sh   (PIO=/path/to/pio to override)
set -u

PIO=${PIO:-pio}
cd "$(dirname "$0")/../.."
FAILED=0
LIGHT_FLAGS="-DUSE_BH1750 -DLACROSSE_ID=LacrosseWS7000::Address::TWO"

# $1: case label, $2: native_cycle env, $3: extra build flags
check_rejected() {
  # Given: a native_cycle env with a forbidden flag combination
  local build_dir
  build_dir=$(mktemp -d)

  # When: building (not running) the test_main_cycle suite
  local output status
  output=$(PLATFORMIO_BUILD_DIR="$build_dir" PLATFORMIO_BUILD_FLAGS="$3" \
    "$PIO" test -e "$2" -f test_main_cycle --without-testing 2>&1)
  status=$?
  rm -rf "$build_dir"

  # Then: the build fails, on the CONF-BUILD-013 #error
  if [ "$status" -eq 0 ]; then
    echo "FAIL CONF-BUILD-013 ($1): build succeeded"
    FAILED=1
  elif ! grep -q "#error.*CONF-BUILD-013" <<<"$output"; then
    echo "$output"
    echo "FAIL CONF-BUILD-013 ($1): build failed, but not on the CONF-BUILD-013 #error"
    FAILED=1
  else
    echo "PASS CONF-BUILD-013 ($1): rejected at compile time"
  fi
}

# $1: case label, $2: native_cycle env, $3: extra build flags
check_variant() {
  # Given: a native_cycle env with the extra sensor flags
  local build_dir
  build_dir=$(mktemp -d)

  # When: building and running the test_main_cycle suite
  local output status
  output=$(PLATFORMIO_BUILD_DIR="$build_dir" PLATFORMIO_BUILD_FLAGS="$3" \
    "$PIO" test -e "$2" -f test_main_cycle 2>&1)
  status=$?
  rm -rf "$build_dir"

  # Then: the suite builds and passes for this flag combination
  if [ "$status" -ne 0 ]; then
    echo "$output"
    echo "FAIL CONF-BUILD-002 ($1)"
    FAILED=1
  else
    echo "PASS CONF-BUILD-002 ($1)"
  fi
}

check_variant "BME280 takes precedence over BMP280" \
  native_cycle_oregon_vcc "-DUSE_BMP280=1"
check_variant "no temperature sensor: no environment frame" \
  native_cycle_oregon "-UUSE_BMP280"
check_variant "BH1750 without environment protocol" \
  native_cycle_x10 "$LIGHT_FLAGS"
check_variant "BH1750 with Oregon" \
  native_cycle_oregon "$LIGHT_FLAGS"
check_variant "DS18B20 + BME280 builds and runs (source not verified)" \
  native_cycle_oregon_vcc "-DUSE_DS18B20"
# offset 1.3 (redefines the env -0.5; -U would run after every -D): the
# DS18B20 cases of test_main_cycle are written for it
check_variant "DS18B20 only with Lacrosse: temperature-only type 0x0 frame" \
  native_cycle_lacrosse \
  "-UUSE_BMP280 -DUSE_DS18B20 -DTEMPERATURE_OFFSET=1.3"
# CONF-BUILD-013: a BMP280 would send no pressure and a made-up humidity
check_rejected "OREGON_NO_PRESSURE on a BMP280 build" \
  native_cycle_oregon "-DOREGON_NO_PRESSURE"
check_variant "BME280 wins over BMP280: OREGON_NO_PRESSURE allowed" \
  native_cycle_oregon_divider "-DUSE_BMP280=1"
exit "$FAILED"
