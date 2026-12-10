# Modbus RTU to MQTT Gateway — ESP32

**Try it in the lab:** [https://lab.lot.lk/p/dgyqp68mef](https://lab.lot.lk/p/dgyqp68mef) — opens a copy in [LOT Virtual Lab](https://lab.lot.lk), no login needed. Edit freely, then Share to publish a fork.

Board: **esp32 — ESP32 DevKit V1** (`esp32:esp32:esp32`, runner `ws-qemu-esp32`).

## What it does
Simulates a factory Modbus RTU slave (holding registers 0–5: temperature
×10, voltage ×10, current ×100, power W, energy Wh, status) and publishes
the values as MQTT-style lines every 2 s. On real hardware, replace the
simulated register block with ModbusMaster reads over Serial2 (RS-485) and
the Serial `MQTT PUB` lines with a real PubSubClient publish — no WiFi /
MQTT library is used here, so it compiles and runs in the lab HAL.

## Parts / wiring
- SSD1306 128×64 OLED 0x3C: VCC 5V, GND, SDA GPIO21, SCL GPIO22
- LED (green) via 220 Ω resistor: GPIO2 → resistor → LED A, LED C → GND
  (blinks on each publish)
- Pushbutton: GPIO4 → button pin 1, button pin 2 → GND (manual publish)

## Controls / Serial
- Automatic publish every 2 s; press the GPIO4 button for a manual publish.
- Serial 115200: `MODBUS RTU READ slave=1 reg=0..5 OK …` then
  `MQTT PUB lot/factory/meter1/temperature …`, `…/voltage …`,
  `…/current …`, `…/power …`, and a JSON line
  `MQTT PUB lot/factory/meter1 {"temp_c":…,"voltage_v":…,"current_a":…,"power_w":…,"energy_wh":…}`
- OLED shows temp, voltage, power, energy, publish count, slave status.

## Compile
- MCP `compile_code`, board `esp32`: **OK, 0 diagnostics, 20,917 ms**
- Binary: https://lab.lot.lk/api/v1/artifacts/6f03930015a33ab47a1e.bin

## Files
- `sketch.ino`, `circuit.json` (this folder)
- No personal data, credentials, or keys in the code. Offline build only —
  not loaded to a live lab tab, not pushed to GitHub, no share link published.
