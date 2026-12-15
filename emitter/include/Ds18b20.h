#pragma once
#include <Hal.h>

#if defined(AVR)
#include <avr/io.h>
#include <ds18b20.h>
#endif

class Ds18b20 {
#if defined(AVR)
 public:
  Ds18b20(Hal *hal) : _hal(hal) {}
  void Begin() {}
  void Convert() {
    ds18b20convert(&PORTA, &DDRA, &PINA, (1 << 3), nullptr);
    _hal->Delay1s();
  }
  // Reading in 1/16 °C; meaningful only when ReadOk().
  int16_t Read() {
    int16_t raw = 0;
    _readOk = ds18b20read(&PORTA, &DDRA, &PINA, (1 << 3), nullptr, &raw) ==
              DS18B20_ERROR_OK;  // COMM, CRC, PULL: no reading
    return raw;
  }
  bool ReadOk() const { return _readOk; }

 private:
  bool _readOk = false;
#else
 public:
  Ds18b20(Hal *hal) : _hal(hal) {}
  void Begin() {}
  // Test hooks: reading in 1/16 °C and its read status, kept apart so that
  // raw 0 (0.0 °C) is a valid reading.
  static inline int16_t NativeRaw = 0;
  static inline bool NativeReadOk = false;
  void Convert() {}
  int16_t Read() { return NativeRaw; }
  bool ReadOk() const { return NativeReadOk; }
#endif

 private:
  Hal *_hal;
};
