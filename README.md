# MIS RFID Scanners (UNO R4 WiFi + ESP32 touch terminal)

[![Arduino](https://img.shields.io/badge/Platform-Arduino-blue)](https://www.arduino.cc/)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

Two RFID scanners for the MIS school system. Both read a card with an RC522, format the UID as uppercase hex bytes joined by `:` (e.g. `04:A3:1F:2B`) and POST it to the MIS Laravel backend over Wi-Fi.

| Device | Folder | Attendance | Card assignment |
|---|---|---|---|
| Arduino UNO R4 WiFi (LEDs + button) | `mis/` | yellow LED ON, `POST /api/scan` | yellow LED OFF, `POST /api/rfid/scan` |
| ESP32-3248S035 touch terminal | `terminal/` | default mode, shows the student and TIME IN / TIME OUT | hold the header 3 s, then tap cards |

---

## UNO R4 WiFi scanner (`mis/`)

### Features

- RFID scanning with the MFRC522 module
- Wi-Fi communication to the Laravel API
- Toggle button for the yellow LED: ON = attendance (`POST /api/scan`, JSON `{"rfid":"<UID>"}`), OFF = card-assignment relay (`POST /api/rfid/scan`, form `rfid=<UID>`)
- Red/Green LEDs for Wi-Fi status

### Hardware

- Arduino UNO R4 WiFi
- MFRC522 RFID reader
- LEDs: Red, Green, Yellow (with 220 ohm resistors)
- Push button, breadboard and jumper wires

### Wiring

| Component | Arduino Pin |
|-----------|-------------|
| RC522 SS  | D10         |
| RC522 RST | D7          |
| RED LED   | D6          |
| GREEN LED | D5          |
| YELLOW LED| D3          |
| BUTTON    | D4 (to GND, INPUT_PULLUP) |

### Software

- Arduino IDE, board "Arduino UNO R4 WiFi"
- Libraries: [MFRC522](https://github.com/miguelbalboa/rfid), WiFiS3
- Secrets: copy `mis/arduino_secrets.h.example` to `mis/arduino_secrets.h` (gitignored) and fill in Wi-Fi and server values.
- Open `mis/mis.ino`, Verify, Upload, then open the Serial Monitor at 9600.

---

## ESP32 terminal (`terminal/`)

Wall terminal with a 3.5" resistive touch display. It boots in Attendance mode and shows a branded standby screen with the Manila clock.

### Hardware

- Board: ESP32-3248S035 (resistive touch, ST7796 320x480)
- RC522 on its own SPI bus (3.3 V, RST tied high). **VERIFY on delivery.**

| RC522 | ESP32 GPIO |
|---|---|
| SCK  | 22 |
| MOSI | 21 |
| MISO | 35 |
| SDA (SS) | 4 |

All terminal pins live in `terminal/User_Setup.h`. The case is in `hardware/` (see `hardware/README.md`).

### Arduino IDE setup

- Board package: esp32 core **2.0.17**, board "ESP32 Dev Module"
- Libraries: TFT_eSPI 2.5.43, MFRC522 1.4.12, ArduinoJson 7.2.1
- **TFT_eSPI install:** copy `terminal/User_Setup.h` over `Documents/Arduino/libraries/TFT_eSPI/User_Setup.h`. Re-copy it after every TFT_eSPI update or edit. If it is missing or stale, the compile stops with `Install terminal/User_Setup.h into the TFT_eSPI library`.
- Touch calibration: run the TFT_eSPI example `Touch_calibrate` at rotation 1 and paste its 5 values into `TOUCH_CALIBRATION` in `terminal/config.h`.
- Secrets: copy `terminal/arduino_secrets.h.example` to `terminal/arduino_secrets.h` (gitignored). Keys: `WIFI_SSID`, `WIFI_PASS`, `SERVER_HOST`, `SERVER_PORT`. Without this file the compile fails with `arduino_secrets.h: No such file`.

### Compile

```bash
arduino-cli compile --fqbn esp32:esp32:esp32 terminal
arduino-cli compile --fqbn esp32:esp32:esp32 --build-property "compiler.cpp.extra_flags=-DDEBUG_SERIAL=0" terminal
```

Serial Monitor runs at 115200 when `DEBUG_SERIAL` is 1.

### Screens and modes

- **Attendance** (default): tap a card. The screen shows TIME IN (with a PRESENT or LATE chip), TIME OUT, ALREADY RECORDED, CARD NOT REGISTERED, CARD NOT ACCEPTED, NO ACTIVE SCHOOL YEAR, TOO MANY TAPS or CAN'T REACH SERVER, with the student's name and grade/section where known.
- **Assign card**: hold the header (logo and clock area) for 3 s. Tap a card to send its UID to the MIS admin screen (`SENT TO MIS`, or `NO ASSIGNMENT OPEN` when no assignment window is open). Tap DONE, or wait 60 s without a tap or touch, to return to Attendance.
- The footer shows Wi-Fi state, the terminal name and the current mode. Wi-Fi reconnects on its own.
- The MIS backend must include the `scan` key in the `/api/scan` reply (mis-42) before a terminal is used for real.

---

## Installation

```bash
git clone https://github.com/AdonisJr/mis-rfid.git
```
