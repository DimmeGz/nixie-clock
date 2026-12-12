# nixie-clock

Firmware for a nixie clock built on Soviet **IN-12** cold-cathode tubes. The brain is an **ESP32**; digits are driven by a **K155ID1** decoder (= SN74141, BCD -> cathode).

A learning project: start on Arduino (quick "first light under code"), then rewrite on ESP-IDF with hand-written drivers.

## Status

**Step 3** — the ESP32 drives a **single** tube through the decoder, counting `0 -> 9` once per second. No shift registers yet (direct GPIO). Next: 4 tubes via `74HC595`, real time (NTP + DS3231), a neon colon (INS-1).

## Hardware / wiring

```
ESP32 GPIO -> K155ID1 BCD inputs:
  GPIO16 -> decoder pin 3 (A, x1)
  GPIO17 -> decoder pin 6 (B, x2)
  GPIO18 -> decoder pin 7 (C, x4)
  GPIO19 -> decoder pin 4 (D, x8)

K155ID1:  Vcc (pin 5) -> +5 V,  GND (pin 12) -> ground
          outputs (0-9) -> IN-12 cathodes
tube anode -> ~15-20k resistor -> ~190 V (NCH6100HV module)

Common ground: ESP GND = decoder GND = HV module GND.
```

- **5 V** for the decoder: during development from the ESP `5V`/`VIN` pin (USB), or a 12->5 V buck; in the final build — a buck converter.
- **Logic levels:** a 3.3 V GPIO -> the decoder's TTL input reads it as "1" (threshold ~2 V), direct wiring.
- ⚠️ **~190 V bites:** measure/touch only when powered off; discharge the module's capacitor first.

## Build

- Arduino IDE 2.x, **esp32 by Espressif** package.
- Board: **ESP32 Dev Module**, port `/dev/ttyUSB0`.
- Upload: hold the **BOOT/IO0** button during `Connecting…`.
- Debug: Serial Monitor @ **115200** (prints the current digit code).

## Roadmap

- 4 tubes via `2x 74HC595` (3 ESP pins instead of 16).
- Real time: NTP + `DS3231` RTC.
- Neon colon (INS-1) + decimal point — via `MPSA42` HV switches from GPIO.
- Cathode anti-poisoning.
- Later: rewrite on **ESP-IDF** (hand-written drivers).
