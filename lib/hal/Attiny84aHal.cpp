#ifdef AVR
#include <Attiny84aHal.h>
#include <avr/interrupt.h>
#include <avr/io.h>
#include <avr/sleep.h>
#include <avr/wdt.h>
#include <util/delay.h>

#define LED_PIN PB1
#define TX_RADIO_PIN PB0
#define DIGITAL_OUT PA7
#define SENSOR_VCC PA2
#define BAT_SENSOR_PIN PA1
// PNP switch of the off-board 5 V module: hardware/tinysensor/VARIANTE_LM35.md
#define SWITCHED_5V_PIN PB2

ISR(BADISR_vect) {
  while (1) {
    PORTB |= _BV(LED_PIN);
    _delay_ms(100);
    PORTB &= ~_BV(LED_PIN);
    _delay_ms(100);
  }
}

//
// * Interrupt routine called each 8 seconds in the
// * default setup, which is the longest timeout period
// * accepted by the hardware watchdog
//
ISR(WATCHDOG_vect) {
  wdt_reset();
  _WD_CONTROL_REG |= _BV(WDIE);
}

static void UseLessPowerAsPossible() {
  // AVR4013: picoPower Basics
  // unused pins should be set as
  // input + pullup to minimize consumption
  DDRA = 0;
  DDRB = 0;

  // pull-ups only on unused PORTB pins; PORTA bus pins have
  // external pull-ups to SENSOR_VCC (PLAT-POWER-007)
  PORTA = 0;
  PORTB = 0b11111100;

  // Analog comparator power down
  ACSR |= _BV(ACD);

  // no timer1
  PRR |= _BV(PRTIM1);

  // no analog p. 129, 146, 131
  ADCSRA = 0;
  PRR |= _BV(PRADC);

  // better, but not easy to invert for VCC sensing
  // digital buffers; PA5 (MISO) has no pull-up and would float while awake
  DIDR0 |= _BV(ADC5D) | _BV(ADC2D) | _BV(ADC1D);
}

/*
 * Puts MCU to sleep for specified number of seconds
 *
 * As the hardware watchdog is set for timeout after 8s,
 * the value used here will be divided by 8 (and rounded if needed).
 * It is better to use a multiple of 8 as value.
 */
void sleep(uint16_t s) {
  s >>= 3;  // or s/8
  if (s == 0)
    s = 1;

  uint8_t PRR_backup = PRR;
  uint8_t porta_backup = PORTA;
  uint8_t portb_backup = PORTB;
  uint8_t ddra_backup = DDRA;
  uint8_t ddrb_backup = DDRB;

  PRR |= _BV(PRUSI) | _BV(PRTIM0) | _BV(PRTIM1) | _BV(PRADC);

  // all pins as input to avoid power draw, except the sensor rail and the
  // radio data line (radio is always powered): driven low so neither floats
  DDRA = _BV(SENSOR_VCC);
  DDRB = _BV(TX_RADIO_PIN);
  PORTB &= ~_BV(TX_RADIO_PIN);

  // 1-Wire, SCL, SDA pull up to SENSOR_VCC and MISO may reach the sensor SDO:
  // an internal pull-up would back-power the sensors. Power-down clamps inputs.
  PORTA &= ~(_BV(SENSOR_VCC) | _BV(PA3) | _BV(PA4) | _BV(PA5) | _BV(PA6));

  // pullup reset only
  // ( only 4 lasts are available - p. 67)
  PORTB |= 0b00001000;

  while (s > 0) {
    set_sleep_mode(SLEEP_MODE_PWR_DOWN);
    sleep_enable();
    sei();

    // brownout detection off for this sleep (p.36): BODS only holds for
    // 3 cycles, so the timed sequence must directly precede the sleep
    sleep_bod_disable();
    sleep_cpu();
    // here the system is sleeping
    // here the system wakes up
    sleep_disable();
    s--;
  }

  // restore
  PRR = PRR_backup;
  DDRA = ddra_backup;
  DDRB = ddrb_backup;
  PORTA = porta_backup;
  PORTB = portb_backup;
}

Attiny84aHal::Attiny84aHal() {
  UseLessPowerAsPossible();

  // Watchdog setup - 8s sleep time
  _WD_CONTROL_REG |= _BV(WDCE) | _BV(WDE);
  _WD_CONTROL_REG = _BV(WDP3) | _BV(WDP0) | _BV(WDIE);

  // ADC sampling time setup
  ADCSRA = _BV(ADPS0) | _BV(ADPS1) | _BV(ADPS2);

  // set output pins
  DDRB |= _BV(TX_RADIO_PIN);
  DDRB |= _BV(LED_PIN);
  DDRA |= _BV(SENSOR_VCC);
  DDRA |= _BV(DIGITAL_OUT);
#ifdef USE_SWITCHED_5V
  PORTB &= ~_BV(SWITCHED_5V_PIN);
#endif
}

void Attiny84aHal::PowerOnSensors() {
  PORTA |= _BV(SENSOR_VCC);
#ifdef USE_SWITCHED_5V
  DDRB |= _BV(SWITCHED_5V_PIN);
#endif
}

void Attiny84aHal::PowerOffSensors() {
  PORTA &= ~_BV(SENSOR_VCC);
#ifdef USE_SWITCHED_5V
  DDRB &= ~_BV(SWITCHED_5V_PIN);
#endif
}

void inline Attiny84aHal::LedOn() {
  PORTB |= (1 << LED_PIN);
}

void Attiny84aHal::LedOff() {
  PORTB &= ~(1 << LED_PIN);
}

// Oregon THGN132N split (FUNC-OREGON-001): each rising edge is delayed by
// OREGON_RISE_SHIFT_US and the next delay shortened by as much, so high runs
// are shorter, low runs longer, the bit clock unchanged (merged half-bits
// included). Values include call + GPIO overhead, bench calibrated at 1 MHz.
#define OREGON_HALF_US 435
#define OREGON_FULL_US 939
#define OREGON_RISE_SHIFT_US 88

void Attiny84aHal::RadioGoLow() {
  PORTB &= ~(1 << TX_RADIO_PIN);
  _radioHigh = false;
}

void Attiny84aHal::RadioGoHigh() {
  // Oregon rising edge (last delay was an Oregon one): shifted, see above
  if (!_radioHigh && _oregon != OREGON_OFF) {
    _delay_us(OREGON_RISE_SHIFT_US);
    _oregon = OREGON_TRIM;
  }
  PORTB |= (1 << TX_RADIO_PIN);
  _radioHigh = true;
}

// 9600 baud bit period, minus ~25 µs of per-bit call overhead at 1 MHz
#define SERIAL_BIT_PERIOD_US ((1000000L / 9600) - 25)

void Attiny84aHal::SerialWriteBit(uint8_t level) {
  if (level) {
    PORTA |= (1 << DIGITAL_OUT);
  } else {
    PORTA &= ~(1 << DIGITAL_OUT);
  }
  _delay_us(SERIAL_BIT_PERIOD_US);
}

void Attiny84aHal::Delay30ms() {
  _oregon = OREGON_OFF;
  _delay_ms(30);
}
void Attiny84aHal::Delay400Us() {
  _oregon = OREGON_OFF;
  _delay_us(400);
}
void Attiny84aHal::Delay512Us() {
  if (_oregon == OREGON_TRIM)
    _delay_us(OREGON_HALF_US - OREGON_RISE_SHIFT_US);
  else
    _delay_us(OREGON_HALF_US);
  _oregon = OREGON_ON;
}
void Attiny84aHal::Delay1024Us() {
  if (_oregon == OREGON_TRIM)
    _delay_us(OREGON_FULL_US - OREGON_RISE_SHIFT_US);
  else
    _delay_us(OREGON_FULL_US);
  _oregon = OREGON_ON;
}
void Attiny84aHal::Delay1s() {
  _oregon = OREGON_OFF;
  _delay_ms(1000);
}
// X10 RF timings (values inherited from the original x10rf library):
// a frame starts with a ~9 ms carrier burst followed by 4.5 ms of silence;
// each bit is a 560 µs pulse followed by a 560 µs gap (0) or a
// 560 + 1120 µs gap (1); repeated frames are separated by 40 ms.
#define X10_PREAMBLE_HIGH_US 8960
#define X10_PREAMBLE_LOW_US 4500
#define X10_BIT_SHORT_US 560
#define X10_BIT_LONG_US 1120
#define X10_GAP_US 40000

void Attiny84aHal::DelayX10PreambleHigh() {
  _oregon = OREGON_OFF;
  _delay_us(X10_PREAMBLE_HIGH_US);
}
void Attiny84aHal::DelayX10PreambleLow() {
  _oregon = OREGON_OFF;
  _delay_us(X10_PREAMBLE_LOW_US);
}
void Attiny84aHal::DelayX10BitShort() {
  _oregon = OREGON_OFF;
  _delay_us(X10_BIT_SHORT_US);
}
void Attiny84aHal::DelayX10BitLong() {
  _oregon = OREGON_OFF;
  _delay_us(X10_BIT_LONG_US);
}
void Attiny84aHal::DelayX10Gap() {
  _oregon = OREGON_OFF;
  _delay_us(X10_GAP_US);
}

static uint16_t AdcRead(Hal &hal, uint8_t admux) {
  PRR &= ~_BV(PRADC);
  ADCSRA |= _BV(ADEN);
  ADMUX = admux;
  _delay_ms(2);

  static const uint8_t IGNORED_SAMPLES = 2;
  static const uint8_t COUNTED_SAMPLES = 8;
  uint32_t accumulator = 0;
  uint8_t loopSamples = 0;

  for (loopSamples = 0; loopSamples < IGNORED_SAMPLES; loopSamples++) {
    ADCSRA |= _BV(ADSC);
    loop_until_bit_is_clear(ADCSRA, ADSC);
    accumulator += ADC;
  }
  accumulator = 0;
  for (loopSamples = 0; loopSamples < COUNTED_SAMPLES; loopSamples++) {
    ADCSRA |= _BV(ADSC);
    loop_until_bit_is_clear(ADCSRA, ADSC);
    accumulator += ADC;
  }
  ADCSRA &= ~_BV(ADEN);
  PRR |= _BV(PRADC);
  return (uint16_t)(accumulator / COUNTED_SAMPLES);
}

uint16_t Attiny84aHal::GetRawBattery(void) {
  return AdcRead(*this, _BV(MUX0));  // PA1
}

uint16_t Attiny84aHal::GetRawAnalogSensor() {
  return AdcRead(*this, 0x00);  // PA0
}

uint16_t Attiny84aHal::GetRawInternal11Ref(void) {
  // measure 1.1v internal ref against VCC
  return AdcRead(*this, _BV(MUX0) | _BV(MUX5));
}

void Attiny84aHal::Hibernate(uint16_t seconds) {
  sleep(seconds);
}

#endif