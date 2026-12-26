#include <Servo.h>

const bool INVERT_X       = false;
const bool INVERT_Y_LEFT  = false;
const bool INVERT_Y_RIGHT = true;

const float STEPS_PER_MM = 80.0;
const float DRAW_SPEED   = 35.0;
const float TRAVEL_SPEED = 80.0;
const float ACCEL        = 500.0;
const float CORNER       = 0.04;

const float PAPER_X = 210.0;
const float PAPER_Y = 297.0;

int penDownAngle = 60;
int penUpAngle   = 90;
const int PEN_SETTLE_MS = 120;

const byte PIN_STEP_X = 2, PIN_STEP_Y = 3, PIN_DIR_X = 5, PIN_DIR_Y = 6;
const byte PIN_ENABLE = 8, PIN_SERVO = 11, PIN_STEP_A = 12, PIN_DIR_A = 13;

const float TICK_HZ = 20000.0;
const float RATE_SCALE = 4294967296.0 / TICK_HZ;
const float V_MIN = 2.0;
const float V_MAX = 120.0;

struct Block {
  uint16_t dx, dy, n;
  bool backX, backY;
  float len, sin_x, sin_y;
  float entry2, maxEntry2, nominal2;
  uint32_t nominal, accel;
  uint32_t start, finish;
  uint16_t accelUntil, decelFrom;
};

struct Ramp { uint32_t start, finish; uint16_t accelUntil, decelFrom; };

const byte QN = 14;
Block q[QN];
volatile byte head = 0, tail = 0;
volatile bool go = false;
volatile bool running = false;
volatile bool stopNow = false;
volatile long posX = 0, posY = 0;

long planX = 0, planY = 0;
float drawSpeed = DRAW_SPEED;
bool originSet = false, penIsDown = false, motorsOn = false;
bool stopAsked = false;
unsigned long lastQueued = 0;

Servo pen;
int penAngle;
char line[48];
byte lineLen = 0;
bool lineReady = false, lineTooLong = false;

byte nextOf(byte i) { return (i + 1 == QN) ? 0 : i + 1; }
byte countFrom(byte t) { return (head + QN - t) % QN; }

ISR(TIMER2_COMPA_vect) {
  static uint32_t phase, rate;
  static uint16_t done, ex, ey;
  static int8_t incX, incY;

  if (!running) {
    if (stopNow && (!go || head == tail || rate == 0)) { tail = head; stopNow = false; go = false; rate = 0; return; }
    if (!go || head == tail) { rate = 0; return; }
    Block &b = q[tail];
    rate = (stopNow && rate < b.start) ? rate : b.start;
    phase = 0; done = 0; ex = ey = b.n >> 1;
    incX = b.backX ? -1 : 1; incY = b.backY ? -1 : 1;
    if (b.backX != INVERT_X) PORTD |= _BV(5); else PORTD &= ~_BV(5);
    if (b.backY != INVERT_Y_LEFT) PORTD |= _BV(6); else PORTD &= ~_BV(6);
    if (b.backY != INVERT_Y_RIGHT) PORTB |= _BV(5); else PORTB &= ~_BV(5);
    running = true;
    return;
  }

  Block &b = q[tail];
  uint32_t before = phase;
  phase += rate;
  if (phase < before) {
    ex += b.dx;
    if (ex >= b.n) { ex -= b.n; PORTD |= _BV(2); posX += incX; }
    ey += b.dy;
    if (ey >= b.n) { ey -= b.n; PORTD |= _BV(3); PORTB |= _BV(4); posY += incY; }
    done++;
    delayMicroseconds(2);
    PORTD &= ~(_BV(2) | _BV(3));
    PORTB &= ~_BV(4);
    if (done >= b.n) { running = false; tail = nextOf(tail); return; }
  }
  if (stopNow) {
    if (rate > b.accel + b.accel) rate -= b.accel;
    else { running = false; tail = head; stopNow = false; go = false; rate = 0; }
  } else if (done < b.accelUntil) {
    rate += b.accel; if (rate > b.nominal) rate = b.nominal;
  } else if (done >= b.decelFrom) {
    if (rate > b.finish + b.accel) rate -= b.accel; else rate = b.finish;
  }
}

void makeRamp(const Block &b, float in2, float out2, Ramp &r) {
  float perMm = b.n / b.len;
  r.start  = sqrt(in2)  * perMm * RATE_SCALE;
  r.finish = sqrt(out2) * perMm * RATE_SCALE;
  float up   = (b.nominal2 - in2)  / (2 * ACCEL) * perMm;
  float down = (b.nominal2 - out2) / (2 * ACCEL) * perMm;
  if (up + down > b.n) {
    up = (b.n + (out2 - in2) / (2 * ACCEL) * perMm) / 2;
    up = constrain(up, 0.0f, (float)b.n);
    down = b.n - up;
  }
  r.accelUntil = (uint16_t)up;
  r.decelFrom = b.n - (uint16_t)down;
}

void replan() {
  static float in2[QN];
  static Ramp ramp[QN];
  for (;;) {
    noInterrupts();
    byte t = tail; bool live = go;
    interrupts();
    byte first = t, skip = live ? 2 : 0, n = countFrom(t);
    if (n <= skip) return;
    for (byte i = 0; i < skip; i++) first = nextOf(first);
    n -= skip;

    byte ix[QN], i = first;
    for (byte k = 0; k < n; k++) { ix[k] = i; i = nextOf(i); }
    float out = V_MIN * V_MIN;
    for (byte k = n; k-- > 1;) {
      Block &b = q[ix[k]];
      in2[k] = min(b.maxEntry2, out + 2 * ACCEL * b.len);
      out = in2[k];
    }
    in2[0] = q[first].entry2;
    for (byte k = 0; k + 1 < n; k++) {
      float reach = in2[k] + 2 * ACCEL * q[ix[k]].len;
      if (in2[k + 1] > reach) in2[k + 1] = reach;
    }
    byte from = n - 1;
    for (byte k = 1; k < n; k++) if (in2[k] != q[ix[k]].entry2) { from = k - 1; break; }
    for (byte k = from; k < n; k++)
      makeRamp(q[ix[k]], in2[k], k + 1 < n ? in2[k + 1] : V_MIN * V_MIN, ramp[k]);

    noInterrupts();
    byte moved = (tail + QN - t) % QN;
    if (live && moved > 1) { interrupts(); continue; }
    for (byte k = from; k < n; k++) {
      Block &b = q[ix[k]];
      b.entry2 = in2[k];
      b.start = ramp[k].start; b.finish = ramp[k].finish;
      b.accelUntil = ramp[k].accelUntil; b.decelFrom = ramp[k].decelFrom;
    }
    interrupts();
    return;
  }
}

void moveTo(long x, long y, float speed) {
  static float lastUx = 0, lastUy = 0, lastNominal2 = 0;
  long dx = x - planX, dy = y - planY;
  if (!dx && !dy) return;
  setMotors(true);
  while (nextOf(head) == tail) { readSerial(); if (stopAsked) return; }

  bool empty = head == tail;
  Block &b = q[head];
  b.backX = dx < 0; b.backY = dy < 0;
  b.dx = labs(dx); b.dy = labs(dy); b.n = max(b.dx, b.dy);
  float mx = dx / STEPS_PER_MM, my = dy / STEPS_PER_MM;
  b.len = sqrt(mx * mx + my * my);
  b.sin_x = mx / b.len; b.sin_y = my / b.len;
  speed = constrain(speed, V_MIN, V_MAX);
  float perMm = b.n / b.len;
  b.nominal2 = speed * speed;
  b.nominal = speed * perMm * RATE_SCALE;
  b.accel = ACCEL * perMm * RATE_SCALE / TICK_HZ;

  float v2 = V_MIN * V_MIN;
  if (!empty) {
    float c = -(lastUx * b.sin_x + lastUy * b.sin_y);
    if (c < 0.999) {
      float s = sqrt(0.5 * (1 - constrain(c, -0.9999f, 1.0f)));
      v2 = s > 0.9999 ? V_MAX * V_MAX : ACCEL * CORNER * s / (1 - s);
      v2 = min(v2, min(b.nominal2, lastNominal2));
      v2 = max(v2, V_MIN * V_MIN);
    }
  }
  b.maxEntry2 = v2;
  b.entry2 = V_MIN * V_MIN;
  Ramp r; makeRamp(b, b.entry2, V_MIN * V_MIN, r);
  b.start = r.start; b.finish = r.finish; b.accelUntil = r.accelUntil; b.decelFrom = r.decelFrom;
  lastUx = b.sin_x; lastUy = b.sin_y; lastNominal2 = b.nominal2;
  planX = x; planY = y;
  noInterrupts(); head = nextOf(head); interrupts();
  replan();
  lastQueued = millis();
  if (countFrom(tail) >= QN / 2) go = true;
}

bool busy() { return running || head != tail; }

void waitDone() {
  if (busy()) go = true;
  while (busy()) { readSerial(); if (stopAsked) return; }
  go = false;
}

void setMotors(bool on) {
  digitalWrite(PIN_ENABLE, on ? LOW : HIGH);
  if (on && !motorsOn) delay(5);
  motorsOn = on;
  if (!on) originSet = false;
}

void movePen(bool down, bool force) {
  int target = down ? penDownAngle : penUpAngle;
  if (target != penAngle) {
    while (penAngle != target) { penAngle += target > penAngle ? 1 : -1; pen.write(penAngle); delay(3); }
    delay(PEN_SETTLE_MS);
  } else if (force) pen.write(target);
  penIsDown = down;
}

void sendStatus() {
  noInterrupts(); long x = posX, y = posY; interrupts();
  Serial.print(F("<")); Serial.print(x / STEPS_PER_MM, 1);
  Serial.print(','); Serial.print(y / STEPS_PER_MM, 1);
  Serial.print(','); Serial.print(penIsDown);
  Serial.print(','); Serial.print(originSet);
  Serial.print(','); Serial.print(busy());
  Serial.println('>');
}

void readSerial() {
  while (Serial.available()) {
    char c = Serial.peek();
    if (c == '!') { Serial.read(); stopAsked = true; continue; }
    if (c == '?') { Serial.read(); sendStatus(); continue; }
    if (lineReady) return;
    Serial.read();
    if (c == '\r') continue;
    if (c == '\n') { line[lineLen] = 0; if (lineLen || lineTooLong) lineReady = true; }
    else if (lineLen < sizeof(line) - 1) line[lineLen++] = toupper(c);
    else lineTooLong = true;
  }
}

bool number(const char *s, char letter, float &out) {
  const char *p = strchr(s, letter);
  if (!p) return false;
  out = atof(p + 1);
  return true;
}

const __FlashStringHelper *run(char *s) {
  float x, y, v;
  if (s[0] == 'J') {
    x = y = 0; number(s + 1, 'X', x); number(s + 1, 'Y', y);
    if (fabs(x) > 300 || fabs(y) > 400) return F("jog too long");
    moveTo(planX + lround(x * STEPS_PER_MM), planY + lround(y * STEPS_PER_MM), TRAVEL_SPEED / 2);
    return 0;
  }
  int code = atoi(s + 1);
  if (s[0] == 'G' && (code == 0 || code == 1)) {
    if (!originSet) return F("set the origin first");
    x = planX / STEPS_PER_MM; y = planY / STEPS_PER_MM;
    number(s, 'X', x); number(s, 'Y', y);
    if (number(s, 'F', v) && v > 0) drawSpeed = v / 60;
    if (x < -0.05 || y < -0.05 || x > PAPER_X + 0.05 || y > PAPER_Y + 0.05) return F("outside the paper");
    moveTo(lround(x * STEPS_PER_MM), lround(y * STEPS_PER_MM), code ? drawSpeed : TRAVEL_SPEED);
    return 0;
  }
  if (s[0] == 'G' && code == 92) {
    waitDone(); if (stopAsked) return 0;
    setMotors(true);
    noInterrupts(); posX = posY = 0; interrupts();
    planX = planY = 0; originSet = true;
    return 0;
  }
  if (s[0] == 'M' && (code == 3 || code == 5)) {
    if (number(s, 'S', v)) {
      if (v < 0 || v > 180) return F("servo angle must be 0 to 180");
      if (code == 3) penDownAngle = v; else penUpAngle = v;
    }
    waitDone(); if (stopAsked) return 0;
    movePen(code == 3, true);
    return 0;
  }
  if (s[0] == 'M' && code == 17) { setMotors(true); return 0; }
  if (s[0] == 'M' && code == 18) { waitDone(); if (!stopAsked) setMotors(false); return 0; }
  if (s[0] == 'M' && code == 400) { waitDone(); return 0; }
  return F("unknown command");
}

void doStop() {
  noInterrupts(); stopNow = true; interrupts();
  while (stopNow || running) delayMicroseconds(50);
  noInterrupts(); planX = posX; planY = posY; interrupts();
  go = false;
  movePen(false, true);
  lineLen = 0; lineReady = lineTooLong = false;
  stopAsked = false;
  Serial.println(F("stopped"));
}

void setup() {
  const byte outs[] = {PIN_STEP_X, PIN_STEP_Y, PIN_DIR_X, PIN_DIR_Y, PIN_ENABLE, PIN_STEP_A, PIN_DIR_A};
  digitalWrite(PIN_ENABLE, HIGH);
  for (byte i = 0; i < sizeof(outs); i++) pinMode(outs[i], OUTPUT);
  penAngle = penUpAngle;
  pen.write(penAngle);
  pen.attach(PIN_SERVO);
  Serial.begin(115200);

  noInterrupts();
  TCCR2A = _BV(WGM21); TCCR2B = _BV(CS21); OCR2A = 99; TCNT2 = 0; TIMSK2 = _BV(OCIE2A);
  interrupts();
  Serial.println(F("ready"));
}

void loop() {
  readSerial();
  if (stopAsked) { doStop(); return; }
  if (busy()) { if (!go && millis() - lastQueued > 60) go = true; }
  else go = false;
  if (!lineReady) return;
  const __FlashStringHelper *problem = lineTooLong ? F("line too long") : run(line);
  if (stopAsked) return;
  lineLen = 0; lineReady = lineTooLong = false;
  if (problem) { Serial.print(F("error:")); Serial.println(problem); }
  else Serial.println(F("ok"));
}
