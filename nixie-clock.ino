// nixie-clock — Step 4: an ESP32 drives the tube through a 74HC595 + K155ID1.
// Counts 0->9 once per second. Still one tube, but the BCD code now travels
// through a shift register instead of four direct GPIOs.
//
// Why the 595: four tubes need 4x4 = 16 outputs. Instead of 16 GPIOs we clock
// the bits out serially on 3 pins; one 595 gives 8 outputs, two chained give 16.
// Here we use only the low nibble (Q0..Q3) to feed a single decoder.
//
// Hardware:
//   ESP32 3 pins -> 74HC595 (DATA/CLOCK/LATCH)
//   595 Q0..Q3   -> 4 BCD inputs of the K155ID1 decoder (= SN74141)
//   decoder outputs -> cathodes of an IN-12 nixie tube
//   tube anode -> ~20k resistor -> ~190 V (NCH6100HV module), ~2.8 mA/digit
//   common ground: ESP GND = 595 GND = decoder GND = HV module GND
//
// 595 pin notes (DIP-16):
//   VCC(16) and /MR(10) -> ESP 3V3   (run the 595 at 3.3 V so the ESP's 3.3 V
//                                      logic highs are safely in spec)
//   GND(8)  and /OE(13) -> GND
//   DATA(14)=GPIO16, CLOCK(11)=GPIO17, LATCH(12)=GPIO18
//   Q0=pin15, Q1=pin1, Q2=pin2, Q3=pin3  ->  decoder A/B/C/D (pins 3/6/7/4)

const int PIN_DATA  = 16;  // 595 pin 14 (DS)   — serial data
const int PIN_CLOCK = 17;  // 595 pin 11 (SHCP) — shift clock
const int PIN_LATCH = 18;  // 595 pin 12 (STCP) — storage/latch clock

// Push one byte into the 595 and latch it onto the outputs.
// The low nibble (bits 0..3) lands on Q0..Q3 = decoder A/B/C/D.
// With MSBFIRST, bit0 is shifted out last and ends up on Q0 — so the byte
// value n maps straight onto the BCD inputs. The high nibble stays 0 for now
// (that is the second decoder, added later).
void showDigit(int n) {
  digitalWrite(PIN_LATCH, LOW);                 // freeze outputs while shifting
  shiftOut(PIN_DATA, PIN_CLOCK, MSBFIRST, n);   // clock 8 bits in
  digitalWrite(PIN_LATCH, HIGH);                // copy all 8 bits to Q0..Q7
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_DATA, OUTPUT);
  pinMode(PIN_CLOCK, OUTPUT);
  pinMode(PIN_LATCH, OUTPUT);
}

void loop() {
  for (int n = 0; n <= 9; n++) {
    showDigit(n);
    Serial.printf("Code: %d\n", n);  // monitor shows which digit we OUTPUT
    delay(1000);
  }
}
