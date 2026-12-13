// nixie-clock — Step 6: four tubes via TWO chained 74HC595s.
// 16 outputs = 4 decoders = 4 tubes, still only 3 ESP pins.
//
//   chip #1 Q0..Q3 -> decoder #1 -> tube 1
//   chip #1 Q4..Q7 -> decoder #2 -> tube 2
//   chip #2 Q0..Q3 -> decoder #3 -> tube 3
//   chip #2 Q4..Q7 -> decoder #4 -> tube 4
//
// Chain: #1 Q7S(9) -> #2 DS(14); CLOCK and LATCH are shared by both chips;
// DATA from the ESP goes to #1 only.
//
// 595: DATA(14)=GPIO16, CLOCK(11)=GPIO17, LATCH(12)=GPIO18
//      VCC(16)+/MR(10)->3V3,  GND(8)+/OE(13)->GND

const int PIN_DATA  = 16;
const int PIN_CLOCK = 17;
const int PIN_LATCH = 18;

const byte BLANK = 0xF;   // nibble value that blanks a decoder (codes 10..15)

// Push 16 bits (two chips) and latch. The FIRST byte shifted travels all the
// way through chip #1 into chip #2; the SECOND stays in chip #1. So to set a
// given pair of bytes, send chip #2's byte first.
void send16(byte chip1, byte chip2) {
  digitalWrite(PIN_LATCH, LOW);
  shiftOut(PIN_DATA, PIN_CLOCK, MSBFIRST, chip2);   // ends up in chip #2
  shiftOut(PIN_DATA, PIN_CLOCK, MSBFIRST, chip1);   // ends up in chip #1
  digitalWrite(PIN_LATCH, HIGH);                     // all 16 outputs latch together
}

// Show one BCD digit on each of the four tubes (t1..t4). Use BLANK to hide one.
//   chip #1: low nibble = t1, high nibble = t2
//   chip #2: low nibble = t3, high nibble = t4
void showFour(int t1, int t2, int t3, int t4) {
  byte chip1 = (t2 << 4) | (t1 & 0xF);
  byte chip2 = (t4 << 4) | (t3 & 0xF);
  send16(chip1, chip2);
}

// --- TEST: the same digit on all four tubes, 0..9. Any odd tube stands out.
void demoAll() {
  for (int d = 0; d <= 9; d++) {
    showFour(d, d, d, d);
    Serial.printf("all: %d\n", d);
    delay(700);
  }
}

// --- DEBUG: light ONE tube (which = 1..4), blank the other three.
void testTube(int which) {
  for (int d = 0; d <= 9; d++) {
    int v[4] = {BLANK, BLANK, BLANK, BLANK};
    v[which - 1] = d;
    showFour(v[0], v[1], v[2], v[3]);
    Serial.printf("tube %d: %d\n", which, d);
    delay(700);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_DATA, OUTPUT);
  pinMode(PIN_CLOCK, OUTPUT);
  pinMode(PIN_LATCH, OUTPUT);
}

void loop() {
  demoAll();
  // Debug a single tube instead:
  // testTube(1);   // 1..4
}
