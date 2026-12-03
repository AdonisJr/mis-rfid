#include "config.h"
#include "api_client.h"
#include "connectivity.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "arduino_secrets.h"

static const char *const DIRECTION_IN = "in";
static const char *const DIRECTION_OUT = "out";
static const uint8_t SCANNED_AT_MIN_LENGTH = 16;
static const uint8_t SCANNED_AT_SEPARATOR_INDEX = 10;
static const uint8_t SCANNED_AT_HOUR_INDEX = 11;
static const uint8_t SCANNED_AT_MINUTE_INDEX = 14;

static WiFiClient serverClient;

struct ServerReply {
  int statusCode;
  String body;
};

static bool openServerRequest(HTTPClient &http, const char *path) {
  if (!isWiFiConnected()) return false;
  http.setReuse(false);
  http.setConnectTimeout(HTTP_TIMEOUT_MS);
  http.setTimeout(HTTP_TIMEOUT_MS);
  return http.begin(serverClient, SERVER_HOST, SERVER_PORT, path);
}

static ServerReply sendServerRequest(HTTPClient &http, const String &body) {
  ServerReply reply;
  reply.statusCode = http.POST(body);
  reply.body = reply.statusCode > 0 ? http.getString() : "";
  http.end();
  if (reply.statusCode < 1) LOG_ERROR("POST failed, status %d", reply.statusCode);
  else LOG_INFO("POST answered %d", reply.statusCode);
  return reply;
}

static String buildAttendanceBody(const String &uid) {
  JsonDocument requestDoc;
  requestDoc["rfid"] = uid;
  String requestBody;
  serializeJson(requestDoc, requestBody);
  return requestBody;
}

static String formatManilaTime(const String &scannedAt) {
  if (scannedAt.length() < SCANNED_AT_MIN_LENGTH || scannedAt.charAt(SCANNED_AT_SEPARATOR_INDEX) != 'T') return "";
  int utcHour = scannedAt.substring(SCANNED_AT_HOUR_INDEX, SCANNED_AT_HOUR_INDEX + 2).toInt();
  int manilaHour = (utcHour + MANILA_UTC_OFFSET_HOURS) % 24;
  int displayHour = manilaHour % 12 == 0 ? 12 : manilaHour % 12;
  const char *meridiem = manilaHour < 12 ? "AM" : "PM";
  int minute = scannedAt.substring(SCANNED_AT_MINUTE_INDEX, SCANNED_AT_MINUTE_INDEX + 2).toInt();
  char formattedTime[12];
  snprintf(formattedTime, sizeof(formattedTime), "%02d:%02d %s", displayHour, minute, meridiem);
  return String(formattedTime);
}

static void readStudentFields(JsonObjectConst student, ScanResult &result) {
  String firstName = student["first_name"] | "";
  String lastName = student["last_name"] | "";
  result.studentName = firstName + " " + lastName;
  JsonObjectConst enrollment = student["current_enrollment"];
  if (enrollment.isNull()) return;
  String gradeName = enrollment["grade_level"]["name"] | "";
  String sectionName = enrollment["section"]["name"] | "";
  result.gradeSection = gradeName + " - " + sectionName;
}

static ScanOutcome readDirectionOutcome(const char *direction) {
  if (strcmp(direction, DIRECTION_IN) == 0) return ScanOutcome::TIME_IN;
  if (strcmp(direction, DIRECTION_OUT) == 0) return ScanOutcome::TIME_OUT;
  return ScanOutcome::SERVER_UNREACHABLE;
}

static void readAttendanceBody(const String &body, ScanResult &result) {
  JsonDocument responseDoc;
  DeserializationError parseError = deserializeJson(responseDoc, body);
  if (parseError) {
    LOG_ERROR("scan reply not JSON: %s", parseError.c_str());
    return;
  }
  readStudentFields(responseDoc["student"], result);
  String attendanceStatus = responseDoc["attendance"]["status"] | "";
  attendanceStatus.toUpperCase();
  result.attendanceStatus = attendanceStatus;
  JsonObjectConst scan = responseDoc["scan"];
  if (scan.isNull()) {
    result.outcome = ScanOutcome::ALREADY_RECORDED;
    return;
  }
  result.outcome = readDirectionOutcome(scan["direction"] | "");
  result.scanTime = formatManilaTime(scan["scanned_at"] | "");
}

static ScanOutcome readValidationOutcome(const String &body) {
  JsonDocument responseDoc;
  if (deserializeJson(responseDoc, body)) return ScanOutcome::CARD_REJECTED;
  bool hasSchoolYearError = !responseDoc["errors"]["school_year"].isNull();
  return hasSchoolYearError ? ScanOutcome::NO_SCHOOL_YEAR : ScanOutcome::CARD_REJECTED;
}

static void classifyAttendanceReply(const ServerReply &reply, ScanResult &result) {
  switch (reply.statusCode) {
    case HTTP_CODE_OK:
      readAttendanceBody(reply.body, result);
      break;
    case HTTP_CODE_NOT_FOUND:
      result.outcome = ScanOutcome::NOT_REGISTERED;
      break;
    case HTTP_CODE_UNPROCESSABLE_ENTITY:
      result.outcome = readValidationOutcome(reply.body);
      break;
    case HTTP_CODE_TOO_MANY_REQUESTS:
      result.outcome = ScanOutcome::TOO_MANY_TAPS;
      break;
    default:
      result.outcome = ScanOutcome::SERVER_UNREACHABLE;
  }
}

static ScanOutcome classifyAssignStatus(int statusCode) {
  switch (statusCode) {
    case HTTP_CODE_OK:
      return ScanOutcome::ASSIGN_SENT;
    case HTTP_CODE_FORBIDDEN:
      return ScanOutcome::ASSIGN_WINDOW_CLOSED;
    case HTTP_CODE_UNPROCESSABLE_ENTITY:
      return ScanOutcome::CARD_REJECTED;
    case HTTP_CODE_TOO_MANY_REQUESTS:
      return ScanOutcome::TOO_MANY_TAPS;
    default:
      return ScanOutcome::SERVER_UNREACHABLE;
  }
}

ScanResult postAttendanceScan(const String &uid) {
  ScanResult result;
  result.uid = uid;
  HTTPClient http;
  if (!openServerRequest(http, ATTENDANCE_SCAN_PATH)) return result;
  http.addHeader(CONTENT_TYPE_HEADER, JSON_CONTENT_TYPE);
  classifyAttendanceReply(sendServerRequest(http, buildAttendanceBody(uid)), result);
  return result;
}

ScanResult postAssignScan(const String &uid) {
  ScanResult result;
  result.uid = uid;
  HTTPClient http;
  if (!openServerRequest(http, ASSIGN_SCAN_PATH)) return result;
  http.addHeader(CONTENT_TYPE_HEADER, FORM_CONTENT_TYPE);
  ServerReply reply = sendServerRequest(http, String(FORM_RFID_PREFIX) + uid);
  result.outcome = classifyAssignStatus(reply.statusCode);
  return result;
}
