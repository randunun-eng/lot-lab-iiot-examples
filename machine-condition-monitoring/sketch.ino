// LOT Virtual Lab — Machine Condition Monitoring (ESP32-S3)
// Board: esp32s3 (ESP32-S3 DevKit) | MPU6050 I2C 0x68 (Wire SDA GPIO8, SCL GPIO9)
// DS18B20 1-Wire on GPIO5 (minimal bit-bang driver below; falls back to the
// MPU6050 internal temperature if the DS18B20 does not answer) | SSD1306
// 128x64 OLED 0x3C on the same I2C bus | Potentiometer on GPIO1 (ADC) as a
// simulated current sensor 0-10 A | Buzzer GPIO4 | LED GPIO2
// Vibration: 20-sample accel RMS, WARN > 1.5 g, ALARM > 2.5 g.
// Temp: WARN > 60 C, ALARM > 75 C. Current: WARN > 8 A.
// Serial 115200: TELEM vib_rms=.. temp_c=.. current_a=.. state=OK|WARN|ALARM
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

const int DS_PIN = 5;
const int BUZZ_PIN = 4;
const int LED_PIN = 2;
const int POT_PIN = 1;  // ADC1
const uint8_t MPU_ADDR = 0x68;

float vibRms = 0, tempC = 25.0f, currentA = 0;
String state = "OK";
unsigned long lastSample = 0;

// ---- minimal 1-Wire (DS18B20) ----
bool owReset() {
  pinMode(DS_PIN, OUTPUT);
  digitalWrite(DS_PIN, LOW);
  delayMicroseconds(480);
  pinMode(DS_PIN, INPUT_PULLUP);
  delayMicroseconds(70);
  bool presence = digitalRead(DS_PIN) == LOW;
  delayMicroseconds(410);
  return presence;
}
void owWriteBit(bool b) {
  pinMode(DS_PIN, OUTPUT);
  digitalWrite(DS_PIN, LOW);
  if (b) { delayMicroseconds(6); pinMode(DS_PIN, INPUT_PULLUP); delayMicroseconds(64); }
  else { delayMicroseconds(60); pinMode(DS_PIN, INPUT_PULLUP); delayMicroseconds(10); }
}
bool owReadBit() {
  pinMode(DS_PIN, OUTPUT);
  digitalWrite(DS_PIN, LOW);
  delayMicroseconds(6);
  pinMode(DS_PIN, INPUT_PULLUP);
  delayMicroseconds(9);
  bool b = digitalRead(DS_PIN) == HIGH;
  delayMicroseconds(55);
  return b;
}
void owWriteByte(uint8_t v) { for (int i = 0; i < 8; i++) owWriteBit(v & (1 << i)); }
uint8_t owReadByte() { uint8_t v = 0; for (int i = 0; i < 8; i++) if (owReadBit()) v |= (1 << i); return v; }
bool ds18b20Read(float &out) {
  if (!owReset()) return false;
  owWriteByte(0xCC); owWriteByte(0x44);
  delay(100);
  if (!owReset()) return false;
  owWriteByte(0xCC); owWriteByte(0xBE);
  uint8_t lo = owReadByte(), hi = owReadByte();
  int16_t raw = (int16_t)((hi << 8) | lo);
  if (raw == 0x0550 || raw < -550 || raw > 1250) return false;
  out = raw / 16.0f;
  return true;
}
// ---- MPU6050 via Wire ----
int16_t mpuReadReg16(uint8_t reg) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, (uint8_t)2);
  if (Wire.available() < 2) return 0;
  return (int16_t)((Wire.read() << 8) | Wire.read());
}
float mpuTempC() {
  int16_t r = mpuReadReg16(0x41);
  return r / 340.0f + 36.53f;
}
void sample() {
  // Vibration RMS over 20 accel samples
  float sumSq = 0;
  for (int i = 0; i < 20; i++) {
    float ax = mpuReadReg16(0x3B) / 16384.0f;
    float ay = mpuReadReg16(0x3D) / 16384.0f;
    float az = mpuReadReg16(0x3F) / 16384.0f;
    float mag = sqrt(ax * ax + ay * ay + az * az);
    float dev = mag - 1.0f;  // deviation from 1 g at rest
    sumSq += dev * dev;
    delay(5);
  }
  vibRms = sqrt(sumSq / 20.0f);
  float dsTemp;
  if (ds18b20Read(dsTemp)) tempC = dsTemp;
  else tempC = mpuTempC();  // fallback: MPU6050 internal sensor
  currentA = analogRead(POT_PIN) / 4095.0f * 10.0f;

  bool alarm = vibRms > 2.5f || tempC > 75.0f;
  bool warn = vibRms > 1.5f || tempC > 60.0f || currentA > 8.0f;
  state = alarm ? "ALARM" : (warn ? "WARN" : "OK");
  digitalWrite(LED_PIN, alarm ? HIGH : LOW);
  digitalWrite(BUZZ_PIN, alarm ? HIGH : LOW);

  Serial.print("TELEM vib_rms=");
  Serial.print(vibRms, 3);
  Serial.print(" temp_c=");
  Serial.print(tempC, 1);
  Serial.print(" current_a=");
  Serial.print(currentA, 2);
  Serial.print(" state=");
  Serial.println(state);

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("CONDITION MONITOR");
  display.print("VIB ");
  display.print(vibRms, 2);
  display.println(" g rms");
  display.print("TMP ");
  display.print(tempC, 1);
  display.println(" C");
  display.print("CUR ");
  display.print(currentA, 1);
  display.println(" A");
  display.print("STATE: ");
  display.println(state);
  display.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(BUZZ_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  Wire.begin(8, 9);
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B); Wire.write(0);  // wake MPU6050
  Wire.endTransmission();
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("SSD1306 not found (0x3C)");
  }
  Serial.println("Machine condition monitor ready. WARN vib>1.5g temp>60C cur>8A; ALARM vib>2.5g temp>75C.");
}

void loop() {
  if (millis() - lastSample >= 1000) {
    lastSample = millis();
    sample();
  }
  delay(20);
}
