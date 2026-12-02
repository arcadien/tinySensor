#ifndef __HAL_DEF__
#define __HAL_DEF__

#include <stdint.h>
/*
 * Interface definition for lower level hardware function
 *
 */
class Hal {
 public:
  virtual void LedOn() = 0;
  virtual void LedOff() = 0;

  virtual void Delay400Us() = 0;

  virtual void Delay1s() = 0;
  virtual void Delay30ms() = 0;
  virtual void Delay512Us() = 0;
  virtual void Delay1024Us() = 0;

  virtual void DelayX10PreambleHigh() = 0;  // 8960 µs
  virtual void DelayX10PreambleLow() = 0;   // 4500 µs
  virtual void DelayX10BitShort() = 0;      //  560 µs
  virtual void DelayX10BitLong() = 0;       // 1120 µs
  virtual void DelayX10Gap() = 0;           // 40000 µs

  virtual void Hibernate(uint16_t seconds) = 0;
  // CONF-BUILD-017: sleeps ms, 16 ms resolution over the watchdog timeouts
  virtual void HibernateMs(uint32_t ms) = 0;

  virtual void RadioGoLow() = 0;
  virtual void RadioGoHigh() = 0;

  // Drives the debug UART line to `level` (0 = low, non-zero = high) and
  // holds it for one bit period at 9600 baud. Level change and bit delay
  // are a single call so the per-bit overhead stays constant.
  virtual void SerialWriteBit(uint8_t level) = 0;

  virtual void PowerOnSensors() = 0;
  virtual void PowerOffSensors() = 0;

  uint16_t ComputeVccMv(uint16_t known11refValue) {
    uint16_t rawAnalog11ref = GetRawInternal11Ref();
    float tmp = 1024.f / rawAnalog11ref;
    uint16_t vccMv = (uint16_t)(known11refValue * tmp);
    return vccMv;
  }

  uint16_t ConvertAnalogValueToMv(uint16_t adcReading, uint16_t vccInMv) {
    float ratio = vccInMv / 1024.f;
    return (ratio * adcReading);
  }

  virtual uint16_t GetRawBattery() = 0;
  virtual uint16_t GetRawInternal11Ref() = 0;
  virtual uint16_t GetRawAnalogSensor() = 0;

  virtual void Init() = 0;
};
#endif