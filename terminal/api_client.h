#pragma once
#include <Arduino.h>

enum class ScanOutcome : uint8_t {
  TIME_IN,
  TIME_OUT,
  ALREADY_RECORDED,
  NOT_REGISTERED,
  CARD_REJECTED,
  NO_SCHOOL_YEAR,
  TOO_MANY_TAPS,
  SERVER_UNREACHABLE,
  ASSIGN_SENT,
  ASSIGN_WINDOW_CLOSED
};

struct ScanResult {
  ScanOutcome outcome = ScanOutcome::SERVER_UNREACHABLE;
  String uid;
  String studentName;
  String gradeSection;
  String scanTime;
  String attendanceStatus;
};

ScanResult postAttendanceScan(const String &uid);
ScanResult postAssignScan(const String &uid);
