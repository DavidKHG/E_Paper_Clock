#include "time_manager.h"
#include "config.h"

TimeManager timeManager;

TimeManager::TimeManager()
  : lastUpdateMs(0), lastSyncMs(0), systemTime(0) {}

void TimeManager::init() {
  // 초기 시간을 ESP32 내부 시계로 설정 (미동기 상태)
  systemTime = 0;
  lastUpdateMs = millis();
  lastSyncMs = millis();
}

void TimeManager::update() {
  unsigned long currentMs = millis();
  unsigned long elapsedMs = currentMs - lastUpdateMs;

  // 1초 이상 경과했으면 시간 업데이트
  if (elapsedMs >= 1000) {
    systemTime += elapsedMs / 1000;
    lastUpdateMs = currentMs;
  }
}

time_t TimeManager::getCurrentTime() {
  return systemTime;
}

String TimeManager::formatTime(time_t t) {
  struct tm* timeinfo = localtime(&t);
  char buffer[20];
  strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", timeinfo);
  return String(buffer);
}

String TimeManager::formatTimeOnly(time_t t) {
  struct tm* timeinfo = localtime(&t);
  char buffer[10];
  strftime(buffer, sizeof(buffer), "%H:%M:%S", timeinfo);
  return String(buffer);
}

String TimeManager::formatDateOnly(time_t t) {
  struct tm* timeinfo = localtime(&t);
  char buffer[20];
  strftime(buffer, sizeof(buffer), "%Y-%m-%d (%a)", timeinfo);
  return String(buffer);
}

bool TimeManager::shouldSyncTime() {
  unsigned long elapsedSeconds = (millis() - lastSyncMs) / 1000;
  return elapsedSeconds >= (NTP_UPDATE_INTERVAL_HOURS * 3600);
}

bool TimeManager::shouldUpdateDisplay() {
  // 1초마다 true 반환
  static unsigned long lastDisplayUpdateMs = 0;
  unsigned long currentMs = millis();

  if (currentMs - lastDisplayUpdateMs >= 1000) {
    lastDisplayUpdateMs = currentMs;
    return true;
  }
  return false;
}

void TimeManager::setSyncTime(time_t newTime) {
  systemTime = newTime;
  lastSyncMs = millis();
}

String TimeManager::getLastSyncTime() {
  // 1시간 주기이므로, 마지막 동기화 이후 경과시간 계산
  unsigned long elapsedMs = millis() - lastSyncMs;
  unsigned long elapsedSeconds = elapsedMs / 1000;

  char buffer[20];
  snprintf(buffer, sizeof(buffer), "%.1f hours ago", (float)elapsedSeconds / 3600.0f);
  return String(buffer);
}
