#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>

#define REQUIRED_USER_SETUP_REVISION 1
#if !defined(MIS_TERMINAL_USER_SETUP) || MIS_TERMINAL_USER_SETUP != REQUIRED_USER_SETUP_REVISION
#error "Install terminal/User_Setup.h into the TFT_eSPI library (README > ESP32 terminal)"
#endif

// ---------- Logging ----------
#ifndef DEBUG_SERIAL
#define DEBUG_SERIAL 1
#endif
#define SERIAL_BAUD 115200

#if DEBUG_SERIAL
#define LOG_BEGIN() Serial.begin(SERIAL_BAUD)
#define LOG_INFO(format, ...) Serial.printf("[INFO] " format "\n", ##__VA_ARGS__)
#define LOG_ERROR(format, ...) Serial.printf("[ERROR] " format "\n", ##__VA_ARGS__)
#else
#define LOG_BEGIN()
#define LOG_INFO(format, ...)
#define LOG_ERROR(format, ...)
#endif

// ---------- Branding ----------
const char *const SCHOOL_NAME = "SRPHS";
const char *const SCHOOL_SUBTITLE = "Senior High School";
const char *const SCHOOL_INITIALS = "SR";
const char *const TERMINAL_NAME = "MAIN-GATE";

// ---------- Server contract (frozen, same as mis/mis.ino) ----------
const char *const ATTENDANCE_SCAN_PATH = "/api/scan";
const char *const ASSIGN_SCAN_PATH = "/api/rfid/scan";
const char *const CONTENT_TYPE_HEADER = "Content-Type";
const char *const JSON_CONTENT_TYPE = "application/json";
const char *const FORM_CONTENT_TYPE = "application/x-www-form-urlencoded";
const char *const FORM_RFID_PREFIX = "rfid=";
#define HTTP_TIMEOUT_MS 5000

// ---------- Time ----------
const char *const MANILA_TZ = "PHT-8";
const char *const NTP_SERVER_PRIMARY = "pool.ntp.org";
const char *const NTP_SERVER_SECONDARY = "time.google.com";
#define MANILA_UTC_OFFSET_HOURS 8
#define CLOCK_VALID_EPOCH 1700000000

// ---------- Behaviour ----------
#define RESULT_SHOW_MS 3500
#define SAME_CARD_COOLDOWN_MS 3000
#define WIFI_RETRY_MS 10000
#define HEADER_LONG_PRESS_MS 3000
#define TOUCH_RELEASE_GRACE_MS 200
#define ASSIGN_IDLE_TIMEOUT_MS 60000
#define STATUS_REFRESH_MS 1000
#define RC522_SETTLE_MS 50

// ---------- Screen ----------
#define SCREEN_ROTATION 1
// VERIFY on delivery: run TFT_eSPI Touch_calibrate at rotation 1 and paste its 5 values
const uint16_t TOUCH_CALIBRATION[5] = {300, 3500, 300, 3500, 1};

#define SCREEN_W 480
#define SCREEN_H 320
#define HEADER_H 72
#define FOOTER_H 28
#define DONE_BUTTON_X 360
#define DONE_BUTTON_Y 228
#define DONE_BUTTON_W 104
#define DONE_BUTTON_H 48
