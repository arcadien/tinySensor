#pragma once

#if defined(AVR)
#include <SparkFunBME280.h>
#endif
class BMx280 {
#if defined(AVR)
  BME280 _bmX280;

 public:
  BMx280() { _bmX280.setI2CAddress(0x76); }

  // true when the chip ID reads 0x58 (BMP280) or 0x60 (BME280).
  // noinline: LTO otherwise unrolls the retry loop around it (~180 B flash).
  __attribute__((noinline)) bool Begin() { return _bmX280.beginI2C(); }

  float GetTemperature() { return _bmX280.readTempC(); }
  float GetPressure() { return _bmX280.readFloatPressure(); }
  float GetHumidity() { return _bmX280.readFloatHumidity(); }
  bool IsMeasuring() { return _bmX280.isMeasuring(); }
  void Shutdown() { return _bmX280.setMode(MODE_SLEEP); }

#else
 public:
  // Test hook: failing Begin() calls left before one succeeds; < 0 = never.
  static inline int NativeFailuresBeforeId = 0;
  // Test hook: temperature reading in °C.
  static inline float NativeTemperature = 0;
  // Test hooks: pressure in Pa, humidity in %.
  static inline float NativePressure = 0;
  static inline float NativeHumidity = 0;
  bool Begin() {
    if (NativeFailuresBeforeId == 0)
      return true;
    if (NativeFailuresBeforeId > 0)
      NativeFailuresBeforeId--;
    return false;
  }
  float GetTemperature() { return NativeTemperature; }
  float GetPressure() { return NativePressure; }
  float GetHumidity() { return NativeHumidity; }
  void Shutdown() {}
#endif
};