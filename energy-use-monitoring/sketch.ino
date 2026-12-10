// Energy-use monitoring per machine — LOT Virtual Lab (lab.lot.lk)
// Board: esp32 (ESP32 DevKit V1) | Serial 115200
// What it does: measures one machine's current, accumulates energy (kWh),
// watches the machine temperature, and raises an alert on abnormal patterns
// (sustained over-current, or temperature too high for the load).
//
// Wiring (see circuit.json):
//   Potentiometer (current sensor proxy) SIG -> GPIO34 (ADC), VCC 3V3, GND
//     In a real install this is a CT clamp / ACS712 on the machine feed;
//     in the lab, drag the potentiometer to vary the load 0-10 A.
//   DS18B20 temperature sensor DQ -> GPIO4, VCC 3V3, GND
//   SSD1306 OLED 128x64, 0x3C: SDA GPIO21, SCL GPIO22, VCC 3V3, GND
//   Alert LED (red) -> GPIO2, buzzer -> GPIO26
// No credentials, keys, or personal data anywhere in this sketch.
//
// Current conversion: ADC 0-4095 maps to 0-10 A. Supply is assumed 230 V AC.
// Energy: power (W) integrated over time, kWh = W * hours / 1000.
// Abnormal pattern: current > 8 A for 5 s, or temp > 60 C -> ALERT.

#if __has_include(<Adafruit_SSD1306.h>) && __has_include(<Adafruit_GFX.h>) && __has_include(<Wire.h>)
  #define HAS_OLED 1
  #include <Wire.h>
  #include <Adafruit_GFX.h>
  #include <Adafruit_SSD1306.h>
  Adafruit_SSD1306 display(128, 64, &Wire, -1);
#else
  #define HAS_OLED 0
#endif

#if __has_include(<OneWire.h>) && __has_include(<DallasTemperature.h>)
  #define HAS_DS18B20 1
  #include <OneWire.h>
  #include <DallasTemperature.h>
  OneWire oneWire(4);
  DallasTemperature ds18b20(&oneWire);
#else
  #define HAS_DS18B20 0
#endif

const int PIN_CURRENT = 34;   // ADC, potentiometer SIG
const int PIN_TEMP    = 4;    // DS18B20 DQ
const int PIN_LED     = 2;    // alert LED
const int PIN_BUZZER  = 26;   // alert buzzer
const float SUPPLY_V  = 230.0f;
const float MAX_CURRENT_A = 10.0f;
const float ALERT_CURRENT_A = 8.0f;
const float ALERT_TEMP_C = 60.0f;

float energyKwh = 0.0f;
unsigned long lastSampleMs = 0;
unsigned long overCurrentSinceMs = 0;
bool alertActive = false;
bool oledOn = false;

float readCurrentA() {
  int raw = analogRead(PIN_CURRENT);          // 0-4095 on ESP32
  return (float)raw / 4095.0f * MAX_CURRENT_A;
}

float readTempC(float currentA) {
#if HAS_DS18B20
  ds18b20.requestTemperatures();
  float t = ds18b20.getTempCByIndex(0);
  if (t > -55.0f && t < 125.0f) return t;
  return 25.0f;
#else
  // Lab HAL fallback: no OneWire library in the toolchain, so model the
  // machine temperature from its load. Real hardware uses the DS18B20 above.
  // 30 C idle, +2.5 C per amp, slow drift so the trace is not flat.
  float drift = 2.0f * sin((float)millis() / 60000.0f);
  return 30.0f + currentA * 2.5f + drift;
#endif
}

void drawDisplay(float currentA, float powerW, float tempC) {
#if HAS_OLED
  if (!oledOn) return;
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(F("ENERGY  machine-1"));
  display.print(F("I: ")); display.print(currentA, 1); display.println(F(" A"));
  display.print(F("P: ")); display.print((int)powerW); display.println(F(" W"));
  display.print(F("E: ")); display.print(energyKwh, 3); display.println(F(" kWh"));
  display.print(F("T: ")); display.print(tempC, 1); display.println(F(" C"));
  display.print(F("Status: "));
  display.println(alertActive ? F("ALERT") : F("OK"));
  display.display();
#endif
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_LED, LOW);
#if HAS_DS18B20
  ds18b20.begin();
#endif
#if HAS_OLED
  if (display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) oledOn = true;
  else Serial.println(F("SSD1306 not found (0x3C), Serial only"));
#endif
  lastSampleMs = millis();
  Serial.println(F("ENERGY monitor ready. Machine: compressor-1, 230 V, 0-10 A."));
  Serial.println(F("Drag the potentiometer to vary load. Alert above 8 A or 60 C."));
}

void loop() {
  unsigned long now = millis();
  float dtHours = (float)(now - lastSampleMs) / 3600000.0f;
  lastSampleMs = now;

  float currentA = readCurrentA();
  float powerW = SUPPLY_V * currentA;
  energyKwh += powerW * dtHours / 1000.0f;
  float tempC = readTempC(currentA);

  // Abnormal-pattern detection: sustained over-current.
  if (currentA > ALERT_CURRENT_A) {
    if (overCurrentSinceMs == 0) overCurrentSinceMs = now;
  } else {
    overCurrentSinceMs = 0;
  }
  bool overCurrent = overCurrentSinceMs != 0 && (now - overCurrentSinceMs > 5000);
  bool overTemp = tempC > ALERT_TEMP_C;
  bool alert = overCurrent || overTemp;

  if (alert && !alertActive) {
    Serial.print(F("ALERT abnormal pattern: "));
    if (overCurrent) Serial.print(F("over-current "));
    if (overTemp) Serial.print(F("over-temp "));
    Serial.print(F("I=")); Serial.print(currentA, 1);
    Serial.print(F(" A T=")); Serial.print(tempC, 1);
    Serial.println(F(" C"));
  }
  if (!alert && alertActive) Serial.println(F("ALERT cleared, back to normal."));
  alertActive = alert;
  digitalWrite(PIN_LED, alert ? HIGH : LOW);
  if (alert) tone(PIN_BUZZER, 1200, 100);

  // Per-machine energy line, once a second.
  static unsigned long lastReportMs = 0;
  if (now - lastReportMs >= 1000) {
    lastReportMs = now;
    Serial.print(F("ENERGY machine=compressor-1 current="));
    Serial.print(currentA, 2);
    Serial.print(F(" A power=")); Serial.print((int)powerW);
    Serial.print(F(" W energy=")); Serial.print(energyKwh, 4);
    Serial.print(F(" kWh temp=")); Serial.print(tempC, 1);
    Serial.print(F(" C status=")); Serial.println(alert ? F("ALERT") : F("OK"));
    drawDisplay(currentA, powerW, tempC);
  }
  delay(100);
}
