/*
  PARKER LOCK - door unit (Arduino Nano ESP32)
  Drives the SG90 servo that slides the bolt. Receives LOCK / UNLOCK
  over Bluetooth Low Energy (from the desk toggle or the phone app)
  and also serves its own WiFi page so any phone on the same WiFi
  can lock and unlock it.

  BEFORE UPLOADING: put your WiFi name and password on the two lines
  marked below, then read the IP address from the Serial Monitor
  (Tools > Serial Monitor, 115200) after upload.
*/

#include <ArduinoBLE.h>
#include <Servo.h>
#include <WiFi.h>

#include "page_html.h"   // the phone app, embedded so the lock serves it itself

// ================== EDIT THESE TWO LINES ==================
const char* WIFI_SSID = "YOUR_WIFI_NAME";
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";
// ==========================================================

const char* BLE_NAME = "Parker Lock";

// BLE identity (the phone app and desk controller are built around these)
#define SERVICE_UUID "19b10000-e8f2-537e-4f6c-d104768a1214"
#define CMD_UUID     "19b10001-e8f2-537e-4f6c-d104768a1214"  // write: 'L' or 'U'
#define STATE_UUID   "19b10002-e8f2-537e-4f6c-d104768a1214"  // read + notify: 'L' or 'U'

// ---- wiring ----
const int SERVO_PIN = D2;      // SG90 orange signal wire
// SG90 red  -> 5V (VIN),  brown -> GND, ground shared with the board
// If the servo twitches or the board resets, power it from a separate
// 5V source and connect that source's ground to the board's GND.

const int LED_PIN   = LED_BUILTIN;
const int LOCK_ANGLE   = 0;    // bolt slid out
const int UNLOCK_ANGLE = 90;   // bolt slid in
const int STEP_MS      = 14;   // sweep speed, smaller = faster

Servo bolt;
bool locked = false;
BLEService parkerService(SERVICE_UUID);
BLEByteCharacteristic cmdChar(CMD_UUID, BLEWrite);
BLEByteCharacteristic stateChar(STATE_UUID, BLERead | BLENotify);
WiFiServer server(80);

void blink(int n, int ms) {
  for (int i = 0; i < n; i++) {
    digitalWrite(LED_PIN, HIGH); delay(ms);
    digitalWrite(LED_PIN, LOW);  delay(ms / 2);
  }
}

void setBolt(int target) {
  int from = bolt.read();
  if (from == target) return;
  int dir = (target > from) ? 1 : -1;
  for (int a = from; a != target; a += dir) {
    bolt.write(a);
    delay(STEP_MS);
    BLE.poll();
  }
  bolt.write(target);
}

void setLocked(bool want) {
  setBolt(want ? LOCK_ANGLE : UNLOCK_ANGLE);
  locked = want;
  stateChar.writeValue((uint8_t)(want ? 'L' : 'U'));
  Serial.println(want ? "LOCKED" : "UNLOCKED");
}

void onCmd(BLEDevice central, BLECharacteristic characteristic) {
  uint8_t v = 0;
  characteristic.readValue(v);
  if (v == 'L' && !locked) { blink(2, 60); setLocked(true); }
  else if (v == 'U' && locked)  { blink(2, 60); setLocked(false); }
}

void respond(WiFiClient &c, const char* type, const char* body) {
  c.print("HTTP/1.1 200 OK\r\nContent-Type: ");
  c.print(type);
  c.print("\r\nContent-Length: ");
  c.print(strlen(body));
  c.print("\r\nConnection: close\r\n\r\n");
  c.print(body);
}

void handleWifi() {
  WiFiClient client = server.available();
  if (!client) return;
  String req = "";
  unsigned long t0 = millis();
  while (client.connected() && millis() - t0 < 2000) {
    if (client.available()) { req = client.readStringUntil('\r'); break; }
  }
  while (client.available()) client.read();          // drain the rest
  req.trim();
  Serial.println("wifi: " + req);

  if (req.indexOf("GET /lock") >= 0)   { setLocked(true);  respond(client, "text/plain", "OK"); }
  else if (req.indexOf("GET /unlock") >= 0) { setLocked(false); respond(client, "text/plain", "OK"); }
  else if (req.indexOf("GET /status") >= 0) { respond(client, "text/plain", locked ? "L" : "U"); }
  else                                  { respond(client, "text/html", PAGE_HTML); }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  bolt.attach(SERVO_PIN);
  setBolt(UNLOCK_ANGLE);              // boot unlocked
  locked = false;

  if (!BLE.begin()) {
    Serial.println("BLE failed to start!");
    while (1) { digitalWrite(LED_PIN, HIGH); delay(100); digitalWrite(LED_PIN, LOW); delay(100); }
  }
  parkerService.addCharacteristic(cmdChar);
  parkerService.addCharacteristic(stateChar);
  BLE.setLocalName(BLE_NAME);
  BLE.setAdvertisedService(parkerService);
  cmdChar.setEventHandler(BLEWritten, onCmd);
  stateChar.writeValue((uint8_t)'U');
  BLE.advertise();
  Serial.println("Bluetooth advertising as " + String(BLE_NAME));

  Serial.print("WiFi: connecting to "); Serial.println(WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) { delay(400); Serial.print("."); }
  if (WiFi.status() == WL_CONNECTED) {
    server.begin();
    Serial.println();
    Serial.println("============================");
    Serial.print("  OPEN THIS ON YOUR PHONE:  http://");
    Serial.println(WiFi.localIP());
    Serial.println("============================");
  } else {
    Serial.println("WiFi did not connect - Bluetooth still works.");
  }
}

void loop() {
  BLEDevice central = BLE.central();
  if (central) {
    Serial.print("connected: "); Serial.println(central.address());
    digitalWrite(LED_PIN, HIGH);
    while (central.connected()) { handleWifi(); delay(5); }
    digitalWrite(LED_PIN, LOW);
    BLE.advertise();
    Serial.println("disconnected - advertising again");
  }
  handleWifi();
  delay(10);
}
