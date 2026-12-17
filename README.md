# nixie-clock

Firmware for a nixie clock built on Soviet **IN-12** cold-cathode tubes. The brain is an **ESP32**; digits are driven by **K155ID1** decoders (= SN74141, BCD -> cathode), fed through **74HC595** shift registers.

A learning project: start on Arduino (quick "first light under code"), then rewrite on ESP-IDF with hand-written drivers.

## Status

**Step 7** — real time over **NTP**. Wi-Fi in STA mode (credentials from a gitignored `secrets.h`), SNTP from `pool.ntp.org`, and the Europe/Kyiv POSIX timezone with automatic DST — all set up by one `configTzTime()`. The ESP32 then keeps time on its own and resyncs in the background; `loop()` reads its internal clock once a second and `showTime()` drives HH:MM onto the four tubes. Until a valid time arrives (Wi-Fi/NTP still coming up), a boot "slot machine" spins all four tubes: a clear not-ready signal that also sweeps every cathode. No colon yet (needs the MPSA42), so HH:MM shows as four bare digits. The hardware is unchanged from Step 6 — four tubes from two chained 74HC595s: `send16()` shifts two bytes (chip #2 first, chip #1 second) and latches both together, `showFour()` maps four BCD digits onto the tubes. Next: the INS-1 neon colon.

## Hardware / wiring

```
ESP32 -> 74HC595 #1 (3 pins):
  GPIO16 -> DATA (pin 14),  GPIO17 -> CLOCK (pin 11),  GPIO18 -> LATCH (pin 12)

Chain:  #1 Q7S (pin 9) -> #2 DS (pin 14)
        CLOCK and LATCH shared by both chips; DATA from the ESP goes to #1 only.

each 595:  VCC (16) + /MR (10) -> 3.3 V,  GND (8) + /OE (13) -> ground
  #1 Q0..Q3 -> decoder #1 -> tube 1     #2 Q0..Q3 -> decoder #3 -> tube 3
  #1 Q4..Q7 -> decoder #2 -> tube 2     #2 Q4..Q7 -> decoder #4 -> tube 4
  (decoder BCD inputs A/B/C/D = pins 3/6/7/4)

K155ID1 (x4): Vcc (pin 5) -> +5 V, GND (pin 12) -> ground
              outputs (0-9) -> IN-12 cathodes
each tube anode -> ~20k resistor -> ~190 V (NCH6100HV module), ~2.8 mA/digit

Common ground: ESP GND = both 595s = all decoders = HV module GND.
```

- **Why 3.3 V for the 595:** the ESP drives it with 3.3 V logic; at 5 V an HC part needs ~3.5 V for a "1" (marginal). At 3.3 V everything is in spec, and the 595's 3.3 V outputs still read as a valid TTL "1" on the decoders (threshold ~2 V).
- **Decoupling:** a `100 nF` ceramic across VCC-GND at each chip, plus one bulk `10-47 µF` where power enters the board.
- **5 V** for the decoders: during development from the ESP `5V`/`VIN` pin (USB); in the final build — a 12->5 V buck.
- ⚠️ **~190 V bites:** measure/touch only when powered off; discharge the module's capacitor first. HV is measured only in **DC** (`V⎓`).

## Build

- Arduino IDE 2.x, **esp32 by Espressif** package.
- Board: **ESP32 Dev Module**, port `/dev/ttyUSB0`.
- Upload: hold the **BOOT/IO0** button during `Connecting…`.
- First run: copy `secrets.h.example` to `secrets.h` and fill in your Wi-Fi SSID/password (`secrets.h` is gitignored).
- Debug: Serial Monitor @ **115200** prints Wi-Fi/NTP progress. Bring-up helpers (not called by default) live at the bottom of the sketch: `demoAll()` lights the same digit on all four tubes, `testTube(1..4)` drives one tube and blanks the rest (decoder code `0xF`).

## Roadmap

- Neon colon (INS-1) + decimal point — via `MPSA42` HV switches from a GPIO.
- Move Wi-Fi credentials out of `secrets.h` into NVS, set via a provisioning portal (AP mode) instead of a recompile.
- Cathode anti-poisoning — the boot spin already exercises the cathodes; add a periodic routine.
- Later: rewrite on **ESP-IDF** (hand-written drivers).
