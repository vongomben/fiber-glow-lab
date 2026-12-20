/*
  fiber_test — side-glow fiber test bench, Lutopian Fan
  Six chained WS2812B LEDs, driven over serial (115200 baud, \n line ending).

  Layout (LED numbers 1..6):
      side A:  1   2   3      (first strip)
      side B:  6   5   4      (second strip, chained after the first)
  Each lane has one LED at each end: lane 1 = 1<->6, lane 2 = 2<->5, lane 3 = 3<->4.
  If the second strip's data enters at LED 4, the chain order is 1,2,3,4,5,6
  and nothing needs to change here.

  Library: Adafruit NeoPixel (Library Manager).
  Type "help" in the serial monitor for the command list.

  Fast command for the web page (audio modes):
    f RRGGBB RRGGBB RRGGBB RRGGBB RRGGBB RRGGBB   (no spaces: "f" + 36 hex digits)
  sets the 6 LEDs to final values (gamma already applied by the sender) and
  sends no reply, so it keeps up with 40-60 updates per second.
*/
#include <Adafruit_NeoPixel.h>

#define LED_PIN   D0      // data pin: change it to the one you use
#define NUM_LEDS  6

Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

// full color (0-255) and brightness percentage (0-100) for each LED
uint8_t baseR[NUM_LEDS], baseG[NUM_LEDS], baseB[NUM_LEDS];
uint8_t pct[NUM_LEDS];
bool gammaOn = true;      // perceptual correction: 50% looks like half

const uint8_t SIDE_A[3] = {0, 1, 2};   // LED 1,2,3
const uint8_t SIDE_B[3] = {5, 4, 3};   // LED 6,5,4 (same lane order)

// ---------------------------------------------------------------------------
uint8_t scale(uint8_t v, uint8_t p) {
  float x = (v / 255.0f) * (p / 100.0f);
  if (gammaOn) x = powf(x, 2.2f);
  return (uint8_t)(x * 255.0f + 0.5f);
}

void show() {
  for (int i = 0; i < NUM_LEDS; i++)
    strip.setPixelColor(i, scale(baseR[i], pct[i]), scale(baseG[i], pct[i]),
                        scale(baseB[i], pct[i]));
  strip.show();
}

void setLed(int i, uint8_t r, uint8_t g, uint8_t b, int p) {
  baseR[i] = r; baseG[i] = g; baseB[i] = b;
  if (p >= 0) pct[i] = constrain(p, 0, 100);
}

void setSide(char s, uint8_t r, uint8_t g, uint8_t b, int p) {
  for (int k = 0; k < 3; k++) {
    if (s == 'a' || s == 'x') setLed(SIDE_A[k], r, g, b, p);
    if (s == 'b' || s == 'x') setLed(SIDE_B[k], r, g, b, p);
  }
}

void setSidePct(char s, int p) {
  for (int k = 0; k < 3; k++) {
    if (s == 'a' || s == 'x') pct[SIDE_A[k]] = p;
    if (s == 'b' || s == 'x') pct[SIDE_B[k]] = p;
  }
}

// color by name or as three numbers "r,g,b"
bool parseColor(const char *t, uint8_t &r, uint8_t &g, uint8_t &b) {
  if (!t) return false;
  struct { const char *n; uint8_t r, g, b; } tab[] = {
    {"red", 255, 0, 0}, {"green", 0, 255, 0}, {"blue", 0, 0, 255},
    {"white", 255, 255, 255}, {"yellow", 255, 180, 0}, {"cyan", 0, 255, 255},
    {"magenta", 255, 0, 255}, {"purple", 140, 0, 255}, {"orange", 255, 70, 0},
    {"off", 0, 0, 0}};
  for (auto &c : tab)
    if (!strcasecmp(t, c.n)) { r = c.r; g = c.g; b = c.b; return true; }
  int rr, gg, bb;
  if (sscanf(t, "%d,%d,%d", &rr, &gg, &bb) == 3) {
    r = constrain(rr, 0, 255); g = constrain(gg, 0, 255); b = constrain(bb, 0, 255);
    return true;
  }
  return false;
}

char parseSide(const char *t) {
  if (!t) return 'x';
  if (!strcasecmp(t, "a")) return 'a';
  if (!strcasecmp(t, "b")) return 'b';
  return 'x';                               // "both", "ab" or anything else
}

// interruptible wait: any character on serial stops the sequence
bool waitOrAbort(unsigned long ms) {
  unsigned long t0 = millis();
  while (millis() - t0 < ms) {
    if (Serial.available()) { while (Serial.available()) Serial.read(); return true; }
    delay(5);
  }
  return false;
}

void status() {
  Serial.print("gamma "); Serial.println(gammaOn ? "on" : "off");
  for (int i = 0; i < NUM_LEDS; i++) {
    Serial.print("LED "); Serial.print(i + 1);
    Serial.print(i < 3 ? " (A) " : " (B) ");
    Serial.print(baseR[i]); Serial.print(','); Serial.print(baseG[i]);
    Serial.print(','); Serial.print(baseB[i]);
    Serial.print(" @ "); Serial.print(pct[i]); Serial.println('%');
  }
}

// print line by line: the ESP32-S3 native USB drops long texts
void say(const char *t) { Serial.println(t); Serial.flush(); delay(2); }

void help() {
  say("");
  say("Commands (color = name or r,g,b  |  side = a, b, both):");
  say("  all <color> [%]             all LEDs");
  say("  side <side> <color> [%]     one side (A = 1,2,3  B = 4,5,6)");
  say("  led <1-6> <color> [%]       one LED");
  say("  lane <1-3> <color> [%]      one lane, both ends (1-6, 2-5, 3-4)");
  say("  bri <side> <%>              change brightness only");
  say("  ramp <color> [side] [ms] [step%]");
  say("                              0 -> 100% in steps (default 1500 ms, 10%)");
  say("  mix <colA> <%A> <colB> <%B> colA on side A, colB on side B");
  say("  xfade <colA> <colB> [ms] [step%]");
  say("                              A rises 0 -> 100%, B falls 100 -> 0");
  say("  gamma on|off                perceptual correction (default on)");
  say("  off | status | help");
  say("  f<36 hex>                   fast frame, no reply (web page)");
  say("Any character stops ramp and xfade.");
}

// ---------------------------------------------------------------------------
int hexNib(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  c |= 0x20;
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return -1;
}

// "f" + 36 hex digits: updates the LEDs directly, no reply
bool fastFrame(const char *line) {
  if (line[0] != 'f' || strlen(line) != 1 + NUM_LEDS * 6) return false;
  uint8_t v[NUM_LEDS * 3];
  for (int k = 0; k < NUM_LEDS * 3; k++) {
    int h = hexNib(line[1 + 2 * k]), l = hexNib(line[2 + 2 * k]);
    if (h < 0 || l < 0) return false;
    v[k] = h * 16 + l;
  }
  for (int i = 0; i < NUM_LEDS; i++) strip.setPixelColor(i, v[3 * i], v[3 * i + 1], v[3 * i + 2]);
  strip.show();
  return true;
}

void handle(char *line) {
  if (fastFrame(line)) return;
  char *cmd = strtok(line, " \t");
  if (!cmd) return;
  char *a1 = strtok(NULL, " \t"), *a2 = strtok(NULL, " \t"),
       *a3 = strtok(NULL, " \t"), *a4 = strtok(NULL, " \t");
  uint8_t r, g, b, r2, g2, b2;

  if (!strcasecmp(cmd, "help")) { help(); return; }
  if (!strcasecmp(cmd, "status")) { status(); return; }

  if (!strcasecmp(cmd, "off")) {
    setSide('x', 0, 0, 0, 0); show(); Serial.println("all off"); return;
  }

  if (!strcasecmp(cmd, "gamma")) {
    gammaOn = a1 && !strcasecmp(a1, "on");
    show(); Serial.print("gamma "); Serial.println(gammaOn ? "on" : "off"); return;
  }

  if (!strcasecmp(cmd, "all") && parseColor(a1, r, g, b)) {
    setSide('x', r, g, b, a2 ? atoi(a2) : 100); show(); status(); return;
  }

  if (!strcasecmp(cmd, "side") && parseColor(a2, r, g, b)) {
    setSide(parseSide(a1), r, g, b, a3 ? atoi(a3) : 100); show(); status(); return;
  }

  if (!strcasecmp(cmd, "led") && a1 && parseColor(a2, r, g, b)) {
    int n = atoi(a1);
    if (n < 1 || n > NUM_LEDS) { Serial.println("LED must be 1 to 6"); return; }
    setLed(n - 1, r, g, b, a3 ? atoi(a3) : 100); show(); status(); return;
  }

  if (!strcasecmp(cmd, "lane") && a1 && parseColor(a2, r, g, b)) {
    int n = atoi(a1);
    if (n < 1 || n > 3) { Serial.println("lane must be 1 to 3"); return; }
    int p = a3 ? atoi(a3) : 100;
    setLed(SIDE_A[n - 1], r, g, b, p); setLed(SIDE_B[n - 1], r, g, b, p);
    show(); status(); return;
  }

  if (!strcasecmp(cmd, "bri") && a1 && a2) {
    setSidePct(parseSide(a1), constrain(atoi(a2), 0, 100)); show(); status(); return;
  }

  if (!strcasecmp(cmd, "ramp") && parseColor(a1, r, g, b)) {
    char s = parseSide(a2);
    unsigned long ms = a3 ? atol(a3) : 1500;
    int step = a4 ? constrain(atoi(a4), 1, 100) : 10;
    setSide('x', 0, 0, 0, 0);
    for (int p = 0; p <= 100; p += step) {
      setSide(s, r, g, b, p); show();
      Serial.print("ramp "); Serial.print(p); Serial.println('%');
      if (waitOrAbort(ms)) { Serial.println("stopped"); return; }
    }
    Serial.println("done ramp (stays at 100%)"); return;
  }

  if (!strcasecmp(cmd, "mix") && parseColor(a1, r, g, b) && a2 &&
      parseColor(a3, r2, g2, b2) && a4) {
    setSide('a', r, g, b, atoi(a2)); setSide('b', r2, g2, b2, atoi(a4));
    show(); status(); return;
  }

  if (!strcasecmp(cmd, "xfade") && parseColor(a1, r, g, b) && parseColor(a2, r2, g2, b2)) {
    unsigned long ms = a3 ? atol(a3) : 1500;
    int step = a4 ? constrain(atoi(a4), 1, 100) : 10;
    for (int p = 0; p <= 100; p += step) {
      setSide('a', r, g, b, p); setSide('b', r2, g2, b2, 100 - p); show();
      Serial.print("A "); Serial.print(p); Serial.print("%  B ");
      Serial.print(100 - p); Serial.println('%');
      if (waitOrAbort(ms)) { Serial.println("stopped"); return; }
    }
    Serial.println("done xfade"); return;
  }

  Serial.println("unknown command, type help");
}

void setup() {
  Serial.begin(115200);
  unsigned long t0 = millis();
  while (!Serial && millis() - t0 < 3000) delay(10);   // wait for the monitor (native USB)
  strip.begin();
  setSide('x', 0, 0, 0, 0);
  show();
  delay(1500);
  Serial.println("fiber_test ready");
  help();
}

void loop() {
  // a command runs on a line ending (\n or \r) or after 100 ms of silence,
  // so it also works with "No Line Ending" in the serial monitor
  static char buf[128];
  static uint8_t n = 0;
  static unsigned long last = 0;
  while (Serial.available()) {
    char c = Serial.read();
    last = millis();
    if (c == '\n' || c == '\r') { buf[n] = 0; if (n) handle(buf); n = 0; }
    else if (n < sizeof(buf) - 1) buf[n++] = c;
  }
  if (n && millis() - last > 100) { buf[n] = 0; handle(buf); n = 0; }
}
