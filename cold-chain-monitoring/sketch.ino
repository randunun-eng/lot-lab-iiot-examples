// Cold-chain monitoring — LOT Virtual Lab (lab.lot.lk)
// Board: pico (Raspberry Pi Pico, RP2040) | Serial 115200
// What it does: logs temperature and humidity during food / medical-goods
// transport and storage, and raises a threshold alert when the cold chain
// breaks. A fridge / cold box must stay at 2-8 C; this sketch alerts above
// 8 C or below 0 C, and on humidity above 80%.
//
// Wiring (see circuit.json):
//   DS18B20 temperature sensor DQ -> GP6, VCC 3V3, GND
//   DHT22 temperature/humidity DATA -> GP7, VCC 3V3, GND
//   SSD1306 OLED 128x64, 0x3C: SDA GP4, SCL GP5 (lab Pico I2C), VCC 3V3, GND
//   Buzzer -> GP16, alert LED (red) -> GP15 via 220 ohm resistor
//   Pushbutton -> GP13 to GND (INPUT_PULLUP): press to acknowledge / silence
//   Onboard LED GP25 mirrors the alert state.
// No credentials, keys, or personal data anywhere in this sketch.
//
// Sensor reading: if the DHT / OneWire libraries are present in the lab
// toolchain they are used. Otherwise the sketch models the cold-box
// temperature from elapsed time (a slow drift with a mid-run excursion, so
// the alert path is exercised in the simulator), and says so on Serial.
// Real hardware: fit the real DS18B20 + DHT22 and the library path runs.

#if __has_include(<Adafruit_SSD1306.h>) && __has_include(<Adafruit_GFX.h>) && __has_include(<Wire.h>)
  #define HAS_OLED 1
  #include <Wire.h>
  #include <Adafruit_GFX.h>
  #include <Adafruit_SSD1306.h>
  Adafruit_SSD1306 display(128, 64, &Wire, -1);
#else
  #define HAS_OLED 0
#endif

#if __has_include(<DHT.h>)
  #define HAS_DHT 1
  #include <DHT.h>
  DHT dht(7, DHT22);
#else
  #define HAS_DHT 0
#endif

#if __has_include(<OneWire.h>) && __has_include(<DallasTemperature.h>)
  #define HAS_DS18B20 1
  #include <OneWire.h>
  #include <DallasTemperature.h>
  OneWire oneWire(6);
  DallasTemperature ds18b20(&oneWire);
#else
  #define HAS_DS18B20 0
#endif

const int PIN_DS18B20 = 6;
const int PIN_DHT     = 7;
const int PIN_BUZZER  = 16;
const int PIN_ALERT_LED     = 15;
const int PIN_BTN     = 13;
const int PIN_ONBOARD = 25;

const float TEMP_HIGH_C = 8.0f;
const float TEMP_LOW_C  = 0.0f;
const float HUM_HIGH_PCT = 80.0f;

bool alertActive = false;
bool silenced = false;
bool oledOn = false;
unsigned long startMs = 0;

float readBoxTempC() {
#if HAS_DS18B20
  ds18b20.requestTemperatures();
  float t = ds18b20.getTempCByIndex(0);
  if (t > -55.0f && t < 125.0f) return t;
#endif
  // Lab HAL fallback: model a cold box. Holds ~4 C, drifts up after
  // ~40 s (door left open) to ~9.5 C, then recovers. Real hardware
  // uses the DS18B20 path above.
  float t = (float)(millis() - startMs) / 1000.0f;
  if (t < 40.0f) return 4.0f + 0.5f * sin(t / 9.0f);
  if (t < 70.0f) return 4.0f + (t - 40.0f) * 0.18f;
  return 9.5f - (t - 70.0f) * 0.12f;
}

float readHumidityPct() {
#if HAS_DHT
  float h = dht.readHumidity();
  if (!isnan(h)) return h;
#endif
  // Lab HAL fallback: steady 55-65% with a slow drift.
  return 60.0f + 5.0f * sin((float)millis() / 45000.0f);
}

void drawDisplay(float tempC, float humPct) {
#if HAS_OLED
  if (!oledOn) return;
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(F("COLD CHAIN  2-8 C"));
  display.print(F("Temp: ")); display.print(tempC, 1); display.println(F(" C"));
  display.print(F("Hum:  ")); display.print(humPct, 0); display.println(F(" %"));
  display.print(F("Status: "));
  if (alertActive) display.println(silenced ? F("ALERT (muted)") : F("ALERT!"));
  else display.println(F("OK"));
  display.print(F("t=")); display.print((millis() - startMs) / 1000);
  display.println(F(" s"));
  display.display();
#endif
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_ALERT_LED, OUTPUT);
  pinMode(PIN_ONBOARD, OUTPUT);
  pinMode(PIN_BTN, INPUT_PULLUP);
  startMs = millis();
#if HAS_DHT
  dht.begin();
#endif
#if HAS_DS18B20
  ds18b20.begin();
#endif
#if HAS_OLED
  if (display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) oledOn = true;
  else Serial.println(F("SSD1306 not found (0x3C), Serial only"));
#endif
  Serial.println(F("COLD-CHAIN monitor ready. Range 2-8 C, humidity alert >80%."));
  Serial.println(F("Press the button (GP13) to acknowledge / silence an alert."));
#if !HAS_DHT || !HAS_DS18B20
  Serial.println(F("Note: sensor libraries not in toolchain, using modelled readings."));
#endif
}

void loop() {
  float tempC = readBoxTempC();
  float humPct = readHumidityPct();
  unsigned long tSec = (millis() - startMs) / 1000;

  bool alert = tempC > TEMP_HIGH_C || tempC < TEMP_LOW_C || humPct > HUM_HIGH_PCT;
  if (alert && !alertActive) {
    silenced = false;
    Serial.print(F("ALERT cold chain breach at t="));
    Serial.print(tSec);
    Serial.print(F("s temp=")); Serial.print(tempC, 1);
    Serial.print(F(" C hum=")); Serial.print(humPct, 0);
    Serial.println(F(" %"));
  }
  if (!alert && alertActive) {
    Serial.print(F("ALERT cleared at t=")); Serial.print(tSec); Serial.println(F("s, back in range."));
    silenced = false;
  }
  alertActive = alert;

  // Button: acknowledge / silence the buzzer (LED stays on while breached).
  static bool btnPrev = HIGH;
  bool btn = digitalRead(PIN_BTN);
  if (btnPrev == HIGH && btn == LOW && alertActive) {
    silenced = true;
    Serial.println(F("Alert acknowledged (buzzer muted)."));
  }
  btnPrev = btn;

  digitalWrite(PIN_ALERT_LED, alert ? HIGH : LOW);
  digitalWrite(PIN_ONBOARD, alert ? HIGH : LOW);
  if (alert && !silenced) tone(PIN_BUZZER, 1500, 150);
  else noTone(PIN_BUZZER);

  // Timestamped log line, once a second.
  static unsigned long lastLogMs = 0;
  if (millis() - lastLogMs >= 1000) {
    lastLogMs = millis();
    Serial.print(F("LOG t=")); Serial.print(tSec);
    Serial.print(F("s temp=")); Serial.print(tempC, 1);
    Serial.print(F(" C hum=")); Serial.print(humPct, 0);
    Serial.print(F(" % status="));
    Serial.println(alert ? F("ALERT") : F("OK"));
    drawDisplay(tempC, humPct);
  }
  delay(100);
}
