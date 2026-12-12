// nixie-clock — Step 3: an ESP32 drives the tube through a K155ID1 decoder.
// Counts 0->9 once per second. One tube, no shift registers yet (direct GPIO).
//
// Hardware:
//   ESP32 -> 4 BCD inputs of the K155ID1 decoder (= SN74141)
//   decoder outputs -> cathodes of an IN-12 nixie tube
//   tube anode -> ~15-20k resistor -> ~190 V (NCH6100HV module)
//   common ground: ESP GND = decoder GND = HV module GND
//
// Logic levels: a 3.3 V GPIO reads as TTL "1" (threshold ~2 V) -> direct wiring.

// 4 ESP pins -> decoder inputs (these GPIOs are free on the D0WD/WROOM)
const int PIN_A = 16;  // BCD bit 0 (x1) -> decoder pin 3 (A)
const int PIN_B = 17;  // BCD bit 1 (x2) -> decoder pin 6 (B)
const int PIN_C = 18;  // BCD bit 2 (x4) -> decoder pin 7 (C)
const int PIN_D = 19;  // BCD bit 3 (x8) -> decoder pin 4 (D)

const int bcdPins[4] = {PIN_A, PIN_B, PIN_C, PIN_D};

// Put the 4-bit BCD code of digit n (0-9) onto the 4 pins.
void showDigit(int n) {
  for (int i = 0; i < 4; i++) {
    digitalWrite(bcdPins[i], (n >> i) & 1);  // bit i of n -> pin i
  }
}

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < 4; i++) {
    pinMode(bcdPins[i], OUTPUT);
  }
}

void loop() {
  for (int n = 0; n <= 9; n++) {
    showDigit(n);
    Serial.printf("Code: %d\n", n);  // monitor shows which digit we OUTPUT
    delay(1000);
  }
}
