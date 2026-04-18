#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include <time.h>

class WiFiManager {
private:
  Preferences preferences;
  unsigned long lastCheckMs;
  bool isConnected;
  String currentSSID;
  String currentPassword;

public:
  WiFiManager();

  // 초기화 및 설정 로드
  void init();

  // 저장된 WiFi 자격증명 로드
  bool loadCredentials(String& ssid, String& password);

  // WiFi 자격증명 저장
  void saveCredentials(const String& ssid, const String& password);

  // WiFi에 연결
  bool connectToWiFi(const String& ssid, const String& password);

  // WiFi 상태 확인 및 업데이트
  void updateStatus();

  // WiFi 연결 여부 반환
  bool isWiFiConnected();

  // NTP 서버에서 시간 동기화
  bool syncTimeWithNTP();

  // 현재 가능한 WiFi 네트워크 스캔
  void scanNetworks();

  // WiFi 연결 끊기
  void disconnect();

  // 저장된 자격증명 삭제
  void clearCredentials();

  // 현재 연결된 SSID 반환
  String getConnectedSSID();
};

extern WiFiManager wifiManager;

#endif // WIFI_MANAGER_H
