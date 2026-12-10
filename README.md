# LOT Virtual Lab — Practical IIoT Examples

10 practical Industrial IoT examples for [LOT Virtual Lab](https://lab.lot.lk) — Library of Things Sri Lanka.
Each example is a compile-verified Arduino / ESP32 / Pico project: `sketch.ino` + `circuit.json` + `README.md`.
Open the lab link to run it in the browser simulator, no login needed. Edit freely, then Share in the lab to publish a fork.

Based on practical IIoT examples discussed on Reddit: Modbus-to-MQTT, machine condition monitoring,
compressor logging, per-machine energy use, CAN gateways, cold-chain, asset tracking, smart irrigation,
data-centre monitoring, and rotating-equipment telemetry.

## Examples

| Example | Board | What it does | Try it |
|---|---|---|---|
| [Modbus RTU/TCP to MQTT gateway](modbus-mqtt-gateway/) | ESP32 DevKit V1 | Reads PLC / energy-meter / sensor data over Modbus and publishes it to MQTT. | [Open in LOT Virtual Lab](https://lab.lot.lk/p/dgyqp68mef) |
| [Machine condition monitoring](machine-condition-monitoring/) | ESP32-S3 DevKit | Vibration, temperature, current and RPM with FFT-style RMS / anomaly detection for predictive maintenance. | [Open in LOT Virtual Lab](https://lab.lot.lk/p/gjz3sbu5ax) |
| [Compressor runtime / fault logger](compressor-runtime-logger/) | Arduino Uno | Logs runtime and fault codes from a compressor serial port and alerts staff remotely. | [Open in LOT Virtual Lab](https://lab.lot.lk/p/kk55dpz2mk) |
| [Energy-use monitoring per machine](energy-use-monitoring/) | ESP32 DevKit V1 | Current transformers around machine power feeds record consumption and detect abnormal patterns. | [Open in LOT Virtual Lab](https://lab.lot.lk/p/etbup9cczd) |
| [CAN-to-Ethernet/MQTT gateway](can-mqtt-gateway/) | ESP32 DevKit V1 | Converts CAN bus data from vehicles, generators and industrial equipment into network telemetry. | [Open in LOT Virtual Lab](https://lab.lot.lk/p/4c3m6sm32u) |
| [Cold-chain monitoring](cold-chain-monitoring/) | Raspberry Pi Pico | Logs temperature and humidity during food / medical-goods transport and storage, with threshold alerts. | [Open in LOT Virtual Lab](https://lab.lot.lk/p/rsmmace884) |
| [Remote asset tracking](remote-asset-tracking/) | ESP32-C3 DevKit | BLE tags plus gateway track tools, lab equipment and mobile assets. | [Open in LOT Virtual Lab](https://lab.lot.lk/p/9qhjd4k8wd) |
| [Smart irrigation / agriculture](smart-irrigation/) | Arduino Uno | Soil moisture, EC/pH, humidity and light; controls irrigation automatically. | [Open in LOT Virtual Lab](https://lab.lot.lk/p/6uq4pvq44v) |
| [Data-center / environment monitoring](datacenter-monitoring/) | ESP32 DevKit V1 | Temperature, humidity, power, door status and alerts; local buffering and secure remote access. | [Open in LOT Virtual Lab](https://lab.lot.lk/p/z9vp6c6b26) |
| [Rotating-equipment telemetry](rotating-equipment-telemetry/) | ESP32-S3 DevKit | Monitors generators, turbines, engines, pumps and motors; centralises telemetry and analytics. | [Open in LOT Virtual Lab](https://lab.lot.lk/p/dk8tb4pybt) |

## How to use

1. Click a lab link above — it opens a copy in LOT Virtual Lab.
2. Press Instant Run to simulate it in the browser.
3. Wire the same parts on the real board and flash the sketch (Toolchain mode in the lab compiles a flashable binary via `/api/v1/compile`).

## Toolchain notes

Verified with the lab toolchain (`compile_code`, 2026-12-09, all 10 clean):
- Present: Adafruit SSD1306/GFX, LiquidCrystal_I2C, DHT, Adafruit BMP280.
- Not present, worked around in code: OneWire / DallasTemperature, Adafruit MPU6050, Uno Servo.h — the sketches use bit-bang 1-Wire, direct Wire reads, and manual PWM instead. See each example README.

## Privacy

No personal data, credentials, or keys in any example. Lab share links are unlisted public links — anyone with a link can view and fork that project.

## Source

Built for Library of Things Sri Lanka — [lot.lk](https://www.lot.lk) · [lab.lot.lk](https://lab.lot.lk) · [radio.lot.lk](https://radio.lot.lk)
