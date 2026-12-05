/*
  Auto Pest-Gum Trap  -  Arduino Uno firmware
  - Cleans the paper strip, applies fresh pest gum, runs on a daily schedule
  - UV/blue attractant light: ON / OFF / AUTO (dusk, via LDR)
  - Mobile control over Bluetooth (HC-05) using any Bluetooth serial app

  Libraries (Arduino Library Manager): RTClib (Adafruit), Servo (built in)
  Commands (end with newline), case-insensitive:
    CYCLE            clean + apply gum now
    CLEAN            clean paper only
    GUM              apply gum only
    LIGHT ON|OFF|AUTO
    SCHED HH:MM      daily cycle time, e.g. SCHED 06:30
    SCHED OFF        disable daily cycle
    SETTIME HH:MM    set the clock (date kept from RTC)
    STATUS           show time, schedule, light mode
    HELP
*/
#include <SoftwareSerial.h>
#include <Wire.h>
#include <RTClib.h>
#include <Servo.h>
#include <EEPROM.h>

// ---------- Pins ----------
const uint8_t BT_RX_PIN   = 10;  // Arduino RX  <- HC-05 TXD
const uint8_t BT_TX_PIN   = 11;  // Arduino TX  -> HC-05 RXD (via voltage divider)
const uint8_t STEP_PIN    = 4;   // A4988 STEP
const uint8_t DIR_PIN     = 5;   // A4988 DIR
const uint8_t EN_PIN      = 6;   // A4988 ENABLE (LOW = on)
const uint8_t PUMP_PIN    = 7;   // MOSFET gate for gum pump
const uint8_t SERVO_PIN   = 9;   // cleaning brush servo
const uint8_t LIGHT_PIN   = 3;   // MOSFET gate for UV LED strip (PWM)
const uint8_t LDR_PIN     = A0;  // light sensor (LDR + 10k divider)

// ---------- Tuning (adjust for your build) ----------
const int      DUSK_THRESHOLD   = 400;   // analog value below = dark (0-1023)
const uint8_t  LIGHT_BRIGHTNESS = 255;   // 0-255
const uint16_t STEP_DELAY_US    = 1200;  // lower = faster paper
const long     CLEAN_STEPS      = 1600;  // paper travel while cleaning
const long     GUM_STEPS        = 1600;  // paper travel while gumming
const uint8_t  BRUSH_UP         = 20;    // servo angle: brush lifted
const uint8_t  BRUSH_DOWN       = 90;    // servo angle: brush on paper
const uint8_t  BRUSH_SWEEPS     = 6;
const uint16_t PUMP_PRIME_MS    = 300;   // pump head start before moving

// ---------- State ----------
SoftwareSerial bt(BT_RX_PIN, BT_TX_PIN);
RTC_DS3231 rtc;
Servo brush;

enum LightMode : uint8_t { L_OFF = 0, L_ON = 1, L_AUTO = 2 };
LightMode lightMode = L_AUTO;
bool schedEnabled = false;
uint8_t schedHour = 6, schedMin = 0;
int lastRunYday = -1;     // prevents running twice in one day
bool busy = false;

// EEPROM layout: [0]=magic [1]=enabled [2]=hour [3]=min [4]=lightMode
void saveSettings() {
  EEPROM.update(0, 0xA5);
  EEPROM.update(1, schedEnabled);
  EEPROM.update(2, schedHour);
  EEPROM.update(3, schedMin);
  EEPROM.update(4, lightMode);
}
void loadSettings() {
  if (EEPROM.read(0) != 0xA5) return;
  schedEnabled = EEPROM.read(1);
  schedHour = EEPROM.read(2) % 24;
  schedMin = EEPROM.read(3) % 60;
  lightMode = (LightMode)(EEPROM.read(4) % 3);
}

// ---------- Motion ----------
void moveSteps(long steps, bool forward) {
  digitalWrite(DIR_PIN, forward ? HIGH : LOW);
  for (long i = 0; i < steps; i++) {
    digitalWrite(STEP_PIN, HIGH);
    delayMicroseconds(STEP_DELAY_US);
    digitalWrite(STEP_PIN, LOW);
    delayMicroseconds(STEP_DELAY_US);
  }
}

void cleanPaper() {
  bt.println(F("Cleaning..."));
  digitalWrite(EN_PIN, LOW);
  brush.write(BRUSH_DOWN);
  delay(300);
  long perSweep = CLEAN_STEPS / BRUSH_SWEEPS;
  for (uint8_t i = 0; i < BRUSH_SWEEPS; i++) {
    brush.write(i % 2 ? BRUSH_DOWN : BRUSH_DOWN - 25);  // wiggle brush
    moveSteps(perSweep, true);
  }
  brush.write(BRUSH_UP);
  digitalWrite(EN_PIN, HIGH);
}

void applyGum() {
  bt.println(F("Applying gum..."));
  digitalWrite(EN_PIN, LOW);
  digitalWrite(PUMP_PIN, HIGH);
  delay(PUMP_PRIME_MS);
  moveSteps(GUM_STEPS, true);
  digitalWrite(PUMP_PIN, LOW);
  digitalWrite(EN_PIN, HIGH);
}

void runCycle() {
  if (busy) return;
  busy = true;
  cleanPaper();
  applyGum();
  bt.println(F("Cycle done."));
  busy = false;
}

// ---------- Light ----------
void updateLight() {
  bool on = false;
  if (lightMode == L_ON) on = true;
  else if (lightMode == L_AUTO) on = analogRead(LDR_PIN) < DUSK_THRESHOLD;
  analogWrite(LIGHT_PIN, on ? LIGHT_BRIGHTNESS : 0);
}

// ---------- Commands ----------
void printStatus() {
  DateTime n = rtc.now();
  char buf[40];
  snprintf(buf, sizeof(buf), "Time %02d:%02d:%02d", n.hour(), n.minute(), n.second());
  bt.println(buf);
  if (schedEnabled) {
    snprintf(buf, sizeof(buf), "Daily cycle at %02d:%02d", schedHour, schedMin);
    bt.println(buf);
  } else bt.println(F("Daily cycle: OFF"));
  bt.print(F("Light mode: "));
  bt.println(lightMode == L_ON ? F("ON") : lightMode == L_OFF ? F("OFF") : F("AUTO"));
  bt.print(F("LDR: ")); bt.println(analogRead(LDR_PIN));
}

bool parseHM(const String &s, int &h, int &m) {
  int c = s.indexOf(':');
  if (c < 1) return false;
  h = s.substring(0, c).toInt();
  m = s.substring(c + 1).toInt();
  return h >= 0 && h < 24 && m >= 0 && m < 60;
}

void handleCommand(String cmd) {
  cmd.trim();
  cmd.toUpperCase();
  if (cmd.length() == 0) return;

  if (cmd == "CYCLE") runCycle();
  else if (cmd == "CLEAN") { if (!busy) { busy = true; cleanPaper(); busy = false; } }
  else if (cmd == "GUM")   { if (!busy) { busy = true; applyGum();   busy = false; } }
  else if (cmd.startsWith("LIGHT ")) {
    String a = cmd.substring(6); a.trim();
    if (a == "ON") lightMode = L_ON;
    else if (a == "OFF") lightMode = L_OFF;
    else if (a == "AUTO") lightMode = L_AUTO;
    else { bt.println(F("Use LIGHT ON|OFF|AUTO")); return; }
    saveSettings(); updateLight(); bt.println(F("OK"));
  }
  else if (cmd.startsWith("SCHED ")) {
    String a = cmd.substring(6); a.trim();
    if (a == "OFF") { schedEnabled = false; saveSettings(); bt.println(F("Schedule off")); }
    else {
      int h, m;
      if (parseHM(a, h, m)) {
        schedHour = h; schedMin = m; schedEnabled = true;
        saveSettings(); bt.println(F("Schedule set"));
      } else bt.println(F("Use SCHED HH:MM"));
    }
  }
  else if (cmd.startsWith("SETTIME ")) {
    String a = cmd.substring(8); a.trim();
    int h, m;
    if (parseHM(a, h, m)) {
      DateTime n = rtc.now();
      rtc.adjust(DateTime(n.year(), n.month(), n.day(), h, m, 0));
      bt.println(F("Clock set"));
    } else bt.println(F("Use SETTIME HH:MM"));
  }
  else if (cmd == "STATUS") printStatus();
  else if (cmd == "HELP") {
    bt.println(F("CYCLE | CLEAN | GUM"));
    bt.println(F("LIGHT ON|OFF|AUTO"));
    bt.println(F("SCHED HH:MM | SCHED OFF"));
    bt.println(F("SETTIME HH:MM | STATUS"));
  }
  else bt.println(F("Unknown. Send HELP"));
}

// ---------- Arduino ----------
void setup() {
  pinMode(STEP_PIN, OUTPUT); pinMode(DIR_PIN, OUTPUT);
  pinMode(EN_PIN, OUTPUT);   digitalWrite(EN_PIN, HIGH);  // motor off
  pinMode(PUMP_PIN, OUTPUT); digitalWrite(PUMP_PIN, LOW);
  pinMode(LIGHT_PIN, OUTPUT);
  brush.attach(SERVO_PIN);   brush.write(BRUSH_UP);

  Serial.begin(9600);
  bt.begin(9600);            // HC-05 default data baud rate
  Wire.begin();
  if (!rtc.begin()) Serial.println(F("RTC not found"));
  if (rtc.lostPower()) rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));

  loadSettings();
  bt.println(F("Pest-Gum Trap ready. Send HELP"));
}

void loop() {
  static String line;
  while (bt.available()) {
    char c = bt.read();
    if (c == '\n' || c == '\r') { handleCommand(line); line = ""; }
    else if (line.length() < 40) line += c;
  }

  updateLight();

  if (schedEnabled && !busy) {
    DateTime n = rtc.now();
    int yday = n.month() * 31 + n.day();
    if (n.hour() == schedHour && n.minute() == schedMin && yday != lastRunYday) {
      lastRunYday = yday;
      runCycle();
    }
  }
  delay(50);
}
