// nixie-clock — Step 7: real time over WiFi (NTP).
// Four IN-12 tubes via two chained 74HC595s (unchanged from Step 6).
//
// Two jobs, kept separate:
//   GET time  — WiFi + SNTP, once at boot, then auto-resync in the background.
//   SHOW time — read the ESP32's internal clock every second, drive the tubes.
//
// No colon yet (needs the MPSA42 transistor), so HH:MM shows as four digits.
//
// 595: DATA(14)=GPIO16, CLOCK(11)=GPIO17, LATCH(12)=GPIO18
//      VCC(16)+/MR(10)->3V3,  GND(8)+/OE(13)->GND

#include <WiFi.h>
#include "time.h"
#include "secrets.h"   // WIFI_SSID / WIFI_PASS (gitignored; see secrets.h.example)

// ---- hardware facts (compile-time #define / const is idiomatic here) ----
const int PIN_DATA  = 16;
const int PIN_CLOCK = 17;
const int PIN_LATCH = 18;

const byte BLANK = 0xF;   // nibble value that blanks a decoder (codes 10..15)

// ---- time config (NOT secret — edit freely) ----
#define NTP_SERVER "pool.ntp.org"
// POSIX TZ for Kyiv: EET = UTC+2, EEST = UTC+3 in summer, DST switched on the
// last Sunday of March (03:00) and October (04:00). DST handling is automatic.
// If Ukraine ever drops DST, replace the whole string with just "EET-2".
#define TZ_INFO "EET-2EEST,M3.5.0/3,M10.5.0/4"

// ---- 595 plumbing (unchanged) ----

// Push 16 bits (two chips) and latch. The FIRST byte shifted travels all the
// way through chip #1 into chip #2; the SECOND stays in chip #1. So to set a
// given pair of bytes, send chip #2's byte first.
void send16(byte chip1, byte chip2) {
  shiftOut(PIN_DATA, PIN_CLOCK, MSBFIRST, chip2);   // ends up in chip #2
  shiftOut(PIN_DATA, PIN_CLOCK, MSBFIRST, chip1);   // ends up in chip #1
  digitalWrite(PIN_LATCH, HIGH);                     // all 16 outputs latch together
  digitalWrite(PIN_LATCH, LOW);
}

// Show one BCD digit on each of the four tubes (t1..t4). Use BLANK to hide one.
//   chip #1: low nibble = t1, high nibble = t2
//   chip #2: low nibble = t3, high nibble = t4
void showFour(int t1, int t2, int t3, int t4) {
  byte chip1 = (t2 << 4) | (t1 & 0xF);
  byte chip2 = (t4 << 4) | (t3 & 0xF);
  send16(chip1, chip2);
}

// ---- clock ----

// Split HH:MM into four digits and show them: tube1 tube2 : tube3 tube4.
void showTime(int hour, int minute) {
  showFour(hour / 10, hour % 10, minute / 10, minute % 10);
}

// Boot "slot machine": four reels spinning (each offset by one digit) while we
// still have no time. It also sweeps every cathode, which nixies like. Call it
// repeatedly inside a wait loop — it paces itself (~80 ms per frame).
byte g_reel = 0;
void spinReels() {
  showFour(g_reel, (g_reel + 1) % 10, (g_reel + 2) % 10, (g_reel + 3) % 10);
  g_reel = (g_reel + 1) % 10;
  delay(80);
}

void connectWiFi() {
  Serial.printf("WiFi: connecting to \"%s\"\n", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) {
    spinReels();                            // reels spin while we wait
  }
  Serial.printf("WiFi: connected, IP %s\n", WiFi.localIP().toString().c_str());
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_DATA, OUTPUT);
  pinMode(PIN_CLOCK, OUTPUT);
  pinMode(PIN_LATCH, OUTPUT);

  // Let the ESP32 ROM boot log finish before our first Serial print, so the
  // startup messages come out clean instead of buried in boot-time noise.
  delay(800);

  // No real blanking without anode HV switching, so instead of dark (or
  // ghost-lit) tubes we spin a "slot machine" the whole time we have no valid
  // time. It starts inside connectWiFi() and stops the instant NTP delivers.
  connectWiFi();

  // Start SNTP and apply the Kyiv timezone in one call. From here the ESP32
  // keeps time on its own and SNTP resyncs periodically in the background.
  configTzTime(TZ_INFO, NTP_SERVER);

  Serial.println("NTP: waiting for first sync...");
  struct tm t;
  while (!getLocalTime(&t, 0)) {           // (.., 0) = just check, don't block
    spinReels();                            // keep spinning until SNTP has a time
  }
  Serial.println("NTP: time synced");
}

void loop() {
  struct tm t;
  if (getLocalTime(&t)) {                 // reads the internal clock, no network
    showTime(t.tm_hour, t.tm_min);
  }
  delay(1000);
}

// ---- debug helpers (not called; uncomment in loop() to use) ----

// Same digit on all four tubes, 0..9. Any odd tube stands out.
void demoAll() {
  for (int d = 0; d <= 9; d++) {
    showFour(d, d, d, d);
    Serial.printf("all: %d\n", d);
    delay(700);
  }
}

// Light ONE tube (which = 1..4), blank the other three.
void testTube(int which) {
  for (int d = 0; d <= 9; d++) {
    int v[4] = {BLANK, BLANK, BLANK, BLANK};
    v[which - 1] = d;
    showFour(v[0], v[1], v[2], v[3]);
    Serial.printf("tube %d: %d\n", which, d);
    delay(700);
  }
}
