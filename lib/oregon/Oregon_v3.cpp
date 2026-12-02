#include <Hal.h>
#include <Oregon_v3.h>
#include <bitOps.h>
#include <string.h>

// v3, two nibbles with unknown format
// see "Message Layout" section
#define POSTAMBLE_VALUE 0x0
#define PREAMBLE_BYTE1 0xFF
#define PREAMBLE_BYTE2 0xFF
#define PREAMBLE_BYTE3 0xFF

// BTHR918 pressure byte: hPa - 795, as decoded by RFLink (FUNC-OREGON-008)
#define PRESSURE_SCALING_VALUE 795

OregonV3::OregonV3(Hal *hal) : _hal(hal) {
  memset(message, 0, MESSAGE_SIZE_IN_BYTES);
}

const unsigned char *OregonV3::GetMessage() {
  return message;
}

void OregonV3::SetBatteryLow(bool batteryIsLow) {
  if (batteryIsLow) {
    message[4] |= (1 << 2);  // set low status
  } else {
    message[4] &= 0xFB;  // clear low status
  }
}

void OregonV3::SetPressure(uint16_t pressure) {
  messageStatus |= 1 << 2;

  // prediction
  if (pressure < 1000) {
    // rainy
    message[9] = 0x30;
  } else if (pressure < 1010) {
    // cloudy
    message[9] = 0x20;
  } else if (pressure < 1025) {
    // partly cloudy
    message[9] = 0x60;
  } else {
    // Sunny
    message[9] = 0xC0;
  }

  int16_t offset = (int16_t)pressure - PRESSURE_SCALING_VALUE;
  message[8] = offset < 0 ? 0 : offset > 0xFF ? 0xFF : offset;
}

// Manchester halves of one bit: zero = H L L H, one = L H H L
void OregonV3::SendBit(bool one) {
  Half(!one);
  Half(one);
  Half(one);
  Half(!one);
}

void OregonV3::SendBits(const uint8_t *data, uint8_t size) {
  // Keep the variable shift: its per-bit cost (~4 us more each bit at 1 MHz)
  // is part of the timing the RAR502 accepts. A constant-time shift (b >>= 1)
  // was rejected on the bench (2026-12-02), cause unknown.
  for (uint8_t i = 0; i < size; ++i)
    for (uint8_t bit = 0; bit < 8; ++bit) SendBit(BITREAD(data[i], bit));
}

// Equal adjacent halves form one run, emitted as one level call and one delay
// so that each on-air pulse comes from a single delay (FUNC-OREGON-001)
void OregonV3::Half(bool high) {
  if (_runLength != 0 && high == _runHigh) {
    _runLength++;
    return;
  }
  FlushRun();
  _runHigh = high;
  _runLength = 1;
}

void OregonV3::FlushRun() {
  if (_runLength == 0)
    return;
  _runHigh ? _hal->RadioGoHigh() : _hal->RadioGoLow();
  _runLength == 1 ? _hal->Delay512Us() : _hal->Delay1024Us();
  _runLength = 0;
}

int OregonV3::Sum(uint8_t count, const uint8_t *data) {
  int s = 0;
  for (uint8_t i = 0; i < count; ++i) {
    s += (data[i] & 0xF0) >> 4;
    s += (data[i] & 0xF);
  }
  return s;
}

void OregonV3::SendData(const uint8_t *data, uint8_t size) {
  SendBits(data, size);
  FlushRun();
}

void OregonV3::SendZero() {
  SendBit(false);
  FlushRun();
}

void OregonV3::SetChannel(uint8_t channel) {
  if (channel < 1 || channel > 3)
    return;
  message[2] = (message[2] & 0x0F) | (1 << (4 + (channel - 1)));
}

void OregonV3::SetRollingCode(uint8_t rollingCode) {
  message[3] = rollingCode;
}

void OregonV3::SendOne() {
  SendBit(true);
  FlushRun();
}

void OregonV3::SetHumidity(uint8_t humidity) {
  messageStatus |= 1 << 1;
  if (humidity > 99)
    humidity = 99;

  // units share byte 6 with the temperature sign bit
  uint8_t dozens = humidity / 10;
  message[6] = (message[6] & 0x0F) | ((humidity - dozens * 10) << 4);
  message[7] = dozens;
}

void OregonV3::SetTemperature(float temperature) {
  messageStatus |= 1;
  if (temperature > 99.9f)
    temperature = 99.9f;
  if (temperature < -99.9f)
    temperature = -99.9f;
  // Rounded once to tenths so that no digit carries over 9; the sign is the
  // rounded value's (FUNC-OREGON-005, FUNC-OREGON-006)
  int16_t tenths = (int16_t)round(temperature * 10);

  // A reused instance must not keep the previous sign (FUNC-OREGON-015)
  message[6] &= 0xF7;
  if (tenths < 0) {
    message[6] |= 0x08;
    tenths = -tenths;
  }
  uint8_t degrees = tenths / 10;

  message[4] = (message[4] & 0x0F) | ((tenths % 10) << 4);
  message[5] = ((degrees / 10) << 4) | (degrees % 10);
}

// CRC-8 checked by Oregon base stations on THGR228N frames (FUNC-OREGON-016):
// poly 0x07, init 0x42, nibbles 1-5 and 8-15 shifted in MSB first, then 8
// zero bits, no final xor
uint8_t OregonV3::Crc8() const {
  uint16_t s = 0x42;
  for (uint8_t k = 1; k < 18; ++k) {  // 16-17: the 8 zero bits
    if (k == 6) {
      k = 8;
    }
    uint8_t nibble = k < 16 ? (message[k / 2] >> ((k & 1) * 4)) & 0xF : 0;
    for (int8_t j = 3; j >= 0; --j) {
      s = (s << 1) | ((nibble >> j) & 1);
      if (s & 0x100) {
        s ^= 0x07;
      }
    }
  }
  return s & 0xFF;
}

void OregonV3::FinalizeMessage() {
  uint8_t messageLength = 7;
  if ((messageStatus & 0b00000100) == 0b00000100) {
    messageLength += 4;
  } else if ((messageStatus & 0b00000010) == 0b00000010) {
    messageLength += 2;
  } else if ((messageStatus & 0b00000001) == 0b00000001) {
    messageLength++;
  }

  if (messageLength == 8) {
    // THN132N (Temperature)
    message[0] = 0xEA;
    message[1] = 0x4C;
    int s = ((Sum(6, message) + (message[6] & 0xF) - 0xa) & 0xff);
    message[6] = (message[6] & 0x0F) | ((s & 0x0F) << 4);
    message[7] = (s & 0xF0) >> 4;
  }

  if (messageLength == 9) {
    // THGR228N (Temperature + Humidity)
    message[0] = 0x1A;
    message[1] = 0x2D;
    message[8] = ((Sum(8, message) - 0xa) & 0xFF);
    message[9] = Crc8();
    message[10] = 0;
  }

  if (messageLength == 11) {
    // BTHR918 (temp, humidity, pressure)
    message[0] = 0x5A;
    message[1] = 0x5D;
    message[10] = ((Sum(10, message) - 0xa) & 0xFF);
  }
}
void OregonV3::Send() {
  // The specification document says that the SYNC must be sent.
  // With the RFLINK decoder, which is the reference for this library,
  // the SYNC is not needed.

  FinalizeMessage();

  // one contiguous buffer: no extra call overhead inside a pulse
  uint8_t frame[3 + MESSAGE_SIZE_IN_BYTES + 1] = {
      PREAMBLE_BYTE1, PREAMBLE_BYTE2, PREAMBLE_BYTE3};
  memcpy(frame + 3, message, MESSAGE_SIZE_IN_BYTES);
  frame[3 + MESSAGE_SIZE_IN_BYTES] = POSTAMBLE_VALUE;
  // THGR228N (FUNC-OREGON-004): 2 preamble bytes, bytes 0-9, ends after CRC
  uint8_t thgr228n = message[0] == 0x1A;
  SendBits(frame + thgr228n, sizeof frame - 3 * thgr228n);
  // flush the last run through Half() so it gets the same overhead as others
  Half(!_runHigh);
  _runLength = 0;
  _hal->RadioGoLow();
}
