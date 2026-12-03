#include "config.h"
#include "connectivity.h"
#include <WiFi.h>
#include <time.h>
#include "arduino_secrets.h"

static bool wasWiFiConnected = false;
static uint32_t lastWiFiAttemptMs = 0;

void beginWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  LOG_INFO("Wi-Fi connecting");
}

bool isWiFiConnected() {
  return WiFi.status() == WL_CONNECTED;
}

void maintainWiFi(uint32_t nowMs) {
  if (isWiFiConnected() && !wasWiFiConnected) {
    LOG_INFO("Wi-Fi up, ip %s", WiFi.localIP().toString().c_str());
    wasWiFiConnected = true;
    return;
  }
  if (isWiFiConnected()) return;
  if (wasWiFiConnected) {
    LOG_ERROR("Wi-Fi lost");
    wasWiFiConnected = false;
  }
  if (nowMs - lastWiFiAttemptMs < WIFI_RETRY_MS) return;
  lastWiFiAttemptMs = nowMs;
  WiFi.reconnect();
}

void beginClock() {
  configTzTime(MANILA_TZ, NTP_SERVER_PRIMARY, NTP_SERVER_SECONDARY);
}

bool isClockSynced() {
  return time(nullptr) > CLOCK_VALID_EPOCH;
}

String formatLocalTime(const char *pattern) {
  if (!isClockSynced()) return "";
  time_t nowEpoch = time(nullptr);
  struct tm localTime;
  localtime_r(&nowEpoch, &localTime);
  char formattedTime[40];
  strftime(formattedTime, sizeof(formattedTime), pattern, &localTime);
  return String(formattedTime);
}
