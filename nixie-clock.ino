// nixie-clock — Step 5: two IN-12 tubes from ONE 74HC595, counts 00..99.
// One shift register feeds both decoders:
//   Q0..Q3 -> decoder #1 -> LEFT  tube (tens)
//   Q4..Q7 -> decoder #2 -> RIGHT tube (units)
// 2 tubes x 4 BCD = 8 lines = exactly Q0..Q7. A second 595 (chained via Q7S)
// is only needed for tubes 3 and 4.
//
// Hardware:
//   ESP32 3 pins -> 74HC595 -> two K155ID1 decoders -> two IN-12 tubes
//   each decoder: VCC=5 V, GND ; each tube: own ~20k anode resistor -> ~190 V
//   common ground: ESP = 595 = both decoders = HV module
//
// 595: DATA(14)=GPIO16, CLOCK(11)=GPIO17, LATCH(12)=GPIO18
//      VCC(16)+/MR(10) -> 3V3,  GND(8)+/OE(13) -> GND

const int PIN_DATA  = 16;
const int PIN_CLOCK = 17;
const int PIN_LATCH = 18;

const byte BLANK = 0xF;   // nibble value that blanks a decoder (codes 10..15)

// Push one byte to the 595 and latch it. Bit i of b -> output Qi.
void sendByte(byte b) {
  digitalWrite(PIN_LATCH, LOW);
  shiftOut(PIN_DATA, PIN_CLOCK, MSBFIRST, b);
  digitalWrite(PIN_LATCH, HIGH);
}

// Count 00..99 across both tubes: tens on the left, units on the right.
//   low nibble  (Q0..Q3) = tens  -> left
//   high nibble (Q4..Q7) = units -> right
void countBoth() {
  for (int n = 0; n <= 99; n++) {
    int tens  = (n / 10) % 10;
    int units = n % 10;
    sendByte((units << 4) | tens);
    Serial.printf("Show: %02d\n", n);
    delay(150);
  }
}

// --- Debug helpers: call one from loop() instead of countBoth() to light a
// --- single tube and blank the other (useful when adding/replacing a tube).
void testLeft() {   // left tube only: Q0..Q3, right blanked
  for (int d = 0; d <= 9; d++) {
    sendByte((BLANK << 4) | d);
    Serial.printf("left: %d\n", d);
    delay(700);
  }
}

void testRight() {  // right tube only: Q4..Q7, left blanked
  for (int d = 0; d <= 9; d++) {
    sendByte((d << 4) | BLANK);
    Serial.printf("right: %d\n", d);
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
  countBoth();
}
