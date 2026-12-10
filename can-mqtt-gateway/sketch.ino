// CAN-to-Ethernet/MQTT gateway — LOT Virtual Lab (lab.lot.lk)
// Board: esp32 (ESP32 DevKit V1) | Serial 115200
// What it does: receives CAN-bus telemetry frames (vehicle / generator /
// industrial equipment: RPM, coolant temperature, battery voltage) and
// converts each one into an MQTT-style publish line, as a gateway would
// forward it to a broker / dashboard over Ethernet.
//
// Frames are SIMULATED in firmware (no real CAN transceiver library is
// needed, so this compiles in the lab HAL): one frame every 500 ms, cycling
// through engine RPM, temperature, and battery voltage. You can also inject
// your own frame over Serial, one line:  CAN 0x100 2450
//   CAN <id-hex> <value>   e.g. CAN 0x101 92   (temperature 92 C)
// The gateway maps the CAN id to an MQTT topic and publishes it.
//   0x100 -> lot/can/engine/rpm        (0-6000 rpm)
//   0x101 -> lot/can/engine/temp       (-40 to 150 C)
//   0x102 -> lot/can/battery/voltage  (0-30 V)
// Anything else -> lot/can/unknown/<id>
//
// Wiring (see circuit.json):
//   SSD1306 OLED 128x64, 0x3C: SDA GPIO21, SCL GPIO22, VCC 3V3, GND
//   LED (green) -> GPIO2: blinks on every frame received
//   Pushbutton -> GPIO33 to GND (INPUT_PULLUP): press to send one manual frame
// No credentials, keys, or personal data anywhere in this sketch.
// A real deployment would add WiFi/Ethernet + an MQTT client with a broker
// address from the site config — deliberately not included here.

#if __has_include(<Adafruit_SSD1306.h>) && __has_include(<Adafruit_GFX.h>) && __has_include(<Wire.h>)
  #define HAS_OLED 1
  #include <Wire.h>
  #include <Adafruit_GFX.h>
  #include <Adafruit_SSD1306.h>
  Adafruit_SSD1306 display(128, 64, &Wire, -1);
#else
  #define HAS_OLED 0
#endif

const int PIN_LED = 2;
const int PIN_BTN = 33;

int rpm = 0;
int tempC = 0;
float battV = 0.0f;
unsigned long framesRx = 0;
unsigned long lastFrameMs = 0;
unsigned long lastSimMs = 0;
int simStep = 0;
bool oledOn = false;

const char* topicFor(uint16_t id, char* buf, size_t n) {
  if (id == 0x100) return "lot/can/engine/rpm";
  if (id == 0x101) return "lot/can/engine/temp";
  if (id == 0x102) return "lot/can/battery/voltage";
  snprintf(buf, n, "lot/can/unknown/0x%03X", id);
  return buf;
}

void publishFrame(uint16_t id, long value) {
  char topicBuf[40];
  const char* topic = topicFor(id, topicBuf, sizeof(topicBuf));
  framesRx++;
  digitalWrite(PIN_LED, HIGH);
  lastFrameMs = millis();

  // Update the latest known state for the display.
  if (id == 0x100) rpm = (int)value;
  else if (id == 0x101) tempC = (int)value;
  else if (id == 0x102) battV = (float)value / 100.0f;  // value in centivolts

  Serial.print(F("MQTT pub "));
  Serial.print(topic);
  Serial.print(F(" "));
  if (id == 0x102) { Serial.print(battV, 2); Serial.println(F(" V")); }
  else { Serial.print(value); Serial.println(); }
  Serial.print(F("CAN rx id=0x"));
  Serial.print(id, HEX);
  Serial.print(F(" value=")); Serial.print(value);
  Serial.print(F(" frames=")); Serial.println(framesRx);
  drawDisplay();
}

void drawDisplay() {
#if HAS_OLED
  if (!oledOn) return;
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(F("CAN -> MQTT gateway"));
  display.print(F("RPM:  ")); display.println(rpm);
  display.print(F("Temp: ")); display.print(tempC); display.println(F(" C"));
  display.print(F("Batt: ")); display.print(battV, 2); display.println(F(" V"));
  display.print(F("Frames: ")); display.println((long)framesRx);
  display.display();
#endif
}

// One simulated CAN frame, cycling RPM -> temp -> battery.
void simulatedFrame() {
  simStep = (simStep + 1) % 3;
  if (simStep == 0) {
    // Engine revs between 900 and 4200 rpm.
    long v = 900 + (millis() / 500 % 34) * 100;
    publishFrame(0x100, v);
  } else if (simStep == 1) {
    publishFrame(0x101, 78 + (millis() / 2000 % 12));
  } else {
    // Battery 12.4-14.2 V, in centivolts.
    publishFrame(0x102, 1240 + (millis() / 1500 % 19) * 10);
  }
}

void handleSerialInput() {
  if (!Serial.available()) return;
  String line = Serial.readStringUntil('\n');
  line.trim();
  if (!line.startsWith("CAN ")) return;
  // Format: CAN 0x100 2450
  int sp1 = line.indexOf(' ');
  int sp2 = line.indexOf(' ', sp1 + 1);
  if (sp1 < 0 || sp2 < 0) return;
  String idStr = line.substring(sp1 + 1, sp2);
  long value = line.substring(sp2 + 1).toInt();
  uint16_t id = (uint16_t)strtoul(idStr.c_str(), nullptr, 16);
  publishFrame(id, value);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BTN, INPUT_PULLUP);
  digitalWrite(PIN_LED, LOW);
#if HAS_OLED
  if (display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) oledOn = true;
  else Serial.println(F("SSD1306 not found (0x3C), Serial only"));
#endif
  Serial.println(F("CAN-MQTT gateway ready. Simulated frames every 500 ms."));
  Serial.println(F("Inject a frame: CAN 0x100 2450  (id hex, value decimal)"));
  Serial.println(F("Topics: lot/can/engine/rpm, lot/can/engine/temp, lot/can/battery/voltage"));
  drawDisplay();
}

void loop() {
  unsigned long now = millis();
  handleSerialInput();
  if (now - lastSimMs >= 500) {
    lastSimMs = now;
    simulatedFrame();
  }
  // Button: one manual RPM frame per press.
  static bool btnPrev = HIGH;
  bool btn = digitalRead(PIN_BTN);
  if (btnPrev == HIGH && btn == LOW) publishFrame(0x100, 3000);
  btnPrev = btn;
  // LED off 120 ms after a frame.
  if (digitalRead(PIN_LED) == HIGH && now - lastFrameMs > 120) {
    digitalWrite(PIN_LED, LOW);
  }
  delay(20);
}
