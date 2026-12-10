// LOT Virtual Lab — Compressor Runtime / Fault Logger (Arduino Uno)
// Board: uno (ATmega328P) | DS18B20 1-Wire on D2 (minimal bit-bang driver
// below; reports F02 if the sensor does not answer) | LCD 16x2 I2C 0x27
// (SDA A4, SCL A5) | Fault LED D7 via 220 ohm | Pushbutton D3 to GND
// (INPUT_PULLUP) to acknowledge / reset a fault.
// Compressor cycle (simulated load): RUN 45 s, IDLE 15 s, repeating.
// Temperature rises while running, falls while idle.
// Faults: F01 over-temperature > 70 C, F02 DS18B20 no response,
//         F03 service due after 3600 s total runtime.
// Serial 9600: LOG lines every 5 s + FAULT / ACK lines.
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

const int DS_PIN = 2;
const int LED_PIN = 7;
const int BTN_PIN = 3;
const unsigned long RUN_MS = 45000;
const unsigned long IDLE_MS = 15000;
const unsigned long LOG_MS = 5000;
const unsigned long SERVICE_S = 3600;

float tempC = 25.0f;
bool sensorOk = true;
bool running = true;
unsigned long cycleStart = 0, lastLog = 0, lastBtn = 0;
unsigned long runSeconds = 0, totalSeconds = 0;
String fault = "";
bool faultAcked = false;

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
  if (raw < -550 || raw > 1250) return false;
  out = raw / 16.0f;
  return true;
}

void drawLcd() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("T:");
  lcd.print(tempC, 1);
  lcd.print("C ");
  lcd.print(running ? "RUN " : "IDLE");
  lcd.print(runSeconds / 60);
  lcd.print(":");
  if (runSeconds % 60 < 10) lcd.print("0");
  lcd.print(runSeconds % 60);
  lcd.setCursor(0, 1);
  if (fault == "") lcd.print("OK  total ");
  else { lcd.print(fault); lcd.print(" "); }
  lcd.print(totalSeconds / 3600);
  lcd.print("h");
  if (faultAcked && fault != "") lcd.print(" ACK");
}

void setup() {
  Serial.begin(9600);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);
  lcd.init();
  lcd.backlight();
  cycleStart = millis();
  drawLcd();
  Serial.println("Compressor runtime logger ready. D3=ack/reset fault. F01 overtemp>70C, F02 sensor, F03 service 3600s.");
}

void loop() {
  unsigned long now = millis();
  // Compressor cycle
  unsigned long phase = (now - cycleStart) % (RUN_MS + IDLE_MS);
  running = phase < RUN_MS;
  if (running) { runSeconds++; totalSeconds++; }
  // Temperature model: rises while running, falls while idle; sensor overrides when present
  float dsTemp;
  sensorOk = ds18b20Read(dsTemp);
  if (sensorOk) tempC = dsTemp;
  else tempC += running ? 0.05f : -0.03f;

  // Faults
  String newFault = "";
  if (!sensorOk) newFault = "F02";
  else if (tempC > 70.0f) newFault = "F01";
  else if (totalSeconds >= SERVICE_S) newFault = "F03";
  if (newFault != "" && newFault != fault) {
    fault = newFault;
    faultAcked = false;
    Serial.print("FAULT ");
    Serial.print(fault);
    Serial.print(" temp=");
    Serial.print(tempC, 1);
    Serial.print(" runtime_s=");
    Serial.println(totalSeconds);
  }
  digitalWrite(LED_PIN, (fault != "" && !faultAcked) ? HIGH : LOW);

  // Button: acknowledge / reset fault (debounced, 200 ms)
  if (digitalRead(BTN_PIN) == LOW && now - lastBtn > 200) {
    lastBtn = now;
    if (fault != "") {
      Serial.print("ACK fault ");
      Serial.println(fault);
      faultAcked = true;
      if (fault == "F03") { totalSeconds = 0; fault = ""; faultAcked = false; Serial.println("SERVICE RESET runtime=0"); }
      if (fault == "F02" && sensorOk) { fault = ""; faultAcked = false; }
      drawLcd();
    }
  }

  if (now - lastLog >= LOG_MS) {
    lastLog = now;
    Serial.print("LOG t=");
    Serial.print(tempC, 1);
    Serial.print("C run_s=");
    Serial.print(runSeconds);
    Serial.print(" total_s=");
    Serial.print(totalSeconds);
    Serial.print(" state=");
    Serial.print(running ? "RUN" : "IDLE");
    Serial.print(" fault=");
    Serial.println(fault == "" ? "none" : fault);
    drawLcd();
  }
  delay(1000);  // 1 s tick: runSeconds counts real seconds
}
