#include "config.h"
#include "display.h"
#include "connectivity.h"

extern TFT_eSPI tft;

constexpr uint16_t rgb(uint8_t red, uint8_t green, uint8_t blue) {
  return ((red & 0xF8) << 8) | ((green & 0xFC) << 3) | (blue >> 3);
}

static const uint16_t C_HEADER = rgb(12, 30, 80);
static const uint16_t C_BLUE = rgb(16, 64, 170);
static const uint16_t C_ACCENT = rgb(90, 170, 255);
static const uint16_t C_GREEN = rgb(12, 120, 50);
static const uint16_t C_RED = rgb(150, 20, 28);
static const uint16_t C_AMBER = rgb(190, 110, 0);
static const uint16_t C_FOOTER = rgb(6, 12, 30);
static const uint16_t C_DIM = rgb(170, 190, 225);
static const uint16_t C_TEAL = rgb(0, 110, 120);
static const uint16_t C_SLATE = rgb(70, 80, 100);

static const int CLOCK_X = 250;
static const int BODY_Y = HEADER_H;
static const int FOOTER_Y = SCREEN_H - FOOTER_H;
static const int BODY_H = FOOTER_Y - BODY_Y;
static const int RES_ICON_X = 92;
static const int RES_TEXT_X = 175;
static const int RES_TEXT_MAX_W = SCREEN_W - RES_TEXT_X - 12;
static const int HINT_LINE_H = 24;
static const int CHIP_W = 96;
static const int CHIP_H = 28;

struct TextStyle {
  const GFXfont *font;
  uint16_t colour;
  uint8_t datum;
};

static const TextStyle TITLE_STYLE = {&FreeSansBold18pt7b, TFT_WHITE, ML_DATUM};
static const TextStyle TITLE_SMALL_STYLE = {&FreeSansBold12pt7b, TFT_WHITE, ML_DATUM};
static const TextStyle NAME_STYLE = {&FreeSansBold18pt7b, TFT_WHITE, ML_DATUM};
static const TextStyle NAME_SMALL_STYLE = {&FreeSansBold12pt7b, TFT_WHITE, ML_DATUM};
static const TextStyle DETAIL_STYLE = {&FreeSans12pt7b, TFT_WHITE, ML_DATUM};
static const TextStyle HINT_STYLE = {&FreeSans9pt7b, TFT_WHITE, ML_DATUM};
static const TextStyle CENTER_TITLE_STYLE = {&FreeSansBold18pt7b, TFT_WHITE, MC_DATUM};
static const TextStyle CENTER_DETAIL_STYLE = {&FreeSans12pt7b, TFT_WHITE, MC_DATUM};
static const TextStyle CENTER_HINT_STYLE = {&FreeSans9pt7b, C_DIM, MC_DATUM};
static const TextStyle LOGO_STYLE = {&FreeSansBold12pt7b, TFT_WHITE, MC_DATUM};
static const TextStyle SCHOOL_STYLE = {&FreeSansBold18pt7b, TFT_WHITE, ML_DATUM};
static const TextStyle SCHOOL_SUBTITLE_STYLE = {&FreeSans9pt7b, C_DIM, ML_DATUM};
static const TextStyle CLOCK_DATE_STYLE = {&FreeSans9pt7b, C_DIM, MR_DATUM};
static const TextStyle CLOCK_TIME_STYLE = {&FreeSansBold18pt7b, TFT_WHITE, MR_DATUM};
static const TextStyle DONE_STYLE = {&FreeSansBold12pt7b, C_AMBER, MC_DATUM};
static const TextStyle CHIP_STYLE = {&FreeSansBold9pt7b, C_GREEN, MC_DATUM};

enum class ResultIcon : uint8_t { CHECK, CROSS, ALERT };

struct ResultScreen {
  uint16_t background;
  const char *title;
  const char *hint;
  ResultIcon icon;
};

static const ResultScreen RESULT_SCREENS[10] = {
  {C_GREEN, "TIME IN", "", ResultIcon::CHECK},
  {C_TEAL, "TIME OUT", "", ResultIcon::CHECK},
  {C_SLATE, "ALREADY RECORDED", "Your tap was already counted.", ResultIcon::CHECK},
  {C_RED, "CARD NOT REGISTERED", "Ask the office to assign this card.", ResultIcon::CROSS},
  {C_RED, "CARD NOT ACCEPTED", "Please tap the card again.", ResultIcon::CROSS},
  {C_RED, "NO ACTIVE SCHOOL YEAR", "Ask the office to set the school year.", ResultIcon::CROSS},
  {C_AMBER, "TOO MANY TAPS", "Please wait a moment, then tap again.", ResultIcon::ALERT},
  {C_AMBER, "CAN'T REACH SERVER", "Please try again.", ResultIcon::ALERT},
  {C_GREEN, "SENT TO MIS", "Check the admin screen.", ResultIcon::CHECK},
  {C_RED, "NO ASSIGNMENT OPEN", "Click Assign on the student in MIS first.", ResultIcon::CROSS},
};

static String lastClockText;
static String lastFooterKey;

static void useTextStyle(const TextStyle &style) {
  tft.setFreeFont(style.font);
  tft.setTextColor(style.colour);
  tft.setTextDatum(style.datum);
}

void drawHeader() {
  tft.fillRect(0, 0, SCREEN_W, HEADER_H, C_HEADER);
  tft.fillCircle(38, 36, 26, TFT_WHITE);
  tft.fillCircle(38, 36, 22, C_BLUE);
  useTextStyle(LOGO_STYLE);
  tft.drawString(SCHOOL_INITIALS, 38, 37);
  useTextStyle(SCHOOL_STYLE);
  tft.drawString(SCHOOL_NAME, 76, 26);
  useTextStyle(SCHOOL_SUBTITLE_STYLE);
  tft.drawString(SCHOOL_SUBTITLE, 77, 54);
}

void drawClock(bool isForced) {
  String timeText = formatLocalTime("%I:%M %p");
  if (!isForced && timeText == lastClockText) return;
  lastClockText = timeText;
  tft.fillRect(CLOCK_X, 0, SCREEN_W - CLOCK_X, HEADER_H, C_HEADER);
  if (timeText.length() == 0) {
    useTextStyle(CLOCK_DATE_STYLE);
    tft.drawString("Syncing clock...", SCREEN_W - 14, HEADER_H / 2);
    return;
  }
  useTextStyle(CLOCK_DATE_STYLE);
  tft.drawString(formatLocalTime("%a, %b %d, %Y"), SCREEN_W - 14, 17);
  useTextStyle(CLOCK_TIME_STYLE);
  tft.drawString(timeText, SCREEN_W - 14, 47);
}

void drawFooter(TerminalMode mode) {
  bool isOnline = isWiFiConnected();
  String wifiLabel = isOnline ? "WiFi OK" : "CONNECTING...";
  String modeLabel = mode == TerminalMode::ASSIGN_CARD ? "ASSIGN CARD" : "ATTENDANCE";
  String footerKey = wifiLabel + "|" + modeLabel;
  if (footerKey == lastFooterKey) return;
  lastFooterKey = footerKey;

  int centerY = FOOTER_Y + FOOTER_H / 2;
  tft.fillRect(0, FOOTER_Y, SCREEN_W, FOOTER_H, C_FOOTER);
  tft.setTextFont(2);
  tft.setTextDatum(ML_DATUM);
  tft.setTextColor(isOnline ? TFT_GREEN : TFT_ORANGE, C_FOOTER);
  tft.drawString(wifiLabel, 10, centerY);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(C_DIM, C_FOOTER);
  tft.drawString(TERMINAL_NAME, SCREEN_W / 2, centerY);
  tft.setTextDatum(MR_DATUM);
  tft.setTextColor(TFT_YELLOW, C_FOOTER);
  tft.drawString(modeLabel, SCREEN_W - 10, centerY);
}

static void drawCardIcon(uint16_t centerY) {
  int centerX = SCREEN_W / 2;
  tft.fillRoundRect(centerX - 18, centerY - 22, 52, 36, 5, TFT_WHITE);
  tft.fillRoundRect(centerX - 15, centerY - 19, 46, 30, 3, C_BLUE);
  tft.fillRect(centerX - 15, centerY - 12, 46, 6, TFT_WHITE);
  for (int i = 0; i < 3; i++) {
    int outerRadius = 13 + i * 9;
    tft.drawArc(centerX - 18, centerY - 4, outerRadius, outerRadius - 4, 50, 130, TFT_WHITE, C_BLUE, true);
  }
}

static void drawAttendanceStandby() {
  int centerX = SCREEN_W / 2;
  int circleY = BODY_Y + 72;
  tft.fillRect(0, BODY_Y, SCREEN_W, BODY_H, C_BLUE);
  tft.fillCircle(centerX, circleY, 58, C_ACCENT);
  tft.fillCircle(centerX, circleY, 52, C_BLUE);
  drawCardIcon(circleY + 4);
  useTextStyle(CENTER_TITLE_STYLE);
  tft.drawString("SCAN YOUR CARD", centerX, BODY_Y + 155);
  useTextStyle(CENTER_HINT_STYLE);
  tft.drawString("Tap your card on the reader below", centerX, BODY_Y + 185);
  int arrowY = BODY_Y + 199;
  tft.fillTriangle(centerX - 12, arrowY, centerX + 12, arrowY, centerX, arrowY + 14, C_ACCENT);
}

static void drawAssignStandby() {
  int centerX = SCREEN_W / 2;
  tft.fillRect(0, BODY_Y, SCREEN_W, BODY_H, C_AMBER);
  useTextStyle(CENTER_TITLE_STYLE);
  tft.drawString("ASSIGN CARD MODE", centerX, BODY_Y + 50);
  useTextStyle(CENTER_DETAIL_STYLE);
  tft.drawString("Tap a card to send it to MIS", centerX, BODY_Y + 100);
  useTextStyle(CENTER_HINT_STYLE);
  String idleHint = "Back to attendance after " + String(ASSIGN_IDLE_TIMEOUT_MS / 1000) + " s idle";
  tft.drawString(idleHint, centerX, BODY_Y + 130);
  tft.fillRoundRect(DONE_BUTTON_X, DONE_BUTTON_Y, DONE_BUTTON_W, DONE_BUTTON_H, 8, TFT_WHITE);
  useTextStyle(DONE_STYLE);
  tft.drawString("DONE", DONE_BUTTON_X + DONE_BUTTON_W / 2, DONE_BUTTON_Y + DONE_BUTTON_H / 2);
}

void drawStandby(TerminalMode mode) {
  if (mode == TerminalMode::ASSIGN_CARD) {
    drawAssignStandby();
    return;
  }
  drawAttendanceStandby();
}

void drawChecking() {
  tft.fillRect(0, BODY_Y, SCREEN_W, BODY_H, C_BLUE);
  useTextStyle(CENTER_TITLE_STYLE);
  tft.drawString("Checking...", SCREEN_W / 2, BODY_Y + BODY_H / 2);
}

void drawReaderError() {
  tft.fillRect(0, BODY_Y, SCREEN_W, BODY_H, C_RED);
  useTextStyle(CENTER_TITLE_STYLE);
  tft.drawString("RFID READER NOT FOUND", SCREEN_W / 2, BODY_Y + 90);
  useTextStyle(CENTER_DETAIL_STYLE);
  tft.drawString("Check the RC522 wiring", SCREEN_W / 2, BODY_Y + 140);
}

static void drawResultIcon(ResultIcon icon, uint16_t background) {
  int centerX = RES_ICON_X;
  int centerY = BODY_Y + BODY_H / 2;
  tft.fillCircle(centerX, centerY, 48, TFT_WHITE);
  tft.fillCircle(centerX, centerY, 42, background);
  if (icon == ResultIcon::CHECK) {
    tft.drawWideLine(centerX - 20, centerY + 2, centerX - 6, centerY + 17, 8, TFT_WHITE, background);
    tft.drawWideLine(centerX - 6, centerY + 17, centerX + 22, centerY - 15, 8, TFT_WHITE, background);
    return;
  }
  if (icon == ResultIcon::CROSS) {
    tft.drawWideLine(centerX - 16, centerY - 16, centerX + 16, centerY + 16, 8, TFT_WHITE, background);
    tft.drawWideLine(centerX + 16, centerY - 16, centerX - 16, centerY + 16, 8, TFT_WHITE, background);
    return;
  }
  tft.drawWideLine(centerX, centerY - 20, centerX, centerY + 6, 8, TFT_WHITE, background);
  tft.fillCircle(centerX, centerY + 20, 5, TFT_WHITE);
}

// Leaves the chosen font active so the caller only has to draw.
static String fitNameToWidth(const String &studentName) {
  useTextStyle(NAME_STYLE);
  if (tft.textWidth(studentName) <= RES_TEXT_MAX_W) return studentName;
  useTextStyle(NAME_SMALL_STYLE);
  if (tft.textWidth(studentName) <= RES_TEXT_MAX_W) return studentName;
  String fittedName = studentName;
  while (fittedName.length() > 1 && tft.textWidth(fittedName + "...") > RES_TEXT_MAX_W) {
    fittedName.remove(fittedName.length() - 1);
  }
  return fittedName + "...";
}

static void drawTitle(const char *title) {
  useTextStyle(TITLE_STYLE);
  if (tft.textWidth(title) > RES_TEXT_MAX_W) useTextStyle(TITLE_SMALL_STYLE);
  tft.drawString(title, RES_TEXT_X, BODY_Y + 40);
}

static void drawHint(const String &hint, int lineY) {
  useTextStyle(HINT_STYLE);
  int splitIndex = hint.lastIndexOf(' ');
  bool isOneLine = tft.textWidth(hint) <= RES_TEXT_MAX_W || splitIndex <= 0;
  if (isOneLine) {
    tft.drawString(hint, RES_TEXT_X, lineY);
    return;
  }
  while (splitIndex > 0 && tft.textWidth(hint.substring(0, splitIndex)) > RES_TEXT_MAX_W) {
    splitIndex = hint.lastIndexOf(' ', splitIndex - 1);
  }
  if (splitIndex <= 0) splitIndex = hint.lastIndexOf(' ');
  tft.drawString(hint.substring(0, splitIndex), RES_TEXT_X, lineY);
  tft.drawString(hint.substring(splitIndex + 1), RES_TEXT_X, lineY + HINT_LINE_H);
}

static bool isStudentOutcome(ScanOutcome outcome) {
  return outcome == ScanOutcome::TIME_IN || outcome == ScanOutcome::TIME_OUT ||
         outcome == ScanOutcome::ALREADY_RECORDED;
}

static bool isCardLineOutcome(ScanOutcome outcome) {
  return outcome == ScanOutcome::NOT_REGISTERED || outcome == ScanOutcome::CARD_REJECTED ||
         outcome == ScanOutcome::ASSIGN_SENT || outcome == ScanOutcome::ASSIGN_WINDOW_CLOSED;
}

static void drawStatusChip(const ScanResult &result, int lineY) {
  bool isLate = result.attendanceStatus == "LATE";
  if (!isLate && result.attendanceStatus != "PRESENT") return;
  useTextStyle(DETAIL_STYLE);
  int chipX = RES_TEXT_X + tft.textWidth(result.scanTime) + 14;
  tft.fillRoundRect(chipX, lineY - CHIP_H / 2, CHIP_W, CHIP_H, 6, TFT_WHITE);
  TextStyle chipStyle = CHIP_STYLE;
  chipStyle.colour = isLate ? C_AMBER : C_GREEN;
  useTextStyle(chipStyle);
  tft.drawString(result.attendanceStatus, chipX + CHIP_W / 2, lineY);
}

static void drawStudentLines(const ScanResult &result, const ResultScreen &screen) {
  String shownName = fitNameToWidth(result.studentName);
  tft.drawString(shownName, RES_TEXT_X, BODY_Y + 92);
  useTextStyle(DETAIL_STYLE);
  if (result.gradeSection.length() > 0) tft.drawString(result.gradeSection, RES_TEXT_X, BODY_Y + 128);
  if (result.scanTime.length() == 0) {
    drawHint(screen.hint, BODY_Y + 175);
    return;
  }
  tft.drawString(result.scanTime, RES_TEXT_X, BODY_Y + 175);
  if (result.outcome == ScanOutcome::TIME_IN) drawStatusChip(result, BODY_Y + 175);
}

static void drawNoticeLines(const ScanResult &result, const ResultScreen &screen) {
  drawHint(screen.hint, BODY_Y + 100);
  if (!isCardLineOutcome(result.outcome)) return;
  useTextStyle(HINT_STYLE);
  tft.drawString("Card: " + result.uid, RES_TEXT_X, BODY_Y + 170);
}

void drawScanResult(const ScanResult &result) {
  const ResultScreen &screen = RESULT_SCREENS[static_cast<uint8_t>(result.outcome)];
  tft.fillRect(0, BODY_Y, SCREEN_W, BODY_H, screen.background);
  drawResultIcon(screen.icon, screen.background);
  drawTitle(screen.title);
  if (isStudentOutcome(result.outcome) && result.studentName.length() > 0) {
    drawStudentLines(result, screen);
    return;
  }
  drawNoticeLines(result, screen);
}
