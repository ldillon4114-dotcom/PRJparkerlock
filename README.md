# PARKER LOCK

The Amazing Spider-Man door lock build: a desk toggle switch that flicks like
Peter's, locking and unlocking a door bolt over Bluetooth, plus a phone app
with both Bluetooth and WiFi modes.

Three pieces:

| piece | file | job |
|---|---|---|
| door unit | `door_unit/door_unit.ino` | drives the SG90 servo that slides the bolt; receives LOCK/UNLOCK over BLE and also serves its own WiFi page |
| desk controller | `desk_controller/desk_controller.ino` | the SPDT toggle; sends LOCK/UNLOCK over BLE to the door unit |
| phone app | `index.html` (served by the door unit) | big lock/unlock button, Bluetooth mode (Chrome) and WiFi mode (any phone) |

## Parts

- 2x Arduino Nano ESP32
- 1x SG90 micro servo (the bolt)
- 1x SPDT toggle switch (the desk controller)
- USB power for each board (a power bank works), plus optional separate 5V for the servo

## Wiring

**Door unit**
- SG90 orange (signal) -> D2
- SG90 red -> 5V (VIN), brown -> GND (share ground with the board; if the servo
  twitches or the board resets, power it from its own 5V source with grounds joined)

**Desk controller**
- SPDT middle pin (common) -> GND
- outer pin 1 -> D2 (LOCK position)
- outer pin 2 -> D3 (UNLOCK position)

## Flash it (Arduino IDE)

1. Boards Manager: install **Arduino Mbed OS Nano Boards**, then pick **Arduino Nano ESP32**.
2. Library Manager: install **ArduinoBLE** (Servo and WiFi are built in).
3. Open `door_unit/door_unit.ino`, put your WiFi name + password on the two marked
   lines, upload, then open the Serial Monitor (115200): it prints the IP your
   phone will use.
4. Open `desk_controller/desk_controller.ino` and upload to the second board.

## Using it

**Demo first**: open the app and tap DEMO - it acts exactly like the real lock (servo whir,
bolt clunk, shake) so you can feel it before any hardware exists.

- **Desk toggle**: flick to lock or unlock. LED solid = linked to the lock,
  double blink = command sent, fast blinks = could not reach it.
- **Phone over WiFi**: open `http://THE_IP_FROM_SERIAL` on any phone on the same
  WiFi. No setup, the lock serves the app itself.
- **Phone over Bluetooth** (Chrome on Android / Mac / PC): open
  https://ldillon4114-dotcom.github.io/PRJparkerlock/ , tap BLUETOOTH, pair with
  "Parker Lock". iPhone Safari cannot use web Bluetooth, that is why WiFi mode exists.

Locks boot unlocked. LOCK = bolt out (servo 0 degrees), UNLOCK = bolt in (90 degrees);
change `LOCK_ANGLE` / `UNLOCK_ANGLE` in the door sketch to match how you mount the arm.
