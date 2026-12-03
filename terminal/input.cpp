#include "config.h"
#include "input.h"
#include <MFRC522.h>

extern TFT_eSPI tft;
extern MFRC522 rfid;

static bool isTouchHeld = false;
static bool hasLongPressFired = false;
static bool isHeaderPress = false;
static uint32_t touchStartMs = 0;
static uint32_t lastTouchSeenMs = 0;

bool readCardUid(String &uid) {
  if (!rfid.PICC_IsNewCardPresent()) return false;
  if (!rfid.PICC_ReadCardSerial()) return false;
  uid = formatUid(rfid.uid);
  return true;
}

void releaseCard() {
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}

String formatUid(const MFRC522::Uid &cardUid) {
  String uidText;
  for (byte i = 0; i < cardUid.size; i++) {
    if (cardUid.uidByte[i] < 0x10) uidText += "0";
    uidText += String(cardUid.uidByte[i], HEX);
    if (i < cardUid.size - 1) uidText += ":";
  }
  uidText.toUpperCase();
  return uidText;
}

static bool isDoneButtonArea(uint16_t touchX, uint16_t touchY) {
  bool isInsideX = touchX >= DONE_BUTTON_X && touchX < DONE_BUTTON_X + DONE_BUTTON_W;
  bool isInsideY = touchY >= DONE_BUTTON_Y && touchY < DONE_BUTTON_Y + DONE_BUTTON_H;
  return isInsideX && isInsideY;
}

static void startTouch(uint16_t touchX, uint16_t touchY) {
  isTouchHeld = true;
  hasLongPressFired = false;
  touchStartMs = lastTouchSeenMs;
  isHeaderPress = touchY < HEADER_H;
}

TouchGesture readTouchGesture(uint32_t nowMs) {
  uint16_t touchX = 0;
  uint16_t touchY = 0;
  bool isTouched = tft.getTouch(&touchX, &touchY);
  if (isTouched) lastTouchSeenMs = nowMs;
  if (isTouched && !isTouchHeld) {
    startTouch(touchX, touchY);
    return isDoneButtonArea(touchX, touchY) ? TouchGesture::DONE_TAP : TouchGesture::TOUCH;
  }
  if (isTouched) {
    bool isLongPressDue = isHeaderPress && !hasLongPressFired && nowMs - touchStartMs >= HEADER_LONG_PRESS_MS;
    if (!isLongPressDue) return TouchGesture::NONE;
    hasLongPressFired = true;
    return TouchGesture::HEADER_LONG_PRESS;
  }
  if (isTouchHeld && nowMs - lastTouchSeenMs > TOUCH_RELEASE_GRACE_MS) {
    isTouchHeld = false;
    hasLongPressFired = false;
  }
  return TouchGesture::NONE;
}
