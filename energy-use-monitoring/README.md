# Energy-use monitoring per machine

**Try it in the lab:** [https://lab.lot.lk/p/etbup9cczd](https://lab.lot.lk/p/etbup9cczd) — opens a copy in [LOT Virtual Lab](https://lab.lot.lk), no login needed. Edit freely, then Share to publish a fork.

Board: **esp32 — ESP32 DevKit V1** (ESP32, runner `ws-qemu-esp32`, format `bin`).
Source: `sketch.ino` (Arduino C++). Circuit: `circuit.json`.

## What it does
Measures one machine's current, accumulates energy in kWh, watches machine
temperature, and raises an alert on an abnormal pattern: sustained
over-current (> 8 A for 5 s) or temperature > 60 C. Inspired by the Reddit
IIoT example of per-machine energy monitoring with current transformers
around machine power feeds, for benchmarking, savings tracking, and
spotting process issues.

## Parts
- Potentiometer — current-sensor proxy (in a real install: CT clamp / ACS712)
- DS18B20 temperature sensor
- SSD1306 OLED 128x64, 0x3C
- Red alert LED (via 220 ohm resistor), buzzer

## Wiring
- Potentiometer: VCC 3V3, SIG -> GPIO34 (ADC), GND
- DS18B20: VCC 3V3, DQ -> GPIO4, GND
- OLED: VCC 3V3, GND, SDA -> GPIO21, SCL -> GPIO22
- LED: GPIO2 -> 220 ohm -> LED A, LED C -> GND
- Buzzer: POS -> GPIO26, NEG -> GND

## Controls
Drag the potentiometer to vary the load 0-10 A. No buttons.

## Serial output (115200)
- `ENERGY machine=compressor-1 current=4.32 A power=994 W energy=0.0012 kWh temp=41.5 C status=OK` — once a second
- `ALERT abnormal pattern: over-current I=8.6 A T=52.0 C` — on alert start
- `ALERT cleared, back to normal.` — on recovery

Supply assumed 230 V AC. Energy is power integrated over time.

## Compile (MCP compile_code, 2026-12-09)
- Status: **ok, 0 diagnostics**, 11,949 ms, 1st attempt
- Hash: `c7854bdb28f76661cba3`
- Binary: https://lab.lot.lk/api/v1/artifacts/c7854bdb28f76661cba3.bin

Not loaded to any live lab tab (offline build only). No GitHub push, no share link.
