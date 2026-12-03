#pragma once
#include <Arduino.h>

void beginWiFi();
void maintainWiFi(uint32_t nowMs);
bool isWiFiConnected();
void beginClock();
bool isClockSynced();
String formatLocalTime(const char *pattern);
