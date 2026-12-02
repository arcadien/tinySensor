#pragma once

#ifndef AVR

#include <Hal.h>
#include <chrono>
#include <stdint.h>
#include <thread>
#include <vector>

/**
 * Provides a test-enabled stub of HAL
 *
 *
 */
class TestHal_ : public Hal {
 public:
  mutable std::vector<unsigned char> Orders;
  mutable bool IsLedOn;
  mutable bool SensorIsPowered;
  uint16_t rawBattery;
  uint16_t rawInternal11ref;
  uint16_t rawAnalogSensor;

  TestHal_() {
    rawBattery = 4200;
    rawInternal11ref = 1095;
    rawAnalogSensor = 2442;
  }

  void Delay1s() override {
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
  }

  void Delay30ms() override {
    std::this_thread::sleep_for(std::chrono::milliseconds(30));
  }

  void inline Delay400Us() override { Orders.push_back('A'); }

  void inline Delay1024Us() override { Orders.push_back('P'); }
  void inline Delay512Us() override { Orders.push_back('D'); }

  void inline DelayX10PreambleHigh() override { Orders.push_back('Q'); }
  void inline DelayX10PreambleLow() override { Orders.push_back('R'); }
  void inline DelayX10BitShort() override { Orders.push_back('T'); }
  void inline DelayX10BitLong() override { Orders.push_back('U'); }
  void inline DelayX10Gap() override { Orders.push_back('G'); }

  unsigned char *GetOrders() { return Orders.data(); }
  void ClearOrders() { Orders.clear(); }

  inline void RadioGoHigh() override { Orders.push_back('H'); }
  inline void RadioGoLow() override { Orders.push_back('L'); }

  // 'S' = high bit, 'W' = low bit (each includes one bit period)
  inline void SerialWriteBit(uint8_t level) override {
    Orders.push_back(level ? 'S' : 'W');
  }

  void LedOn() override { IsLedOn = true; }
  void LedOff() override { IsLedOn = false; }

  void PowerOnSensors() override { SensorIsPowered = true; }
  void PowerOffSensors() override { SensorIsPowered = false; }

  uint16_t GetRawBattery() override { return rawBattery; }
  uint16_t GetRawInternal11Ref() override { return rawInternal11ref; }
  uint16_t GetRawAnalogSensor() override { return rawAnalogSensor; }

  void Hibernate(uint16_t seconds) override {
    std::this_thread::sleep_for(std::chrono::seconds(seconds));
  }
  void HibernateMs(uint32_t ms) override {
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
  }

  void Init() override { Orders.push_back('I'); }
};

extern TestHal_ TestHal;

#endif