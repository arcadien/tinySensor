// pincap: bench firmware for the FUNC-OREGON-001 sheet
// (tests/bench/FUNC-OREGON-001.md). Measures the Oregon pulse widths at the
// data input of the emitter's radio module. Wiring: emitter radio DATA (ATtiny
// PB0) -> Pro Micro pin 7 (PE6/INT6), common GND. Timer1 counts at 0.5 us;
// serial 57600 baud. Output per frame:
//   n=<pulses> SH=<mean>[<min>-<max>] sd=<sd> c=<count> ... for SH, LH, SL, LL
//   (us) odd <index><H|L><us> ... pulses outside the FUNC-OREGON-001 per-pulse
//   bounds raw H<us> L<us> ... the first pulses of the frame
// Every 5 s: "hb edges=<edges seen> pin=<level>" to check the wiring.
#include <Arduino.h>

static const uint16_t N = 600;
static volatile uint16_t
    dur[N];  // half-microseconds, bit15 = level of the pulse
static volatile uint16_t count = 0;
static volatile uint16_t lastT = 0;
static volatile uint32_t lastEdgeMs = 0;
static volatile uint32_t edges = 0;

ISR(INT6_vect) {
  uint16_t t = TCNT1;
  bool nowHigh = PINE & (1 << 6);
  uint16_t d = t - lastT;
  lastT = t;
  lastEdgeMs = millis();
  edges++;
  if (count < N && d < 0x7FFF)
    dur[count++] =
        d | (nowHigh ? 0x8000 : 0);  // ended pulse: low if pin now high
  else if (count < N)
    count = 0;  // long gap: start over
}

void setup() {
  Serial.begin(57600);
  DDRE &= ~(1 << 6);
  PORTE &= ~(1 << 6);
  TCCR1A = 0;
  TCCR1B = (1 << CS11);                            // 16 MHz / 8 = 0.5 us
  EICRB = (EICRB & ~(3 << ISC60)) | (1 << ISC60);  // any edge
  EIMSK |= (1 << INT6);
}

static void stats() {
  // classes: [high][long], threshold 731 us = 1462 ticks
  uint32_t sum[2][2] = {{0}}, sq[2][2] = {{0}};
  uint16_t cnt[2][2] = {{0}}, mn[2][2], mx[2][2] = {{0}};
  memset(mn, 0xFF, sizeof mn);
  uint16_t n = count;
  for (uint16_t i = 1; i < n; i++) {  // skip the first (gap) pulse
    bool high = !(dur[i] & 0x8000);
    uint16_t d = dur[i] & 0x7FFF;
    if (d > 2600)
      continue;  // > 1300 us: not Oregon
    bool lng = d >= 1462;
    sum[high][lng] += d;
    sq[high][lng] += (uint32_t)d * d / 4;
    cnt[high][lng]++;
    if (d < mn[high][lng])
      mn[high][lng] = d;
    if (d > mx[high][lng])
      mx[high][lng] = d;
  }
  const char *name[2][2] = {{"SL", "LL"}, {"SH", "LH"}};
  Serial.print("n=");
  Serial.print(n);
  for (uint8_t h = 2; h-- > 0;)
    for (uint8_t l = 0; l < 2; l++) {
      if (!cnt[h][l])
        continue;
      float mean = sum[h][l] / 2.0 / cnt[h][l];
      float var =
          (float)sq[h][l] / cnt[h][l] - mean * mean;  // sq is in us^2 (d^2/4)
      Serial.print(' ');
      Serial.print(name[h][l]);
      Serial.print('=');
      Serial.print(mean, 1);
      Serial.print('[');
      Serial.print(mn[h][l] / 2.0, 1);
      Serial.print('-');
      Serial.print(mx[h][l] / 2.0, 1);
      Serial.print("] sd=");
      Serial.print(var > 0 ? sqrt(var) : 0, 1);
      Serial.print(" c=");
      Serial.print(cnt[h][l]);
    }
  Serial.println();
  Serial.print("odd");
  for (uint16_t i = 1; i < n; i++) {
    bool high = !(dur[i] & 0x8000);
    uint16_t d = dur[i] & 0x7FFF;  // half-microseconds
    // FUNC-OREGON-001 per-pulse bounds: SH 350-430, LH 865-945, SL 540-590, LL
    // 1000-1095 us
    bool odd = high ? (d < 700 || (d > 860 && d < 1730) || d > 1890)
                    : (d < 1080 || (d > 1180 && d < 2000) || d > 2190);
    if (odd && d < 2600) {
      Serial.print(' ');
      Serial.print(i);
      Serial.print(high ? "H" : "L");
      Serial.print(d / 2.0, 1);
    }
  }
  Serial.println();
  Serial.print("raw");
  for (uint16_t i = 1; i < n && i < 60; i++) {
    Serial.print(dur[i] & 0x8000 ? " L" : " H");
    Serial.print((dur[i] & 0x7FFF) / 2);
  }
  Serial.println();
}

void loop() {
  static uint32_t hb = 0;
  if (millis() - hb > 5000) {
    hb = millis();
    Serial.print("hb edges=");
    Serial.print(edges);
    Serial.print(" pin=");
    Serial.println((PINE >> 6) & 1);
  }
  noInterrupts();
  uint16_t n = count;
  uint32_t last = lastEdgeMs;
  interrupts();
  if (n > 0 && millis() - last > 20) {
    EIMSK &= ~(1 << INT6);
    if (n > 150)
      stats();
    count = 0;
    EIMSK |= (1 << INT6);
  }
}
