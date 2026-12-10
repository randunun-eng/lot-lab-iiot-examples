# Cold-chain monitoring

**Try it in the lab:** [https://lab.lot.lk/p/rsmmace884](https://lab.lot.lk/p/rsmmace884) — opens a copy in [LOT Virtual Lab](https://lab.lot.lk), no login needed. Edit freely, then Share to publish a fork.

Board: **pico — Raspberry Pi Pico** (RP2040, runner `rp2040js`, format `hex`).
Source: `sketch.ino` (Arduino C++). Circuit: `circuit.json`.

## What it does
Logs temperature and humidity during food / medical-goods transport and
storage, and raises a threshold alert when the cold chain breaks. A fridge /
cold box must stay at 2-8 C; this sketch alerts above 8 C or below 0 C,
and on humidity above 80%.

## Parts
- DS18B20 temperature sensor
- DHT22 temperature/humidity sensor
- SSD1306 OLED 128x64, 0x3C
- Buzzer, red alert LED (via 220 ohm resistor)
- Pushbutton — acknowledge / silence the buzzer

## Wiring
- DS18B20: VCC 3V3, DQ -> GP6, GND
- DHT22: VCC 3V3, DATA -> GP7, GND
- OLED: VCC 3V3, GND, SDA -> GP4, SCL -> GP5 (lab Pico I2C)
- Buzzer: POS -> GP16, NEG -> GND
- LED: GP15 -> 220 ohm -> LED A, LED C -> GND (onboard GP25 mirrors alert)
- Button: pin 1 -> GP13, pin 2 -> GND (INPUT_PULLUP, active LOW)

## Controls
Press the button (GP13) to acknowledge / silence an alert buzzer. The LED
stays on while the temperature is out of range.

## Serial output (115200)
- `LOG t=12s temp=4.2 C hum=61 % status=OK` — once a second, millis timestamp
- `ALERT cold chain breach at t=52s temp=9.1 C hum=63 %` — on breach
- `ALERT cleared at t=81s, back in range.` — on recovery
- `Alert acknowledged (buzzer muted).` — on button press during an alert

Note: if the DHT / OneWire libraries are not in the lab toolchain, the
sketch models the cold-box temperature from elapsed time (holds ~4 C, drifts
up after ~40 s to ~9.5 C, then recovers) so the alert path is exercised in
the simulator; it says so on Serial. Real hardware uses the sensor libraries.

## Compile (MCP compile_code, 2026-12-09)
- Status: **ok, 0 diagnostics**, 3,088 ms, 2nd attempt
- 1st attempt failed: `PIN_LED` macro collides with the Pico core's
  `pins_arduino.h` (`expected unqualified-id before numeric constant`).
  Fixed by renaming to `PIN_ALERT_LED`; no logic change.
- Hash: `b03c170328f7cbbb0c47`
- Binary: https://lab.lot.lk/api/v1/artifacts/b03c170328f7cbbb0c47.hex

Not loaded to any live lab tab (offline build only). No GitHub push, no share link.
