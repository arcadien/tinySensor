#pragma once

#include <Hal.h>
#include <math.h>
#include <stdint.h>

/*
 * Emulation of environment sensors using the Oregon v2.1 layout decoded by
 * RFLink Plugins/Plugin_048.c (couin3)
 *
 * References:
 *  - Oregon Scientific RF protocols (v1, v2.1, v3), frame and sensor IDs:
 *    http://wmrx00.sourceforge.net/Arduino/OregonScientific-RF-Protocols.pdf
 *  - rtl_433 decoder:
 *    https://github.com/merbanan/rtl_433/blob/master/src/devices/oregon_scientific.c
 *
 *  - Temperature:                     emulates THN132N    (id 0xEA, 0x4C)
 *  - Temperature, humidity:           emulates THGR228N   (id 0x1A, 0x2D)
 *  - Temperature, humidity, pressure: emulates BTHR918    (id 0x5A, 0x5D)
 *
 * Payload data is stored in the `message` property. Payload is made of
 * 'nibbles' which are 4 bits long; nibble 2i is the low nibble of byte i.
 *
 * byte:      0    1    2    3    4     5      6      7      8      9    10
 * nibbles: [0 1][2 3][4 5][6 7][8 9][10 11][12 13][14 15][16 17][18 19][20 21]
 *
 * bytes 0-1 : device ID, nibble 0 being the sync nibble 0xA
 * byte  2   : channel in the high nibble
 * byte  3   : rolling code
 * byte  4   : flags (bit 2 battery low) | temperature tenths << 4
 * byte  5   : temperature units | tens << 4
 * byte  6   : sign (bit 3) | humidity units << 4
 * byte  7   : humidity tens
 * byte  8   : pressure hPa - 795, clamped 0-255
 * byte  9   : weather prediction
 * checksum  : nibbles 13-14 (THN132N), byte 8 (THGR228N), byte 10 (BTHR918)
 * CRC-8     : byte 9 (THGR228N), byte 10 = 0
 *
 */
class OregonV3 {
 public:
  static const int ORDERS_COUNT_FOR_A_BIT = 6;
  static const uint8_t MESSAGE_SIZE_IN_BYTES = 11;

  // 6 unsigned chars per bit, 24 times "1"
  static const int PREAMBLE_BYTE_LENGTH = 24 * 6;
  static const int POSTAMBLE_BYTE_LENGTH = 2 * 6;

  OregonV3(Hal *hal);

  static bool BitRead(uint8_t value, uint8_t bit) {
    return (((value) >> (bit)) & 0x01);
  }

  void SetChannel(unsigned char channel);

  void SetRollingCode(unsigned char rollingCode);

  void SetBatteryLow(bool batteryIsLow);

  void SetTemperature(float temperature);

  void SetHumidity(uint8_t humidity);

  /*!
   *
   * Pressure is set using hPa
   *
   * Stored as hPa - 795, clamped to 0-255 (795-1050 hPa).
   */
  void SetPressure(uint16_t pressure);

  /*!
   * Emit message according to available data
   */
  void Send();

  void SendZero();

  void SendOne();

  uint8_t GetMessageStatus() { return messageStatus; }

  void SendData(const uint8_t *data, uint8_t size);

  const unsigned char *GetMessage();

  void FinalizeMessage();

 private:
  uint8_t Crc8() const;
  /*
   * bit 0 : temperature is set
   * bit 1 : humidity is set
   * bit 2 : pressure is set
   */
  uint8_t messageStatus = 0;

  uint8_t message[MESSAGE_SIZE_IN_BYTES];

  Hal *_hal;

  int Sum(uint8_t count, const uint8_t *data);
  void SendBit(bool one);
  void SendBits(const uint8_t *data, uint8_t size);
  void Half(bool high);
  void FlushRun();

  // pending Manchester run: level and length in halves (0 = none)
  bool _runHigh = false;
  uint8_t _runLength = 0;
};