# Smart Irrigation / Agriculture — LOT Virtual Lab IIoT example

**Try it in the lab:** [https://lab.lot.lk/p/6uq4pvq44v](https://lab.lot.lk/p/6uq4pvq44v) — opens a copy in [LOT Virtual Lab](https://lab.lot.lk), no login needed. Edit freely, then Share to publish a fork.

Board: **uno — Arduino Uno** (ATmega328P, runner `avr8js`, format `hex`).
Source: `sketch.ino`.

## What it does
Automatic irrigation from soil moisture + DHT22 climate. Valve opens when soil is dry (AO > 600) and closes when wet (AO < 400, hysteresis). It will not water if the DHT22 faults or if temperature is ≥ 40 °C (fail-safe). A pushbutton toggles a 10 s manual override.

## Parts (circuit.json)
- Soil-moisture sensor — VCC 5V, GND, AO A0, DO D3
- DHT22 — VCC 5V, GND, SDA D4
- LCD 16×2 I2C, 0x27 — VCC 5V, GND, SDA A4, SCL A5
- Servo (valve) — V+ 5V, GND, PWM D9. 0° = closed, 90° = open.
- LED (red, pump indicator) — A D7, C GND
- Pushbutton (manual override) — 1 D2, 2 GND (INPUT_PULLUP)

## Controls
- D2 button: toggle manual override (forced watering 10 s, then back to AUTO).

## Serial (115200)
- `TELEMETRY soil=<n> dry_flag=<0|1> temp_c=<n> humidity=<n> watering=<0|1> mode=<AUTO|MANUAL>`
- `VALVE OPEN` / `VALVE CLOSED`, `MANUAL OVERRIDE ON 10s` / `OFF` / `expired, back to AUTO`

## Compile
MCP `compile_code`, board `uno`: **OK, 0 diagnostics**, 2,056 ms, 2nd attempt.
- 1st attempt failed: `Servo.h: No such file or directory` — the lab toolchain has no Servo library for Uno. Fixed by driving the valve servo with manual 50 Hz PWM (600 µs closed / 1500 µs open) in the sketch; wiring unchanged.
Binary: https://lab.lot.lk/api/v1/artifacts/5f24b280b0baea2e06a2.hex

## Status
Offline build only. Not loaded to a live lab tab, not pushed to GitHub, no share link published.
