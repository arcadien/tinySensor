/*
x10rf.h
Library for sending x10 messages by RF.
Created by Pieter Paul Baron (embedded [at] ppbaron.nl), November 2013.
Released into the public domain.

Library to send x10 messages via a cheap 433Mhz OOK device. No X10 Firecracker
(CMA17A) necessary. Decoding messages is not implemented. This library only
emulates the counter readings of an RFXMeter, a device manufactured by RFXCom
(www.rfxcom.com).
Original library: https://github.com/p2baron/x10rf
rtl_433 decoder:
https://github.com/merbanan/rtl_433/blob/master/src/devices/x10_rf.c

Tested on a TI Stellarpad (LM4F120H5QR) and Energia 0101E0010. This should also
work on Arduino (small modifications) or other TI Launchpad devices.

Rework by Aurelien Labrosse on August 2023. Now uses hardware abstraction layer
from TinySensor project which allow easy port to other platform as well as
testing support.

*/

// ensure this library description is only included once
#ifndef x10rf_h
#define x10rf_h

#include <Hal.h>
#include <stdint.h>

class x10rf {
 public:
  x10rf(Hal *hal, uint8_t rf_repeats);

  /** Sends a counter reading; a value above 0xFFFFFF (3 bytes) is sent as 0 */
  void RFXmeter(uint8_t address, uint32_t value);

  uint8_t *getMessage();

 private:
  void SendX10RfBit(uint8_t databit);
  void SendCommand(uint8_t *data, uint8_t byteCount);

  Hal *_hal;
  uint8_t _rf_repeats;
  uint8_t _message[6];
};
#endif