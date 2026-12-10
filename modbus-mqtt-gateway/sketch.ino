// LOT Virtual Lab — Modbus RTU to MQTT Gateway (ESP32)
// Board: esp32 (ESP32 DevKit V1) | Display: SSD1306 128x64 I2C OLED 0x3C
// (SDA GPIO21, SCL GPIO22) | LED: GPIO2 (publish blink) | Button: GPIO4 (manual publish)
// No WiFi/MQTT library is used: the gateway logic is simulated so it
// compiles and runs in the lab HAL. On real hardware, replace the
// simulated Modbus register block with ModbusMaster reads over Serial2
// (RS-485) and the Serial "MQTT PUB" lines with a real PubSubClient publish.
// Registers (slave 1, holding regs 0..5):
//   0 temp x10, 1 voltage x10, 2 current x100, 3 power W, 4 energy Wh, 5 status
// Serial 115200: "MODBUS RTU READ ..." then "MQTT PUB lot/factory/meter1/..."
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

const int LED_PIN = 2;
const int BTN_PIN = 4;
const unsigned long PUB_MS = 2000;

uint16_t regs[6] = {246, 2310, 512, 1180, 0, 1};
unsigned long lastPub = 0;
unsigned long energyWh = 0;
int pubCount = 0;

void modbusRead() {
  // Simulated walk: temperature drifts slowly, load varies with time.
  float t = 24.6f + 1.5f * sin(millis() / 60000.0f);
  float v = 231.0f + 2.0f * sin(millis() / 30000.0f);
  float a = 5.1f + 1.2f * sin(millis() / 15000.0f);
  if (a < 0.5f) a = 0.5f;
  regs[0] = (uint16_t)(t * 10);
  regs[1] = (uint16_t)(v * 10);
  regs[2] = (uint16_t)(a * 100);
  regs[3] = (uint16_t)(v * a);
  regs[4] = (uint16_t)(energyWh & 0xFFFF);
  regs[5] = 1;  // status: running
  Serial.print("MODBUS RTU READ slave=1 reg=0..5 OK temp=");
  Serial.print(t, 1);
  Serial.print("C V=");
  Serial.print(v, 1);
  Serial.print(" I=");
  Serial.println(a, 2);
}

void mqttPublish() {
  float t = regs[0] / 10.0f, v = regs[1] / 10.0f, a = regs[2] / 100.0f;
  float p = regs[3];
  energyWh += (unsigned long)(p * PUB_MS / 3600000.0f) + 1;
  pubCount++;
  digitalWrite(LED_PIN, HIGH);
  Serial.println("MQTT PUB lot/factory/meter1/temperature " + String(t, 1));
  Serial.println("MQTT PUB lot/factory/meter1/voltage " + String(v, 1));
  Serial.println("MQTT PUB lot/factory/meter1/current " + String(a, 2));
  Serial.println("MQTT PUB lot/factory/meter1/power " + String((int)p));
  Serial.print("MQTT PUB lot/factory/meter1 {\"temp_c\":");
  Serial.print(t, 1);
  Serial.print(",\"voltage_v\":");
  Serial.print(v, 1);
  Serial.print(",\"current_a\":");
  Serial.print(a, 2);
  Serial.print(",\"power_w\":");
  Serial.print((int)p);
  Serial.print(",\"energy_wh\":");
  Serial.print(energyWh);
  Serial.println("}");
  delay(60);
  digitalWrite(LED_PIN, LOW);
}

void drawStatus() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("MODBUS->MQTT GW");
  display.print("T ");
  display.print(regs[0] / 10.0f, 1);
  display.print("C  V ");
  display.println(regs[1] / 10.0f, 1);
  display.print("P ");
  display.print(regs[3]);
  display.print("W  E ");
  display.print(energyWh);
  display.println("Wh");
  display.print("PUB #");
  display.print(pubCount);
  display.print("  slave 1 OK");
  display.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);
  Wire.begin(21, 22);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("SSD1306 not found (0x3C)");
  }
  drawStatus();
  Serial.println("MODBUS-MQTT gateway ready. PUB every 2s, GPIO4=manual publish.");
}

void loop() {
  bool manual = digitalRead(BTN_PIN) == LOW;
  if (manual || millis() - lastPub >= PUB_MS) {
    lastPub = millis();
    modbusRead();
    mqttPublish();
    drawStatus();
  }
  delay(50);
}
