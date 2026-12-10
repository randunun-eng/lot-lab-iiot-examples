# Data-center / Environment Monitoring — LOT Virtual Lab IIoT example

**Try it in the lab:** [https://lab.lot.lk/p/z9vp6c6b26](https://lab.lot.lk/p/z9vp6c6b26) — opens a copy in [LOT Virtual Lab](https://lab.lot.lk), no login needed. Edit freely, then Share to publish a fork.

Board: **esp32 — ESP32 DevKit V1** (runner `ws-qemu-esp32`, format `bin`).
Source: `sketch.ino`.

## What it does
Monitors a server room: DHT22 temperature/humidity, BMP280 pressure, PIR door/motion. Threshold alerts drive a buzzer + LED. The last 20 readings are kept in a ring buffer (local buffering) and can be re-printed over Serial — useful when remote access drops.

Thresholds: temp ≥ 30 °C high (≥ 35 °C critical), humidity ≥ 70%, pressure < 980 hPa.

## Parts (circuit.json)
- DHT22 — VCC 3V3, GND, SDA GPIO4
- BMP280 — VCC 3V3, GND, SCL GPIO22, SDA GPIO21, addr 0x76
- PIR (HC-SR501) — VCC 3V3, GND, OUT GPIO13
- SSD1306 128×64 OLED, 0x3C — VCC 3V3, GND, SDA GPIO21, SCL GPIO22 (shared I2C bus with BMP280)
- Buzzer — POS GPIO26, NEG GND
- LED (red) — A GPIO2, C GND

## Controls
- Serial command `dump`: re-prints the buffered 20 readings.
- PIR rising edge logs a door/motion event.

## Serial (115200)
- `TELEMETRY temp_c=<n> humidity=<n> pressure_hpa=<n> door=<0|1> alert=<0|1>` every 2 s
- `ALERT TEMP-HIGH / TEMP-CRITICAL / HUMIDITY-HIGH / PRESSURE-LOW` on threshold crossing
- `DOOR motion detected` on PIR rising edge
- `BUFFER-DUMP start … end` after `dump`

## Compile
MCP `compile_code`, board `esp32`: **OK, 0 diagnostics**, 27,214 ms, 1st attempt.
Binary: https://lab.lot.lk/api/v1/artifacts/949660e926c5ff90bd57.bin

## Status
Offline build only. Not loaded to a live lab tab, not pushed to GitHub, no share link published.
