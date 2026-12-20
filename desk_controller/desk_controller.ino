/*
  PARKER LOCK - desk controller (Arduino Nano ESP32)
  The SPDT toggle switch that works like Peter's: flick one way to
  LOCK, the other way to UNLOCK. Sends the command over Bluetooth
  Low Energy to the door unit ("Parker Lock") and blinks the LED
  when the command goes out.

  Wiring:
    SPDT middle pin (common) -> GND
    one outer pin -> D2  (LOCK position)
    other outer pin -> D3 (UNLOCK position)
*/

#include <ArduinoBLE.h>

#define SERVICE_UUID "19b10000-e8f2-537e-4f6c-d104768a1214"
#define CMD_UUID     "19b10001-e8f2-537e-4f6c-d104768a1214"

const char* DOOR_NAME = "Parker Lock";
const int PIN_LOCK   = D2;   // toggle thrown here = LOCK
const int PIN_UNLOCK = D3;   // toggle thrown here = UNLOCK
const int LED_PIN    = LED_BUILTIN;

BLEDevice door;
BLECharacteristic cmdChar;
bool linked = false;
int lastPos = -2;

int readToggle() {
  if (digitalRead(PIN_LOCK) == LOW)   return 0;   // LOCK side grounded
  if (digitalRead(PIN_UNLOCK) == LOW) return 1;   // UNLOCK side grounded
  return -1;                                      // middle / not SPDT center-off
}

void blink(int n, int ms) {
  for (int i = 0; i < n; i++) {
    digitalWrite(LED_PIN, HIGH); delay(ms);
    digitalWrite(LED_PIN, LOW);  delay(ms / 2);
  }
}

void rescan() { BLE.scanForName(DOOR_NAME); }

void pollLink() {
  if (linked) {
    if (!door.connected()) { linked = false; digitalWrite(LED_PIN, LOW); rescan(); }
    return;
  }
  BLEDevice p = BLE.available();
  if (!p || p.localName() != DOOR_NAME) return;
  BLE.stopScan();
  door = p;
  if (door.connect() && door.discoverAttributes()) {
    cmdChar = door.characteristic(CMD_UUID);
    linked = (bool)cmdChar && cmdChar.canWrite();
  }
  if (linked) digitalWrite(LED_PIN, HIGH);
  else rescan();
}

void sendCmd(char c) {
  if (!linked) pollLink();
  if (linked && cmdChar) {
    blink(2, 60);
    cmdChar.writeValue((uint8_t)c);
    Serial.println(String("sent: ") + c);
  } else {
    blink(4, 250);
    Serial.println("could not reach the lock");
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LOCK, INPUT_PULLUP);
  pinMode(PIN_UNLOCK, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
  if (!BLE.begin()) {
    while (1) { digitalWrite(LED_PIN, HIGH); delay(100); digitalWrite(LED_PIN, LOW); delay(100); }
  }
  BLE.setLocalName("Parker Remote");
  lastPos = readToggle();
  rescan();
  Serial.println("Parker desk controller ready");
}

void loop() {
  pollLink();
  int pos = readToggle();
  if (pos != lastPos && pos >= 0) {
    lastPos = pos;
    sendCmd(pos == 0 ? 'L' : 'U');
  }
  delay(20);
}
