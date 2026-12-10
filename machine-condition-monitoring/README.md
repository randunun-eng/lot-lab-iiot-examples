# Machine Condition Monitoring — ESP32-S3

**Try it in the lab:** [https://lab.lot.lk/p/gjz3sbu5ax](https://lab.lot.lk/p/gjz3sbu5ax) — opens a copy in [LOT Virtual Lab](https://lab.lot.lk), no login needed. Edit freely, then Share to publish a fork.

Board: **esp32s3 — ESP32-S3 DevKit** (`esp32:esp32:esp32s3`, runner `ws-qemu-esp32s3`).

## What it does
Monitors a motor / pump for early fault detection: MPU6050 vibration
(20-sample accel RMS), DS18B20 temperature, and current from a
potentiometer ADC. Thresholds: WARN vibration > 1.5 g, temp > 60 °C,
current > 8 A; ALARM vibration > 2.5 g or temp > 75 °C (buzzer + LED).

## Parts / wiring
- MPU6050 0x68: VCC 5V, GND, SDA GPIO8, SCL GPIO9 (Wire.begin(8, 9))
- DS18B20: VCC 5V, GND, DQ GPIO5 — minimal 1-Wire bit-bang driver in the
  sketch (OneWire library is NOT in the lab toolchain, probed 2026-12-09);
  falls back to the MPU6050 internal temperature if the DS18B20 does not answer
- SSD1306 128×64 OLED 0x3C: VCC 5V, GND, SDA GPIO8, SCL GPIO9 (same I2C bus)
- Potentiometer (current 0–10 A): VCC 3V3, SIG GPIO1 (ADC), GND
- Buzzer: POS GPIO4, NEG GND
- LED (red) via 220 Ω resistor: GPIO2 → resistor → LED A, LED C → GND

## Controls / Serial
- No buttons — samples once per second automatically.
- Serial 115200: `TELEM vib_rms=… temp_c=… current_a=… state=OK|WARN|ALARM`
- OLED shows vibration RMS, temperature, current, and state.

## Compile
- MCP `compile_code`, board `esp32s3`: **OK, 0 diagnostics, 20,177 ms**
- Binary: https://lab.lot.lk/api/v1/artifacts/c8a12f5e7299b5571f0d.bin
- Note: Adafruit_MPU6050.h is NOT in the lab toolchain (probed) — the sketch
  talks to the MPU6050 directly over Wire, so no such library is needed.

## Files
- `sketch.ino`, `circuit.json` (this folder)
- No personal data, credentials, or keys in the code. Offline build only —
  not loaded to a live lab tab, not pushed to GitHub, no share link published.
