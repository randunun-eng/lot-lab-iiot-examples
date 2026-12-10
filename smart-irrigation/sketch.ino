// LOT Virtual Lab — Smart Irrigation / Agriculture
// Board: uno — Arduino Uno (ATmega328P, avr8js)
// Sensors: soil-moisture (AO A0, DO D3), DHT22 (data D4)
// Actuator: servo on D9 as the irrigation valve (0 = closed, 90 = open),
//           LED on D7 as the pump indicator.
// Control: pushbutton D2 (INPUT_PULLUP) = manual override toggle.
// Display: LCD 16x2 I2C, 0x27 (SDA A4, SCL A5). Serial 115200.
// Logic: soil dry (AO > 600) AND temp < 40 C -> open valve. Soil wet
// (AO < 400) -> close. DHT fault (NaN) -> valve closed, alarm on LCD.
// Manual override toggles forced watering for 10 s, then returns to auto.
#include <Wire.h>
#include <DHT.h>
#include <LiquidCrystal_I2C.h>

#define DHT_PIN 4
#define DHT_TYPE DHT22
DHT dht(DHT_PIN, DHT_TYPE);
LiquidCrystal_I2C lcd(0x27, 16, 2);
// NOTE: Servo.h is not in the lab toolchain for Uno, so the valve servo
// is driven with manual 50 Hz PWM below (600 us = closed 0 deg,
// 1500 us = open 90 deg). Same wiring, same behaviour, no library.

const uint8_t SOIL_AO = A0;
const uint8_t SOIL_DO = 3;   // digital dry flag from the sensor module
const uint8_t BTN_PIN = 2;   // manual override, to GND, INPUT_PULLUP
const uint8_t VALVE_PIN = 9; // servo
const uint8_t PUMP_LED = 7;  // pump indicator

const int SOIL_DRY = 600;    // AO above this = dry, water
const int SOIL_WET = 400;    // AO below this = wet, stop
const float TEMP_MAX_C = 40.0;
const unsigned long OVERRIDE_MS = 10000;
const unsigned long READ_MS = 2000;

bool watering = false;
bool manualOverride = false;
unsigned long overrideUntil = 0;
unsigned long lastRead = 0;
unsigned long lastBtn = 0;
bool lastBtnState = HIGH;
unsigned long lastServoPulse = 0;

void setValve(bool open) {
  watering = open;
  digitalWrite(PUMP_LED, open ? HIGH : LOW);
}

// Manual 50 Hz servo pulse: call often from loop().
void servoTick() {
  if (millis() - lastServoPulse < 20) return;
  lastServoPulse = millis();
  digitalWrite(VALVE_PIN, HIGH);
  delayMicroseconds(watering ? 1500 : 600);
  digitalWrite(VALVE_PIN, LOW);
}

void showLcd(int soil, float temp, float hum, bool dhtOk) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Soil:");
  lcd.print(soil);
  lcd.print(dhtOk ? " T:" : " T:--");
  if (dhtOk) { lcd.print(temp, 0); lcd.print("C"); }
  lcd.setCursor(0, 1);
  if (!dhtOk) {
    lcd.print("DHT FAULT");
  } else {
    lcd.print("H:");
    lcd.print(hum, 0);
    lcd.print("% ");
    lcd.print(watering ? "WATERING" : "IDLE");
    if (manualOverride) lcd.print(" MAN");
  }
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  pinMode(VALVE_PIN, OUTPUT);
  pinMode(SOIL_DO, INPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);
  pinMode(PUMP_LED, OUTPUT);
  setValve(false);
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Smart Irrigation");
  lcd.setCursor(0, 1);
  lcd.print("Starting...");
  Serial.println("IRRIGATION ready. Soil AO A0, DHT22 D4, valve servo D9, override btn D2");
  delay(1000);
}

void loop() {
  servoTick();
  // Manual override button, debounced, edge-triggered.
  bool btn = digitalRead(BTN_PIN);
  if (btn == LOW && lastBtnState == HIGH && millis() - lastBtn > 200) {
    lastBtn = millis();
    manualOverride = !manualOverride;
    overrideUntil = millis() + OVERRIDE_MS;
    Serial.print("MANUAL OVERRIDE ");
    Serial.println(manualOverride ? "ON 10s" : "OFF");
  }
  lastBtnState = btn;
  if (manualOverride && millis() > overrideUntil) {
    manualOverride = false;
    Serial.println("MANUAL OVERRIDE expired, back to AUTO");
  }

  if (millis() - lastRead >= READ_MS) {
    lastRead = millis();
    int soil = analogRead(SOIL_AO);
    bool soilDryFlag = digitalRead(SOIL_DO) == HIGH;
    float temp = dht.readTemperature();
    float hum = dht.readHumidity();
    bool dhtOk = !isnan(temp) && !isnan(hum);

    bool wantWater;
    if (manualOverride) {
      wantWater = true;
    } else if (!dhtOk) {
      wantWater = false;  // sensor fault: fail safe, do not water blind
    } else if (temp >= TEMP_MAX_C) {
      wantWater = false;  // too hot: do not water in peak heat
    } else if (watering) {
      wantWater = soil > SOIL_WET;  // keep watering until wet
    } else {
      wantWater = soil > SOIL_DRY || soilDryFlag;
    }
    if (wantWater != watering) {
      setValve(wantWater);
      Serial.print("VALVE ");
      Serial.println(wantWater ? "OPEN" : "CLOSED");
    }

    Serial.print("TELEMETRY soil=");
    Serial.print(soil);
    Serial.print(" dry_flag=");
    Serial.print(soilDryFlag ? 1 : 0);
    if (dhtOk) {
      Serial.print(" temp_c=");
      Serial.print(temp, 1);
      Serial.print(" humidity=");
      Serial.print(hum, 1);
    } else {
      Serial.print(" dht=fault");
    }
    Serial.print(" watering=");
    Serial.print(watering ? 1 : 0);
    Serial.print(" mode=");
    Serial.println(manualOverride ? "MANUAL" : "AUTO");
    showLcd(soil, temp, hum, dhtOk);
  }
  delay(50);
}
