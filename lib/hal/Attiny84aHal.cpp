#ifdef AVR
#include <Attiny84aHal.h>
#include <WatchdogSleep.h>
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

// true only around sleep_cpu(): an awake hang is not re-armed
// (PLAT-WATCHDOG-001)
static volatile bool sleeping = false;

// Watchdog timeout: hardware clears WDIE, so the next timeout resets the chip
// unless the ISR re-arms it, which it does only for a sleep wake
ISR(WATCHDOG_vect) {
  if (sleeping) {
    wdt_reset();
    _WD_CONTROL_REG |= _BV(WDIE);
  }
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

  // better, but not easy to invert for VCC sensing
  // digital buffers; PA5 (MISO) has no pull-up and would float while awake
  // before PRADC: ADC registers may ignore writes once it is set
  DIDR0 |= _BV(ADC5D) | _BV(ADC2D) | _BV(ADC1D);

  // no analog p. 129, 146, 131
  ADCSRA = 0;
  PRR |= _BV(PRADC);
}

// n power-down sleeps, each ended by one watchdog interrupt
static void PowerDown(uint16_t n) {
  while (n > 0) {
    set_sleep_mode(SLEEP_MODE_PWR_DOWN);
    sleep_enable();
    sei();

    // brownout detection off for this sleep (p.36): BODS only holds for
    // 3 cycles, so the timed sequence must directly precede the sleep
    sleeping = true;
    sleep_bod_disable();
    sleep_cpu();
    // here the system is sleeping
    // here the system wakes up
    sleeping = false;
    sleep_disable();
    n--;
  }
}

// Short steps exist only in SLEEP_TIME_MS builds: S_02 has no flash for them
#if defined(SLEEP_TIME_MS)
// file scope, not on the stack: an AVR stack frame costs flash
static uint16_t counts[WATCHDOG_STEP_COUNT];

// Watchdog prescaler change, interrupt + reset mode: WDE | WDIE | WDP bits
// must be written within 4 cycles of WDCE | WDE (datasheet 8.5.2)
static void SetWatchdog(uint8_t control) {
  cli();
  wdt_reset();
  _WD_CONTROL_REG |= _BV(WDCE) | _BV(WDE);
  _WD_CONTROL_REG = _BV(WDE) | control;
  sei();
}

// counts[1..9] after the 8 s part, one prescaler change per step; the 8 s
// prescaler is restored if a step ran (CONF-BUILD-017)
static void SleepShortSteps() {
  bool reprogrammed = false;
  for (uint8_t i = 1; i < WATCHDOG_STEP_COUNT; i++) {
    if (counts[i] == 0)
      continue;
    // WDP value 9 - i: WDP2..0 in bits 2..0, WDP3 in bit 5
    uint8_t wdp = 9 - i;
    SetWatchdog(_BV(WDIE) | (wdp & 7) | ((wdp & 8) << 2));
    reprogrammed = true;
    PowerDown(counts[i]);
  }
  if (reprogrammed)
    SetWatchdog(_BV(WDIE) | _BV(WDP3) | _BV(WDP0));
}
#endif

/*
 * Power-down sleep for n8 periods of the free-running 8 s watchdog, so the
 * active time is absorbed in the first one; then the short steps if asked.
 */
static void sleep(uint16_t n8, bool shortSteps) {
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

  PowerDown(n8);
#if defined(SLEEP_TIME_MS)
  if (shortSteps)
    SleepShortSteps();
#else
  (void)shortSteps;
#endif

  // restore
  PRR = PRR_backup;
  DDRA = ddra_backup;
  DDRB = ddrb_backup;
  PORTA = porta_backup;
  PORTB = portb_backup;
}

Attiny84aHal::Attiny84aHal() {
  // Watchdog 8 s, interrupt + reset mode; first, because after a watchdog
  // reset WDRF forces WDE on with the 16 ms timeout until MCUSR is cleared
  MCUSR = 0;
  wdt_reset();
  _WD_CONTROL_REG |= _BV(WDCE) | _BV(WDE);
  _WD_CONTROL_REG = _BV(WDE) | _BV(WDIE) | _BV(WDP3) | _BV(WDP0);

  UseLessPowerAsPossible();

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

// Oregon THGN132N split (FUNC-OREGON-001): OregonV3 emits one delay per
// on-air run, waited per level; values are the on-air target minus call and
// GPIO overhead at 1 MHz, bench calibrated
#define OREGON_HALF_HIGH_US 289
#define OREGON_HALF_LOW_US 459
#define OREGON_FULL_HIGH_US 756
#define OREGON_FULL_LOW_US 910

void Attiny84aHal::RadioGoLow() {
  PORTB &= ~(1 << TX_RADIO_PIN);
  _radioHigh = false;
}

void Attiny84aHal::RadioGoHigh() {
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
  _delay_ms(30);
}
void Attiny84aHal::Delay400Us() {
  _delay_us(400);
}
void Attiny84aHal::Delay512Us() {
  if (_radioHigh)
    _delay_us(OREGON_HALF_HIGH_US);
  else
    _delay_us(OREGON_HALF_LOW_US);
}
void Attiny84aHal::Delay1024Us() {
  if (_radioHigh)
    _delay_us(OREGON_FULL_HIGH_US);
  else
    _delay_us(OREGON_FULL_LOW_US);
}
void Attiny84aHal::Delay1s() {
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
  _delay_us(X10_PREAMBLE_HIGH_US);
}
void Attiny84aHal::DelayX10PreambleLow() {
  _delay_us(X10_PREAMBLE_LOW_US);
}
void Attiny84aHal::DelayX10BitShort() {
  _delay_us(X10_BIT_SHORT_US);
}
void Attiny84aHal::DelayX10BitLong() {
  _delay_us(X10_BIT_LONG_US);
}
void Attiny84aHal::DelayX10Gap() {
  _delay_us(X10_GAP_US);
}

// PLAT-ADC-001: range for the full 10-bit resolution (datasheet 16.5)
static_assert(F_CPU / 8 >= 50000 && F_CPU / 8 <= 200000,
              "ADC clock (F_CPU / 8) must be 50-200 kHz");

static uint16_t AdcRead(uint8_t admux) {
  PRR &= ~_BV(PRADC);
  // ADCSRA ignores writes while PRADC is set: select F_CPU / 8 here
  ADCSRA = _BV(ADEN) | _BV(ADPS1) | _BV(ADPS0);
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
  return AdcRead(_BV(MUX0));  // PA1
}

uint16_t Attiny84aHal::GetRawAnalogSensor() {
  return AdcRead(0x00);  // PA0
}

uint16_t Attiny84aHal::GetRawInternal11Ref(void) {
  // measure 1.1v internal ref against VCC
  return AdcRead(_BV(MUX0) | _BV(MUX5));
}

/*
 * s / 8 periods of the 8 s watchdog (rounded down, minimum 1).
 * It is better to use a multiple of 8 as value.
 */
void Attiny84aHal::Hibernate(uint16_t seconds) {
  seconds >>= 3;
  sleep(seconds == 0 ? 1 : seconds, false);
}

void Attiny84aHal::HibernateMs(uint32_t ms) {
#if defined(SLEEP_TIME_MS)
  SplitWatchdogSleep(ms, counts);
  sleep(counts[0], true);
#else
  // shortcut: only in the vtable without SLEEP_TIME_MS (main calls
  // Hibernate), so ms / 8192 periods of 8 s; set SLEEP_TIME_MS for the split
  sleep((uint16_t)(ms >> 13), false);
#endif
}

#endif