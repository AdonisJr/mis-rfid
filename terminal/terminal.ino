/*
  MIS RFID terminal (attendance + card assignment)
  Board : ESP32-3248S035 resistive touch display   Tools -> Board -> "ESP32 Dev Module", esp32 core 2.0.17
  Reader: RC522 (13.56 MHz MIFARE)

  Libraries: TFT_eSPI 2.5.43, MFRC522 1.4.12, ArduinoJson 7.2.1
  Install: README.md > ESP32 terminal (copy User_Setup.h into TFT_eSPI)
  Secrets: copy arduino_secrets.h.example to arduino_secrets.h
*/

#include <SPI.h>
#include <MFRC522.h>
#include "config.h"
#include "connectivity.h"
#include "input.h"
#include "api_client.h"
#include "display.h"

TFT_eSPI tft;
MFRC522 rfid(RFID_SS_PIN, MFRC522::UNUSED_PIN);
bool isCardReaderOk = false;

void initDisplay() {
  tft.init();
  tft.setRotation(SCREEN_ROTATION);
  tft.setTouch(const_cast<uint16_t *>(TOUCH_CALIBRATION));
  tft.fillScreen(TFT_BLACK);
}

bool initCardReader() {
  SPI.begin(RFID_SCK_PIN, RFID_MISO_PIN, RFID_MOSI_PIN, RFID_SS_PIN);
  rfid.PCD_Init();
  delay(RC522_SETTLE_MS);
  byte readerVersion = rfid.PCD_ReadRegister(MFRC522::VersionReg);
  if (readerVersion == 0x00 || readerVersion == 0xFF) {
    LOG_ERROR("RC522 not found, version 0x%02X", readerVersion);
    return false;
  }
  rfid.PCD_SetAntennaGain(MFRC522::RxGain_max);
  LOG_INFO("RC522 ready, version 0x%02X", readerVersion);
  return true;
}

void setup() {
  LOG_BEGIN();
  initDisplay();
  drawHeader();
  drawClock(true);
  isCardReaderOk = initCardReader();
  beginWiFi();
  beginClock();
  drawFooter(TerminalMode::ATTENDANCE);
  if (!isCardReaderOk) {
    drawReaderError();
    return;
  }
  drawStandby(TerminalMode::ATTENDANCE);
}

// ---------- main-loop ----------
TerminalMode terminalMode = TerminalMode::ATTENDANCE;
bool isShowingResult = false;
uint32_t resultShownAtMs = 0;
uint32_t lastAssignActivityMs = 0;
uint32_t lastStatusRefreshMs = 0;
String lastCardUid;
uint32_t lastCardAtMs = 0;

void enterAssignMode(uint32_t nowMs) {
  terminalMode = TerminalMode::ASSIGN_CARD;
  lastAssignActivityMs = nowMs;
  isShowingResult = false;
  drawStandby(terminalMode);
  drawFooter(terminalMode);
  LOG_INFO("mode: assign card");
}

void exitAssignMode() {
  terminalMode = TerminalMode::ATTENDANCE;
  isShowingResult = false;
  drawStandby(terminalMode);
  drawFooter(terminalMode);
  LOG_INFO("mode: attendance");
}

void applyTouchGesture(TouchGesture gesture, uint32_t nowMs) {
  if (gesture == TouchGesture::NONE) return;
  bool isAssignMode = terminalMode == TerminalMode::ASSIGN_CARD;
  if (isAssignMode) lastAssignActivityMs = nowMs;
  if (isAssignMode && gesture == TouchGesture::DONE_TAP && !isShowingResult) {
    exitAssignMode();
    return;
  }
  if (!isAssignMode && gesture == TouchGesture::HEADER_LONG_PRESS) enterAssignMode(nowMs);
}

void expireAssignMode(uint32_t nowMs) {
  if (terminalMode != TerminalMode::ASSIGN_CARD) return;
  if (nowMs - lastAssignActivityMs < ASSIGN_IDLE_TIMEOUT_MS) return;
  exitAssignMode();
}

void expireResultScreen(uint32_t nowMs) {
  if (!isShowingResult) return;
  if (nowMs - resultShownAtMs < RESULT_SHOW_MS) return;
  isShowingResult = false;
  lastCardAtMs = nowMs;
  drawStandby(terminalMode);
}

void refreshStatusBar(uint32_t nowMs) {
  if (nowMs - lastStatusRefreshMs < STATUS_REFRESH_MS) return;
  lastStatusRefreshMs = nowMs;
  drawClock(false);
  drawFooter(terminalMode);
}

bool isCardInCooldown(const String &uid, uint32_t nowMs) {
  return uid == lastCardUid && nowMs - lastCardAtMs < SAME_CARD_COOLDOWN_MS;
}

void postScanForMode(const String &uid) {
  bool isAssignMode = terminalMode == TerminalMode::ASSIGN_CARD;
  ScanResult scanResult = isAssignMode ? postAssignScan(uid) : postAttendanceScan(uid);
  drawScanResult(scanResult);
  drawFooter(terminalMode);
  isShowingResult = true;
  resultShownAtMs = millis();
  if (isAssignMode) lastAssignActivityMs = millis();
}

void processCard(const String &uid) {
  lastCardUid = uid;
  LOG_INFO("card tapped, mode %s", terminalMode == TerminalMode::ASSIGN_CARD ? "assign" : "attendance");
  drawChecking();
  postScanForMode(uid);
}

void loop() {
  uint32_t nowMs = millis();
  maintainWiFi(nowMs);
  refreshStatusBar(nowMs);
  if (!isCardReaderOk) return;
  applyTouchGesture(readTouchGesture(nowMs), nowMs);
  expireAssignMode(nowMs);
  expireResultScreen(nowMs);
  if (isShowingResult) return;
  String cardUid;
  if (!readCardUid(cardUid)) return;
  if (!isCardInCooldown(cardUid, nowMs)) processCard(cardUid);
  releaseCard();
}
