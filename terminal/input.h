#pragma once
#include <Arduino.h>
#include <MFRC522.h>

enum class TouchGesture : uint8_t { NONE, TOUCH, HEADER_LONG_PRESS, DONE_TAP };

bool readCardUid(String &uid);
void releaseCard();
String formatUid(const MFRC522::Uid &cardUid);
TouchGesture readTouchGesture(uint32_t nowMs);
