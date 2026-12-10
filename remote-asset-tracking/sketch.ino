// LOT Virtual Lab — Remote Asset Tracking (BLE tag scanner, simulated)
// Board: esp32c3 — ESP32-C3 DevKit (RISC-V, ws-qemu-riscv)
// Display: SSD1306 128x64 I2C OLED, 0x3C (SDA GPIO4, SCL GPIO5)
// LED: GPIO8 — on when a known tag is in range.
// No real BLE library is used: the lab HAL has no BLE radio, so scans are
// simulated from a known-tag table with realistic RSSI drift. The scan
// logic, nearest-tag selection, lost-tag timeout and Serial telemetry are
// exactly what a real BLE scanner (NimBLE) would run — swap the
// simulateScan() body for a real scan callback on hardware.
// Serial (115200): SCAN, TAG, LOST, and NEAREST lines, MQTT-style.
// Tags are workshop assets only — no personal data, no IDs beyond the
// asset tags below.
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

const uint8_t LED_PIN = 8;      // status LED, HIGH = known tag in range
const uint8_t SDA_PIN = 4;
const uint8_t SCL_PIN = 5;

struct Tag {
  const char* id;       // BLE tag ID (asset tag, not a person)
  const char* asset;    // what it is attached to
  int baseRssi;         // dBm at ~1 m
  unsigned long lastSeen;
  int rssi;
  bool present;
};

// Known tags — edit this table to register a new asset.
Tag tags[] = {
  {"TAG-A1", "Drill",      -58, 0, -99, false},
  {"TAG-B2", "Oscilloscope",-66, 0, -99, false},
  {"TAG-C3", "3D Printer", -72, 0, -99, false},
  {"TAG-D4", "Tool Cart",  -80, 0, -99, false},
};
const int TAG_COUNT = sizeof(tags) / sizeof(tags[0]);
const unsigned long LOST_AFTER_MS = 15000;  // tag lost if unseen 15 s
const int RSSI_NEAR = -70;                  // nearer than this = in range

unsigned long lastScan = 0;
int nearestIdx = -1;

void showDisplay() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("ASSET TRACKER");
  display.drawLine(0, 9, 128, 9, SSD1306_WHITE);
  if (nearestIdx >= 0 && tags[nearestIdx].present) {
    display.setCursor(0, 14);
    display.print("NEAREST:");
    display.setCursor(0, 24);
    display.print(tags[nearestIdx].id);
    display.print(" ");
    display.print(tags[nearestIdx].asset);
    display.setCursor(0, 36);
    display.print("RSSI ");
    display.print(tags[nearestIdx].rssi);
    display.print(" dBm");
    int bars = map(constrain(tags[nearestIdx].rssi, -90, -40), -90, -40, 0, 5);
    for (int i = 0; i < 5; i++) {
      if (i < bars) display.fillRect(100 + i * 5, 36 - i * 3, 3, 4 + i * 3, SSD1306_WHITE);
      else display.drawRect(100 + i * 5, 36 - i * 3, 3, 4 + i * 3, SSD1306_WHITE);
    }
  } else {
    display.setCursor(0, 24);
    display.println("No tag in range");
  }
  display.setCursor(0, 54);
  display.print("Seen: ");
  int seen = 0;
  for (int i = 0; i < TAG_COUNT; i++) if (tags[i].present) seen++;
  display.print(seen);
  display.print("/");
  display.print(TAG_COUNT);
  display.display();
}

// Simulated scan: each tag is "heard" with probability depending on its
// base RSSI, with +/-4 dBm drift. On real hardware replace with a BLE scan.
void simulateScan() {
  for (int i = 0; i < TAG_COUNT; i++) {
    int heardChance = map(constrain(tags[i].baseRssi, -90, -50), -90, -50, 30, 95);
    if (random(0, 100) < heardChance) {
      tags[i].rssi = tags[i].baseRssi + random(-4, 5);
      tags[i].lastSeen = millis();
      if (!tags[i].present) {
        tags[i].present = true;
        Serial.print("TAG FOUND ");
        Serial.print(tags[i].id);
        Serial.print(" ");
        Serial.print(tags[i].asset);
        Serial.print(" rssi=");
        Serial.println(tags[i].rssi);
      }
      Serial.print("SCAN ");
      Serial.print(tags[i].id);
      Serial.print(" rssi=");
      Serial.println(tags[i].rssi);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  Wire.begin(SDA_PIN, SCL_PIN);
  randomSeed(analogRead(0));
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("SSD1306 not found (0x3C)");
  }
  showDisplay();
  Serial.println("ASSET-TRACKER ready. Tags: TAG-A1 Drill, TAG-B2 Oscilloscope, TAG-C3 3D Printer, TAG-D4 Tool Cart");
}

void loop() {
  if (millis() - lastScan >= 2000) {
    lastScan = millis();
    simulateScan();
    // Lost-tag timeout + nearest-tag selection.
    nearestIdx = -1;
    int bestRssi = -100;
    for (int i = 0; i < TAG_COUNT; i++) {
      if (tags[i].present && millis() - tags[i].lastSeen > LOST_AFTER_MS) {
        tags[i].present = false;
        Serial.print("TAG LOST ");
        Serial.println(tags[i].id);
      }
      if (tags[i].present && tags[i].rssi > bestRssi) {
        bestRssi = tags[i].rssi;
        nearestIdx = i;
      }
    }
    bool inRange = (nearestIdx >= 0 && tags[nearestIdx].rssi > RSSI_NEAR);
    digitalWrite(LED_PIN, inRange ? HIGH : LOW);
    if (nearestIdx >= 0) {
      Serial.print("NEAREST ");
      Serial.print(tags[nearestIdx].id);
      Serial.print(" rssi=");
      Serial.print(tags[nearestIdx].rssi);
      Serial.print(" in_range=");
      Serial.println(inRange ? "1" : "0");
    }
    showDisplay();
  }
  delay(50);
}
