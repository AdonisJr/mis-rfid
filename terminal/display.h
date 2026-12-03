#pragma once
#include "api_client.h"

enum class TerminalMode : uint8_t { ATTENDANCE, ASSIGN_CARD };

void drawHeader();
void drawClock(bool isForced);
void drawFooter(TerminalMode mode);
void drawStandby(TerminalMode mode);
void drawChecking();
void drawScanResult(const ScanResult &result);
void drawReaderError();
