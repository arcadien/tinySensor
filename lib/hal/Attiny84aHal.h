#pragma once

#ifndef __AVR_ATtiny84A_HAL__
#define __AVR_ATtiny84A_HAL__
#endif

/*
 * 1-wire interface is on PA3
 * Sensor power is on PA2 (sensor_vcc); the radio is always powered (VCC)
 * LED pin is PB1
 * PWM pin is PA7
 * SDA pin is PA6
 * SCL pin is PA4
 * MISO pin is PA5
 * TX radio pin is PB0
 * BAT sensor pin is PA1
 * analog sensor pin is PA0
 */

#include <Hal.h>
#include <stdint.h>

#if defined(USE_I2C)
#include <TinyI2CMaster.h>
#endif
class Attiny84aHal : public Hal {
 public:
  Attiny84aHal();

  uint16_t GetRawBattery() override;
  uint16_t GetRawInternal11Ref() override;
  uint16_t GetRawAnalogSensor() override;

  void LedOn() override;
  void LedOff() override;

  void RadioGoLow() override;
  void RadioGoHigh() override;
  void SerialWriteBit(uint8_t level) override;

  void Hibernate(uint16_t seconds) override;
  void PowerOnSensors() override;
  void PowerOffSensors() override;

  void Delay1s() override;
  void Delay30ms() override;
  void Delay400Us() override;
  void Delay512Us() override;
  void Delay1024Us() override;

  void DelayX10PreambleHigh() override;
  void DelayX10PreambleLow() override;
  void DelayX10BitShort() override;
  void DelayX10BitLong() override;
  void DelayX10Gap() override;

  void Init(void) override {
#if defined(USE_I2C)
    TinyI2C.init();
#endif
  }

 private:
  // last level written to the radio pin: only a real rising edge is shifted
  bool _radioHigh = false;
  // Oregon rising-edge shift state (FUNC-OREGON-001): any non-Oregon delay
  // resets it, so Lacrosse and X10 edges are never shifted nor trimmed
  enum : uint8_t { OREGON_OFF, OREGON_ON, OREGON_TRIM } _oregon = OREGON_OFF;
};
