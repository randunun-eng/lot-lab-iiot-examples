// LOT Virtual Lab — Data-center / Environment Monitoring
// Board: esp32 — ESP32 DevKit V1 (ws-qemu-esp32)
// Sensors: DHT22 temp/humidity (GPIO4), BMP280 pressure (I2C 0x76,
//          SDA GPIO21, SCL GPIO22), PIR door/motion (OUT GPIO13)
// Alerts: buzzer GPIO26, LED GPIO2. Thresholds below.
// Display: SSD1306 128x64 I2C OLED, 0x3C (SDA GPIO21, SCL GPIO22).
// Serial 115200: TELEMETRY lines every 2 s, ALERT lines on threshold
// crossing, DOOR lines on PIR rising edge. Local buffering: the last
// 20 readings are kept in a ring buffer and re-printed on 'dump'.
#include <Wire.h>
#include <DHT.h>
#include <Adafruit_BMP280.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
Adafruit_BMP280 bmp;

#define DHT_PIN 4
#define DHT_TYPE DHT22
DHT dht(DHT_PIN, DHT_TYPE);

const uint8_t PIR_PIN = 13;
const uint8_t BUZZER_PIN = 26;
const uint8_t LED_PIN = 2;

const float TEMP_HIGH_C = 30.0;
const float TEMP_CRIT_C = 35.0;
const float HUM_HIGH = 70.0;
const float PRESS_LOW_HPA = 980.0;
const unsigned long READ_MS = 2000;

struct Reading { float temp, hum, press; bool door; };
Reading ring[20];
int ringIdx = 0, ringCount = 0;
bool alertActive = false;
bool lastPir = false;
unsigned long lastRead = 0;

void showDisplay(float temp, float hum, float press, bool door, bool dhtOk, bool bmpOk) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("DATACENTER");
  display.drawLine(0, 9, 128, 9, SSD1306_WHITE);
  display.setCursor(0, 14);
  display.print("T: ");
  if (dhtOk) { display.print(temp, 1); display.print("C"); } else display.print("--");
  display.print("  H: ");
  if (dhtOk) { display.print(hum, 0); display.print("%"); } else display.print("--");
  display.setCursor(0, 26);
  display.print("P: ");
  if (bmpOk) { display.print(press, 0); display.print(" hPa"); } else display.print("--");
  display.setCursor(0, 38);
  display.print("Door: ");
  display.print(door ? "OPEN/MOTION" : "closed");
  display.setCursor(0, 50);
  display.print(alertActive ? "ALERT!" : "OK");
  display.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIR_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(LED_PIN, LOW);
  dht.begin();
  Wire.begin(21, 22);
  if (!bmp.begin(0x76)) Serial.println("BMP280 not found (0x76)");
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("SSD1306 not found (0x3C)");
  }
  showDisplay(0, 0, 0, false, false, false);
  Serial.println("DATACENTER-MONITOR ready. DHT22 GPIO4, BMP280 0x76, PIR GPIO13, buzzer GPIO26, LED GPIO2");
  Serial.println("Send 'dump' over Serial to re-print the buffered readings.");
}

void loop() {
  // Serial command: dump the ring buffer.
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd == "dump") {
      Serial.println("BUFFER-DUMP start");
      for (int i = 0; i < ringCount; i++) {
        int idx = (ringIdx - ringCount + i + 20) % 20;
        Serial.print("  T=");
        Serial.print(ring[idx].temp, 1);
        Serial.print(" H=");
        Serial.print(ring[idx].hum, 0);
        Serial.print(" P=");
        Serial.print(ring[idx].press, 0);
        Serial.print(" door=");
        Serial.println(ring[idx].door ? 1 : 0);
      }
      Serial.println("BUFFER-DUMP end");
    }
  }
  // PIR rising edge = door opened / motion.
  bool pir = digitalRead(PIR_PIN) == HIGH;
  if (pir && !lastPir) {
    Serial.println("DOOR motion detected");
  }
  lastPir = pir;

  if (millis() - lastRead >= READ_MS) {
    lastRead = millis();
    float temp = dht.readTemperature();
    float hum = dht.readHumidity();
    float press = bmp.readPressure() / 100.0f;
    bool dhtOk = !isnan(temp) && !isnan(hum);
    bool bmpOk = press > 100.0f;
    bool alert = false;
    if (dhtOk && temp >= TEMP_HIGH_C) alert = true;
    if (dhtOk && hum >= HUM_HIGH) alert = true;
    if (bmpOk && press < PRESS_LOW_HPA) alert = true;
    if (alert && !alertActive) {
      Serial.print("ALERT ");
      if (dhtOk && temp >= TEMP_CRIT_C) Serial.print("TEMP-CRITICAL ");
      else if (dhtOk && temp >= TEMP_HIGH_C) Serial.print("TEMP-HIGH ");
      if (dhtOk && hum >= HUM_HIGH) Serial.print("HUMIDITY-HIGH ");
      if (bmpOk && press < PRESS_LOW_HPA) Serial.print("PRESSURE-LOW ");
      Serial.println();
    }
    alertActive = alert;
    digitalWrite(BUZZER_PIN, alertActive ? HIGH : LOW);
    digitalWrite(LED_PIN, alertActive ? HIGH : LOW);
    if (dhtOk || bmpOk) {
      ring[ringIdx] = {dhtOk ? temp : 0, dhtOk ? hum : 0, bmpOk ? press : 0, pir};
      ringIdx = (ringIdx + 1) % 20;
      if (ringCount < 20) ringCount++;
    }
    Serial.print("TELEMETRY temp_c=");
    Serial.print(dhtOk ? temp : -999, 1);
    Serial.print(" humidity=");
    Serial.print(dhtOk ? hum : -999, 0);
    Serial.print(" pressure_hpa=");
    Serial.print(bmpOk ? press : -999, 0);
    Serial.print(" door=");
    Serial.print(pir ? 1 : 0);
    Serial.print(" alert=");
    Serial.println(alertActive ? 1 : 0);
    showDisplay(temp, hum, press, pir, dhtOk, bmpOk);
  }
  delay(50);
}
