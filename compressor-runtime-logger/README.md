# Compressor Runtime / Fault Logger — Arduino Uno

**Try it in the lab:** [https://lab.lot.lk/p/kk55dpz2mk](https://lab.lot.lk/p/kk55dpz2mk) — opens a copy in [LOT Virtual Lab](https://lab.lot.lk), no login needed. Edit freely, then Share to publish a fork.

Board: **uno — Arduino Uno** (`arduino:avr:uno`, runner `avr8js`).

## What it does
Logs a compressor's runtime and temperature, with fault codes on Serial
and the LCD. Compressor cycle is simulated: RUN 45 s, IDLE 15 s, repeating;
temperature rises while running and falls while idle.

## Parts / wiring
- DS18B20: VCC 5V, GND, DQ D2 — minimal 1-Wire bit-bang driver in the sketch
  (OneWire library is NOT in the lab toolchain, probed 2026-12-09)
- LCD 16×2 I2C 0x27: VCC 5V, GND, SDA A4, SCL A5
  (LiquidCrystal_I2C library IS in the toolchain, probed)
- Fault LED (red) via 220 Ω resistor: D7 → resistor → LED A, LED C → GND
- Pushbutton: D3 → button pin 1, button pin 2 → GND (INPUT_PULLUP)

## Controls / Serial
- Pushbutton D3: acknowledge a fault; on F03 (service due) it also resets
  the total runtime counter to 0.
- Faults: **F01** over-temperature > 70 °C, **F02** DS18B20 no response,
  **F03** service due after 3600 s total runtime.
- Serial 9600, every 5 s: `LOG t=…C run_s=… total_s=… state=RUN|IDLE fault=none|F01|F02|F03`,
  plus `FAULT …` and `ACK fault …` / `SERVICE RESET runtime=0` lines.
- LCD line 1: temp, RUN/IDLE, run time mm:ss; line 2: fault (or OK), total hours, ACK flag.

## Compile
- MCP `compile_code`, board `uno`: **OK, 0 diagnostics, 1,939 ms**
- Binary: https://lab.lot.lk/api/v1/artifacts/df424c1ff6f4234c1293.hex

## Files
- `sketch.ino`, `circuit.json` (this folder)
- No personal data, credentials, or keys in the code. Offline build only —
  not loaded to a live lab tab, not pushed to GitHub, no share link published.
