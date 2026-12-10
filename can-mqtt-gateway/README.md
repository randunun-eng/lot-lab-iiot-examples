# CAN-to-Ethernet/MQTT gateway

**Try it in the lab:** [https://lab.lot.lk/p/4c3m6sm32u](https://lab.lot.lk/p/4c3m6sm32u) — opens a copy in [LOT Virtual Lab](https://lab.lot.lk), no login needed. Edit freely, then Share to publish a fork.

Board: **esp32 — ESP32 DevKit V1** (ESP32, runner `ws-qemu-esp32`, format `bin`).
Source: `sketch.ino` (Arduino C++). Circuit: `circuit.json`.

## What it does
Receives CAN-bus telemetry frames (vehicle / generator / industrial
equipment: engine RPM, coolant temperature, battery voltage) and converts
each one into an MQTT-style publish line, as a gateway would forward it to
a broker / dashboard over Ethernet. Frames are simulated in firmware — no
real CAN transceiver library is needed, so this compiles in the lab HAL.
A real deployment would add WiFi/Ethernet + an MQTT client with a broker
address from the site config; deliberately not included here, and no
credentials or keys are in the code.

## Parts
- SSD1306 OLED 128x64, 0x3C
- Green LED (via 220 ohm resistor) — blinks on every frame received
- Pushbutton — sends one manual RPM frame per press

## Wiring
- OLED: VCC 3V3, GND, SDA -> GPIO21, SCL -> GPIO22
- LED: GPIO2 -> 220 ohm -> LED A, LED C -> GND
- Button: pin 1 -> GPIO33, pin 2 -> GND (INPUT_PULLUP, active LOW)

## Controls / input
- One simulated frame every 500 ms, cycling RPM -> temperature -> battery.
- Inject your own frame over Serial, one line: `CAN 0x100 2450`
  (`CAN <id-hex> <value>`).
- Press the button for one manual RPM frame (3000 rpm).

## Topics
- `0x100` -> `lot/can/engine/rpm` (0-6000 rpm)
- `0x101` -> `lot/can/engine/temp` (-40 to 150 C)
- `0x102` -> `lot/can/battery/voltage` (value in centivolts, e.g. 1340 = 13.40 V)
- Anything else -> `lot/can/unknown/0x<id>`

## Serial output (115200)
- `MQTT pub lot/can/engine/rpm 2450`
- `CAN rx id=0x100 value=2450 frames=12`
- Startup lines listing the gateway, the inject format, and the topics.

## Compile (MCP compile_code, 2026-12-09)
- Status: **ok, 0 diagnostics**, 8,863 ms, 1st attempt
- Hash: `5505fed367051b476341`
- Binary: https://lab.lot.lk/api/v1/artifacts/5505fed367051b476341.bin

Not loaded to any live lab tab (offline build only). No GitHub push, no share link.
