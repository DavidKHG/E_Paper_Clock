#ifndef TIME_MANAGER_H
#define TIME_MANAGER_H

#include <time.h>
#include <Arduino.h>

class TimeManager {
private:
  unsigned long lastUpdateMs;
  unsigned long lastSyncMs;
  time_t systemTime;

public:
  TimeManager();

  // 초기화
  void init();

  // 시간 업데이트 (메인 루프에서 계속 호출)
  void update();

  // 현재 시간 반환 (초 단위)
  time_t getCurrentTime();

  // 현재 시간을 "YYYY-MM-DD HH:MM:SS" 형식으로 반환
  String formatTime(time_t t);

  // 현재 시간을 "HH:MM:SS" 형식으로 반환
  String formatTimeOnly(time_t t);

  // 현재 날짜를 "YYYY-MM-DD" 형식으로 반환
  String formatDateOnly(time_t t);

  // NTP 동기화 필요 여부
  bool shouldSyncTime();

  // 디스플레이 업데이트 필요 여부 (1초마다 true)
  bool shouldUpdateDisplay();

  // NTP 동기화 완료 (외부에서 호출)
  void setSyncTime(time_t newTime);

  // 마지막 동기화 시간 반환
  String getLastSyncTime();
};

extern TimeManager timeManager;

#endif // TIME_MANAGER_H
