// ESP32 + PCA9685 + 4x MG90S pick-and-place arm, controlled from a web page.
// The ESP32 JOINS your phone hotspot (it does not create its own WiFi).
// Libraries: "Adafruit PWM Servo Driver Library", "LiquidCrystal I2C" (Frank de Brabander). WiFi/WebServer/Wire/Preferences/ESPmDNS ship with the ESP32 core.
//
// Open the page at the IP printed in Serial Monitor (115200 baud), or http://robotarm.local
//
// Wiring: PCA9685 SDA->GPIO21, SCL->GPIO22, VCC->3V3, GND->GND (common with servo supply),
//         V+ -> external 5-6V >=2A (add a 470-1000uF cap across V+/GND).
//         Servos: CH0 Base, CH1 Shoulder, CH2 Elbow, CH3 Gripper.
//         IR obstacle sensor #1 (in front of base): VCC->3V3, GND->GND, OUT->GPIO27.
//         IR obstacle sensor #2: VCC->3V3, GND->GND, OUT->GPIO26.
//         16x2 I2C LCD (PCF8574 backpack, addr 0x27 or 0x3F): SDA->GPIO21, SCL->GPIO22 (same bus as the PCA9685),
//         VCC->5V (VIN pin), GND->GND.
//         ESP32-CAM: U0T (GPIO1)->GPIO16, GND->GND. It sends its IP here; video goes directly to the browser.
//         Claw LEDs: GPIO25 -> 1k -> base of an NPN transistor that switches the LEDs' negative side (see README).

#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>
#include <LiquidCrystal_I2C.h>

// ---- config ----
const char *WIFI_SSID = "RoboticArm-Demo";           // your phone hotspot (must be 2.4 GHz)
const char *WIFI_PASS = "demo-password-123";
const char *HOSTNAME = "robotarm";          // -> http://robotarm.local
const uint32_t OSC_HZ = 25000000;           // PCA9685 oscillator; tune 25-27 MHz if angles are off
const int N = 4;
const int IR_PINS[2] = {27, 26};            // IR sensor #1, #2 OUT pins
const bool IR_ACTIVE_LOW = true;            // most IR modules (FC-51 etc.) pull OUT LOW when an object is seen

const int CAM_RX = 16;                      // "CAM <ip>" lines from the ESP32-CAM
const int LIGHT_PIN = 25;                   // claw LEDs, PWM through a transistor

// Position config, editable from the page's CONFIG section and saved in flash.
struct Cfg {
  float lo[N], hi[N], home[N];  // per-servo min / max / start angle (degrees)
  uint8_t rev[N];               // reverse direction
  uint8_t en[N];                // 1 = servo powered/holding, 0 = off (limp, no signal)
  float minUs, maxUs;           // pulse width at 0 / 180 degrees
} cfg;

Adafruit_PWMServoDriver pca(0x40);
WebServer server(80);
Preferences prefs;
float cur[N], tgt[N];
float dps = 180;                // max speed, deg/s (page's Speed slider)
float tickUs;                   // PCA9685 tick length in microseconds

void cfgDefaults() {
  const float lo[N] = {0, 0, 0, 50}, hi[N] = {180, 180, 180, 130}, home[N] = {90, 90, 90, 130};
  for (int i = 0; i < N; i++) { cfg.lo[i] = lo[i]; cfg.hi[i] = hi[i]; cfg.home[i] = home[i]; cfg.rev[i] = 0; cfg.en[i] = 1; }
  cfg.minUs = 500; cfg.maxUs = 2400;   // MG90S
}
void cfgLoad() {
  cfgDefaults();
  prefs.begin("arm", false);
  if (prefs.getBytesLength("cfg") == sizeof(cfg)) prefs.getBytes("cfg", &cfg, sizeof(cfg));
  prefs.end();
}
void cfgSave() {
  prefs.begin("arm", false);
  prefs.putBytes("cfg", &cfg, sizeof(cfg));
  prefs.end();
  for (int i = 0; i < N; i++) tgt[i] = cfg.en[i] ? constrain(tgt[i], cfg.lo[i], cfg.hi[i]) : cur[i];  // off servo: freeze
}

void drive(int ch, float deg) {
  if (!cfg.en[ch]) { pca.setPWM(ch, 0, 4096); return; }   // servo off: stop the signal, motor goes limp
  if (cfg.rev[ch]) deg = 180 - deg;
  float us = cfg.minUs + (cfg.maxUs - cfg.minUs) * deg / 180.0f;
  pca.setPWM(ch, 0, (uint16_t)(us / tickUs + 0.5f));
}

void applyServos() { for (int i = 0; i < N; i++) drive(i, cur[i]); }   // after a config change: apply on/off

bool moving() {
  for (int i = 0; i < N; i++) if (fabsf(tgt[i] - cur[i]) > 0.01f) return true;
  return false;
}

// IR sensors with 50 ms debounce -> irHit[0], irHit[1].
bool irHit[2] = {false, false};
void irUpdate() {
  static uint32_t t[2];
  static bool last[2];
  for (int i = 0; i < 2; i++) {
    bool raw = digitalRead(IR_PINS[i]) == (IR_ACTIVE_LOW ? LOW : HIGH);
    if (raw != last[i]) { last[i] = raw; t[i] = millis(); }
    if (millis() - t[i] > 50) irHit[i] = raw;
  }
}

// 16x2 LCD. Row 0: servo angles "B090S090E090G130". Row 1: claw state + IR dots "OPEN  IR1.  IR2-" ('.' = object, '-' = clear).
const uint8_t LCD_ADDR = 0x27;              // some backpacks are 0x3F
LiquidCrystal_I2C lcd(LCD_ADDR, 16, 2);
bool lcdOk = false;
void lcdUpdate() {
  static uint32_t t = 0;
  static char shown[2][17];
  if (!lcdOk || millis() - t < 200) return;
  t = millis();
  char row[2][17], a[4][4];
  for (int i = 0; i < N; i++) {
    if (cfg.en[i]) snprintf(a[i], 4, "%03d", (int)lroundf(cur[i])); else strcpy(a[i], "OFF");
  }
  snprintf(row[0], 17, "B%sS%sE%sG%s", a[0], a[1], a[2], a[3]);
  bool open = cur[3] >= (cfg.lo[3] + cfg.hi[3]) / 2;
  snprintf(row[1], 17, "%s  IR1%c  IR2%c", open ? "OPEN" : "CLSD", irHit[0] ? '.' : '-', irHit[1] ? '.' : '-');
  for (int r = 0; r < 2; r++) {
    if (!strcmp(row[r], shown[r])) continue;   // only rewrite a row that changed (LCD writes are slow)
    strcpy(shown[r], row[r]);
    lcd.setCursor(0, r);
    lcd.print(row[r]);
  }
}

// Smooth motion: ease toward target, capped at `dps`, updated every 10 ms.
void update() {
  static uint32_t t = millis();
  uint32_t now = millis();
  if (now - t < 10) return;
  float dt = min((now - t) / 1000.0f, 0.05f);
  t = now;
  float maxStep = dps * dt;
  for (int i = 0; i < N; i++) {
    float d = tgt[i] - cur[i];
    if (d == 0) continue;
    if (fabsf(d) < 0.2f) cur[i] = tgt[i];
    else cur[i] += constrain(d * 0.15f, -maxStep, maxStep);
    drive(i, cur[i]);
  }
}

// ESP32-CAM link: remember the address it announces every 2 s.
String camIp;
uint32_t camSeen = 0;
void camUpdate() {
  static char line[32];
  static uint8_t n = 0;
  while (Serial2.available()) {
    char c = Serial2.read();
    if (c != '\n') { if (n < sizeof(line) - 1) line[n++] = c; continue; }
    while (n && line[n - 1] == '\r') n--;
    line[n] = 0; n = 0;
    IPAddress ip;
    if (!strncmp(line, "CAM ", 4) && ip.fromString(line + 4)) { camIp = ip.toString(); camSeen = millis(); }
  }
}

// Join the hotspot, print the IP when connected, retry if the link drops.
void wifiKeepAlive() {
  static bool up = false;
  static uint32_t lastTry = 0;
  bool now = WiFi.status() == WL_CONNECTED;
  if (now && !up) {
    Serial.print("Connected. Open http://"); Serial.print(WiFi.localIP());
    Serial.print("  or  http://"); Serial.print(HOSTNAME); Serial.println(".local");
    MDNS.end();
    MDNS.begin(HOSTNAME);
    MDNS.addService("http", "tcp", 80);
  }
  if (!now && up) Serial.println("WiFi lost, retrying...");
  if (!now && millis() - lastTry > 10000) { lastTry = millis(); WiFi.reconnect(); }
  up = now;
}

#include "page.h"   // the web page (HTML/JS)

void handlePose() {
  float v[N];
  if (sscanf(server.arg("a").c_str(), "%f,%f,%f,%f", &v[0], &v[1], &v[2], &v[3]) != N)
    return server.send(400, "text/plain", "bad");
  for (int i = 0; i < N; i++) if (cfg.en[i]) tgt[i] = constrain(v[i], cfg.lo[i], cfg.hi[i]);
  server.send(200, "text/plain", "ok");
}

void handleState() {
  String s = moving() ? "1" : "0";
  for (int i = 0; i < N; i++) s += "," + String(tgt[i], 1);
  s += irHit[0] ? ",1" : ",0";
  s += irHit[1] ? ",1" : ",0";   // "moving,base,shoulder,elbow,claw,ir1,ir2"
  server.send(200, "text/plain", s);
}

// "lo,hi,home,rev" x4 servos, then minUs,maxUs, then en x4  (22 numbers)
void handleCfg() {
  String s;
  for (int i = 0; i < N; i++)
    s += String(cfg.lo[i], 1) + "," + String(cfg.hi[i], 1) + "," + String(cfg.home[i], 1) + "," + String(cfg.rev[i]) + ",";
  s += String(cfg.minUs, 0) + "," + String(cfg.maxUs, 0);
  for (int i = 0; i < N; i++) s += "," + String(cfg.en[i]);
  server.send(200, "text/plain", s);
}

void handleCfgSet() {
  float v[22];
  const char *p = server.arg("c").c_str();
  for (int n = 0; n < 22; n++) {
    char *e;
    v[n] = strtof(p, &e);
    if (e == p) return server.send(400, "text/plain", "bad");
    p = (*e == ',') ? e + 1 : e;
  }
  Cfg c;
  for (int i = 0; i < N; i++) {
    c.lo[i] = v[i * 4]; c.hi[i] = v[i * 4 + 1]; c.home[i] = v[i * 4 + 2]; c.rev[i] = v[i * 4 + 3] > 0.5f;
    if (c.lo[i] < 0 || c.hi[i] > 180 || c.lo[i] >= c.hi[i] || c.home[i] < c.lo[i] || c.home[i] > c.hi[i])
      return server.send(400, "text/plain", "bad range");
  }
  c.minUs = v[16]; c.maxUs = v[17];
  if (c.minUs < 300 || c.minUs > 1500 || c.maxUs < 1500 || c.maxUs > 2700)
    return server.send(400, "text/plain", "bad pulse");
  for (int i = 0; i < N; i++) c.en[i] = v[18 + i] > 0.5f;
  cfg = c;
  cfgSave();
  applyServos();
  server.send(200, "text/plain", "ok");
}

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < 2; i++) pinMode(IR_PINS[i], IR_ACTIVE_LOW ? INPUT_PULLUP : INPUT_PULLDOWN);
  Serial2.begin(115200, SERIAL_8N1, CAM_RX, -1);
  ledcAttach(LIGHT_PIN, 20000, 8);       // 20 kHz: no flicker bands in the video
  ledcWrite(LIGHT_PIN, 0);
  cfgLoad();
  pca.begin();                 // starts I2C on the default pins: SDA=21, SCL=22
  Wire.beginTransmission(LCD_ADDR);
  lcdOk = Wire.endTransmission() == 0;   // skip the LCD if it isn't connected
  if (lcdOk) { lcd.init(); lcd.backlight(); }
  Wire.setClock(400000);                 // after lcd.init(), which may reset the clock
  pca.setOscillatorFrequency(OSC_HZ);
  pca.setPWMFreq(50);
  tickUs = floorf(OSC_HZ / (50 * 4096.0f) + 0.5f) * 1e6f / OSC_HZ;
  delay(10);
  for (int i = 0; i < N; i++) {  // stagger power-up so 4 servos don't jump at once
    cur[i] = tgt[i] = cfg.home[i];
    drive(i, cfg.home[i]);
    delay(150);
  }

  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  WiFi.setSleep(false);          // lower latency
  Serial.print("Joining hotspot "); Serial.println(WIFI_SSID);

  server.on("/", []() { server.send_P(200, "text/html", PAGE); });
  server.on("/p", handlePose);
  server.on("/st", handleState);
  server.on("/cfg", handleCfg);
  server.on("/cfgset", handleCfgSet);
  server.on("/cfgreset", []() { cfgDefaults(); cfgSave(); applyServos(); server.send(200, "text/plain", "ok"); });
  server.on("/spd", []() { dps = constrain(server.arg("v").toFloat(), 20.0f, 400.0f); server.send(200, "text/plain", "ok"); });
  server.on("/cam", []() { server.send(200, "text/plain", camSeen && millis() - camSeen < 10000 ? camIp : String()); });
  server.on("/light", []() { ledcWrite(LIGHT_PIN, constrain(server.arg("v").toInt(), 0L, 255L)); server.send(200, "text/plain", "ok"); });
  server.begin();
}

void loop() {
  server.handleClient();
  update();
  irUpdate();
  camUpdate();
  lcdUpdate();
  wifiKeepAlive();
}
