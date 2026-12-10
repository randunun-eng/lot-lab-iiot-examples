# Remote Asset Tracking — LOT Virtual Lab IIoT example

**Try it in the lab:** [https://lab.lot.lk/p/9qhjd4k8wd](https://lab.lot.lk/p/9qhjd4k8wd) — opens a copy in [LOT Virtual Lab](https://lab.lot.lk), no login needed. Edit freely, then Share to publish a fork.

Board: **esp32c3 — ESP32-C3 DevKit** (RISC-V, runner `ws-qemu-riscv`, format `bin`).
Source: `sketch.ino` (simulated BLE tag scans — no real BLE library, the lab HAL has no BLE radio).

## What it does
Tracks workshop tools/assets by BLE tag. Each known tag is scanned every 2 s, the nearest tag is shown on the OLED, the LED lights when a tag is in range (RSSI > −70 dBm), and a tag is marked LOST after 15 s unseen. Telemetry is MQTT-style Serial lines.

Known tags: TAG-A1 Drill, TAG-B2 Oscilloscope, TAG-C3 3D Printer, TAG-D4 Tool Cart. Edit the `tags[]` table in the sketch to register a new asset. No personal data — asset tags only.

## Parts (circuit.json)
- SSD1306 128×64 OLED, 0x3C — VCC 3V3, GND, SDA GPIO4, SCL GPIO5
- LED (green) — A GPIO8, C GND. HIGH = known tag in range.

## Controls
None to press — scans run automatically every 2 s. RSSI drifts ±4 dBm per scan; a tag is "heard" with a probability based on its base RSSI.

## Serial (115200)
- `SCAN <id> rssi=<n>` per heard tag
- `TAG FOUND <id> <asset> rssi=<n>` / `TAG LOST <id>`
- `NEAREST <id> rssi=<n> in_range=<0|1>`

## Compile
MCP `compile_code`, board `esp32c3`: **OK, 0 diagnostics**, 32,316 ms, 1st attempt.
Binary: https://lab.lot.lk/api/v1/artifacts/a92343633b891c355645.bin

## Status
Offline build only. Not loaded to a live lab tab, not pushed to GitHub, no share link published.
