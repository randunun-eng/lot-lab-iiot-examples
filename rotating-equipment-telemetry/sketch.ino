// LOT Virtual Lab — Rotating-Equipment Telemetry
// Board: esp32s3 — ESP32-S3 DevKit (ws-qemu-esp32s3)
// Sensors: MPU6050 6-axis IMU (I2C 0x68, SDA GPIO8, SCL GPIO9) read via
//          raw Wire registers — no Adafruit_MPU6050 library in the lab
//          toolchain, so the driver below is self-contained.
//          HC-SR04 ultrasonic (TRIG GPIO16, ECHO GPIO17) as a tachometer:
//          the echo interval of a passing marker gives RPM.
//          Potentiometer (SIG GPIO1) sets the simulated load 0-100%.
// Alerts: buzzer GPIO4 on vibration threshold, LED GPIO2 on alert.
// Display: SSD1306 128x64 I2C OLED, 0x3C (shared I2C bus, SDA GPIO8,
//          SCL GPIO9). Serial 115200: MQTT-style telemetry lines
//          "iot/telemetry <json>" every 2 s, plus ALERT lines.
// No personal data, credentials or keys anywhere in this code.
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

#define MPU_ADDR 0x68
const uint8_t SDA_PIN = 8;
const uint8_t SCL_PIN = 9;
const uint8_t TRIG_PIN = 16;
const uint8_t ECHO_PIN = 17;
const uint8_t POT_PIN = 1;    // analog, simulated load 0-100%
const uint8_t BUZZER_PIN = 4;
const uint8_t LED_PIN = 2;

const float VIB_WARN_G = 0.8;   // vibration magnitude above this = warn
const float VIB_ALERT_G = 1.5;  // above this = alert + buzzer
const unsigned long READ_MS = 2000;

float vibG = 0;
int rpm = 0;
int loadPct = 0;
bool alertActive = false;
unsigned long lastRead = 0;
unsigned long lastPulse = 0;
int pulseCount = 0;
unsigned long pulseWindowStart = 0;

int16_t mpuReadReg16(uint8_t reg) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, 2);
  int16_t v = 0;
  if (Wire.available() >= 2) v = (Wire.read() << 8) | Wire.read();
  return v;
}

bool mpuBegin() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);  // PWR_MGMT_1
  Wire.write(0x00);  // wake up
  return Wire.endTransmission() == 0;
}

// Vibration = magnitude of the dynamic acceleration vector, with the
// 1 g gravity component removed (clamped at 0).
float readVibration() {
  int16_t ax = mpuReadReg16(0x3B);
  int16_t ay = mpuReadReg16(0x3D);
  int16_t az = mpuReadReg16(0x3F);
  float gx = ax / 16384.0f, gy = ay / 16384.0f, gz = az / 16384.0f;
  float mag = sqrtf(gx * gx + gy * gy + gz * gz);
  float dyn = fabsf(mag - 1.0f);
  return dyn;
}

// RPM from HC-SR04: trigger a ping, use the echo duration as the time
// for one marker pass. In the HAL the echo time is simulated; on real
// hardware a reflective marker on the shaft gives one pulse per rev.
int readRpm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long us = pulseIn(ECHO_PIN, HIGH, 30000);
  if (us <= 0) return 0;
  // Marker pass period ~ echo time; scale to RPM. Clamped to a sane range.
  long periodMs = us / 1000 + 10;
  int r = (int)(60000L / periodMs);
  if (r > 3600) r = 3600;
  return r;
}

void showDisplay() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("ROTATING EQUIP");
  display.drawLine(0, 9, 128, 9, SSD1306_WHITE);
  display.setCursor(0, 14);
  display.print("Vib: ");
  display.print(vibG, 2);
  display.print(" g");
  display.setCursor(0, 26);
  display.print("RPM: ");
  display.print(rpm);
  display.setCursor(0, 38);
  display.print("Load: ");
  display.print(loadPct);
  display.print("%");
  display.setCursor(0, 50);
  if (alertActive) display.print("ALERT! CHECK BEARING");
  else if (vibG > VIB_WARN_G) display.print("WARN: vibration high");
  else display.print("OK");
  display.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(LED_PIN, LOW);
  Wire.begin(SDA_PIN, SCL_PIN);
  if (!mpuBegin()) Serial.println("MPU6050 not found (0x68) — vibration will read 0");
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("SSD1306 not found (0x3C)");
  }
  pulseWindowStart = millis();
  showDisplay();
  Serial.println("ROTATING-TELEMETRY ready. MPU6050 0x68, HC-SR04 TRIG 16 ECHO 17, pot load GPIO1, buzzer GPIO4");
}

void loop() {
  if (millis() - lastRead >= READ_MS) {
    lastRead = millis();
    vibG = readVibration();
    rpm = readRpm();
    int pot = analogRead(POT_PIN);
    loadPct = map(pot, 0, 4095, 0, 100);
    bool alert = vibG > VIB_ALERT_G;
    if (alert && !alertActive) {
      Serial.print("ALERT vibration_g=");
      Serial.print(vibG, 2);
      Serial.println(" exceeds 1.5g — inspect bearing");
    }
    alertActive = alert;
    digitalWrite(BUZZER_PIN, alertActive ? HIGH : LOW);
    digitalWrite(LED_PIN, alertActive ? HIGH : LOW);
    // MQTT-style telemetry line (centralised collector format).
    Serial.print("iot/telemetry {\"device\":\"rotating-1\",\"vib_g\":");
    Serial.print(vibG, 2);
    Serial.print(",\"rpm\":");
    Serial.print(rpm);
    Serial.print(",\"load_pct\":");
    Serial.print(loadPct);
    Serial.print(",\"alert\":");
    Serial.print(alertActive ? 1 : 0);
    Serial.println("}");
    showDisplay();
  }
  delay(50);
}
