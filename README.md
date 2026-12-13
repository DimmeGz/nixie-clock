# nixie-clock

Firmware for a nixie clock built on Soviet **IN-12** cold-cathode tubes. The brain is an **ESP32**; digits are driven by **K155ID1** decoders (= SN74141, BCD -> cathode), fed through **74HC595** shift registers.

A learning project: start on Arduino (quick "first light under code"), then rewrite on ESP-IDF with hand-written drivers.

## Status

**Step 5** — two tubes from a **single 74HC595**, counting `00 -> 99`. Three ESP pins (DATA / CLOCK / LATCH) clock bytes into the 595; its eight outputs feed two decoders — low nibble `Q0..Q3` -> left tube (tens), high nibble `Q4..Q7` -> right tube (units). One `shiftOut()` packs both digits into one byte, so the tubes latch together. Next: 4 tubes via a second chained 595, then real time.

## Hardware / wiring

```
ESP32 -> 74HC595 (3 pins):
  GPIO16 -> 595 pin 14 (DATA  / DS)
  GPIO17 -> 595 pin 11 (CLOCK / SHCP)
  GPIO18 -> 595 pin 12 (LATCH / STCP)

74HC595:  VCC (16) + /MR (10) -> 3.3 V   (run at 3.3 V to match ESP logic)
          GND (8)  + /OE (13) -> ground
          Q0..Q3 -> decoder #1 (A/B/C/D, pins 3/6/7/4) -> left  tube (tens)
          Q4..Q7 -> decoder #2 (A/B/C/D, pins 3/6/7/4) -> right tube (units)

K155ID1 (x2): Vcc (pin 5) -> +5 V, GND (pin 12) -> ground
              outputs (0-9) -> IN-12 cathodes
each tube anode -> ~20k resistor -> ~190 V (NCH6100HV module), ~2.8 mA/digit

Common ground: ESP GND = 595 GND = both decoders GND = HV module GND.
```

- **Why 3.3 V for the 595:** the ESP drives it with 3.3 V logic; at 5 V an HC part needs ~3.5 V for a "1" (marginal). At 3.3 V everything is in spec, and the 595's 3.3 V outputs still read as a valid TTL "1" on the decoders (threshold ~2 V).
- **Decoupling:** a `100 nF` ceramic across VCC-GND at each chip, plus one bulk `10-47 µF` where power enters the board.
- **5 V** for the decoders: during development from the ESP `5V`/`VIN` pin (USB); in the final build — a 12->5 V buck.
- ⚠️ **~190 V bites:** measure/touch only when powered off; discharge the module's capacitor first. HV is measured only in **DC** (`V⎓`).

## Build

- Arduino IDE 2.x, **esp32 by Espressif** package.
- Board: **ESP32 Dev Module**, port `/dev/ttyUSB0`.
- Upload: hold the **BOOT/IO0** button during `Connecting…`.
- Debug: Serial Monitor @ **115200** (prints the shown number). `testLeft()` / `testRight()` light one tube at a time (the other is blanked with decoder code `0xF`).

## Roadmap

- 4 tubes via `2x 74HC595` chained (`Q7S` of #1 -> `DS` of #2; CLOCK/LATCH shared). 3 ESP pins drive all 16 outputs.
- Real time: NTP + `DS3231` RTC.
- Neon colon (INS-1) + decimal point — via `MPSA42` HV switches from GPIO.
- Cathode anti-poisoning.
- Later: rewrite on **ESP-IDF** (hand-written drivers).
