# Rotating-Equipment Telemetry — LOT Virtual Lab IIoT example

**Try it in the lab:** [https://lab.lot.lk/p/dk8tb4pybt](https://lab.lot.lk/p/dk8tb4pybt) — opens a copy in [LOT Virtual Lab](https://lab.lot.lk), no login needed. Edit freely, then Share to publish a fork.

Board: **esp32s3 — ESP32-S3 DevKit** (runner `ws-qemu-esp32s3`, format `bin`).
Source: `sketch.ino`.

## What it does
Centralised telemetry for a rotating machine (generator / pump / motor): MPU6050 vibration, HC-SR04 tachometer for RPM, potentiometer for simulated load. Telemetry is published as MQTT-style Serial lines every 2 s. Vibration above 1.5 g triggers the buzzer + LED and an ALERT line (bearing inspection).

## Parts (circuit.json)
- MPU6050 — VCC 3V3, GND, SCL GPIO9, SDA GPIO8, addr 0x68. Read via raw Wire registers — the lab toolchain has no Adafruit_MPU6050 library, so the driver is self-contained in the sketch.
- HC-SR04 — VCC 5V, GND, TRIG GPIO16, ECHO GPIO17 (marker pulse → RPM)
- Potentiometer (load 0–100%) — VCC 3V3, SIG GPIO1, GND
- SSD1306 128×64 OLED, 0x3C — VCC 3V3, GND, SDA GPIO8, SCL GPIO9 (shared I2C bus with MPU6050)
- Buzzer — POS GPIO4, NEG GND
- LED (red) — A GPIO2, C GND

## Controls
None to press — telemetry runs automatically. Turn the potentiometer to change simulated load 0–100%.

## Serial (115200)
- `iot/telemetry {"device":"rotating-1","vib_g":<n>,"rpm":<n>,"load_pct":<n>,"alert":<0|1>}` every 2 s
- `ALERT vibration_g=<n> exceeds 1.5g — inspect bearing` on threshold crossing
- Vibration warn (not alert) is shown on the OLED at > 0.8 g.

## Compile
MCP `compile_code`, board `esp32s3`: **OK, 0 diagnostics**, 20,041 ms, 1st attempt.
Binary: https://lab.lot.lk/api/v1/artifacts/dacc1a4aac3aed20869c.bin

## Status
Offline build only. Not loaded to a live lab tab, not pushed to GitHub, no share link published.
