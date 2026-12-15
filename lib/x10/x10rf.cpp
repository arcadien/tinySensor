/*
x10rf.cpp
Library for sending x10 messages by RF.
Created by Pieter Paul Baron (embedded [at] ppbaron.nl), November 2013.
Released into the public domain.

Library to send x10 messages via a cheap 433Mhz OOK device. No X10 Firecracker
(CMA17A) necessary. Decoding messages is not implemented. This library only
emulates the counter readings of an RFXMeter, a device manufactured by RFXCom
(www.rfxcom.com).

Tested on a TI Stellaris Launchpad (LM4F120H5QR) and Energia 0101E0010. This
should also work on Arduino (small modifications) or other TI Launchpad devices.

Rework by Aurelien Labrosse on August 2023. Now uses hardware abstraction layer
from TinySensor project which allow easy port to other platform as well as
testing support.

*/

#include "x10rf.h"
#include <bitOps.h>

#define NIBBLE_SUM(b) ((((b) & 0xF0) >> 4) + ((b) & 0xF))

// X10 RF timings are owned by the HAL (Hal::DelayX10*), see
// lib/hal/Attiny84aHal.cpp.

void x10rf::SendCommand(uint8_t *data, uint8_t byteCount) {
  for (int i = 0; i < _rf_repeats; i++) {
    // preamble
    _hal->RadioGoHigh();
    _hal->DelayX10PreambleHigh();
    _hal->RadioGoLow();
    _hal->DelayX10PreambleLow();

    for (int j = 0; j < byteCount; j++) {
      for (int i = 7; i >= 0; i--) {
        SendX10RfBit((BITREAD(data[j], i) == 1));
      }
    }
    SendX10RfBit(1);

    // space between message repeat
    _hal->DelayX10Gap();
  }
  _hal->RadioGoLow();
}

void x10rf::SendX10RfBit(uint8_t databit) {
  _hal->RadioGoHigh();
  _hal->DelayX10BitShort();
  _hal->RadioGoLow();
  _hal->DelayX10BitShort();
  if (databit) {
    _hal->DelayX10BitLong();
  }
}

x10rf::x10rf(Hal *hal, uint8_t rf_repeats) {
  _rf_repeats = rf_repeats;
  _hal = hal;
}

uint8_t *x10rf::getMessage() {
  return _message;
}

void x10rf::RFXmeter(uint8_t address, uint32_t value) {
  if (value > 0xFFFFFF) {
    value = 0;  // only 3 bytes carry the value
  }
  _message[0] = address;
  _message[1] = (~address & 0xF0) | (address & 0x0F);
  _message[2] = (uint8_t)(value >> 8);
  _message[3] = (uint8_t)value;
  _message[4] = (uint8_t)(value >> 16);
  // high nibble 0: packet type "counter reading"; low nibble: parity
  uint8_t parity = ~(NIBBLE_SUM(_message[0]) + NIBBLE_SUM(_message[1]) +
                     NIBBLE_SUM(_message[2]) + NIBBLE_SUM(_message[3]) +
                     NIBBLE_SUM(_message[4]));
  _message[5] = parity & 0x0F;
  SendCommand(_message, 6);
}
