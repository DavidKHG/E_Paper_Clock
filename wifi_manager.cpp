#include "wifi_manager.h"
#include "time_manager.h"
#include "config.h"

WiFiManager wifiManager;

WiFiManager::WiFiManager()
  : lastCheckMs(0), isConnected(false) {}

void WiFiManager::init() {
  preferences.begin(PREFERENCES_NS, false);
  WiFi.mode(WIFI_STA);
  lastCheckMs = millis();

  // 저장된 자격증명 로드 및 연결 시도
  if (loadCredentials(currentSSID, currentPassword)) {
    Serial.println("[WiFi] Found saved credentials for: " + currentSSID);
    connectToWiFi(currentSSID, currentPassword);
  } else {
    Serial.println("[WiFi] No saved credentials found");
    Serial.println("[WiFi] Please use 'wifi set SSID PASSWORD' command to configure WiFi");
  }
}

bool WiFiManager::loadCredentials(String& ssid, String& password) {
  String savedSSID = preferences.getString(PREFERENCES_SSID_KEY, "");
  String savedPassword = preferences.getString(PREFERENCES_PASS_KEY, "");

  if (savedSSID.length() > 0 && savedPassword.length() > 0) {
    ssid = savedSSID;
    password = savedPassword;
    return true;
  }
  return false;
}

void WiFiManager::saveCredentials(const String& ssid, const String& password) {
  preferences.putString(PREFERENCES_SSID_KEY, ssid);
  preferences.putString(PREFERENCES_PASS_KEY, password);
  currentSSID = ssid;
  currentPassword = password;
}

bool WiFiManager::connectToWiFi(const String& ssid, const String& password) {
  Serial.println("[WiFi] Connecting to: " + ssid);

  WiFi.disconnect(true);  // 기존 연결 끊기
  delay(100);

  WiFi.begin(ssid.c_str(), password.c_str());

  // 최대 10초 대기하며 연결 시도
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("[WiFi] Connected! IP: " + WiFi.localIP().toString());
    isConnected = true;

    // WiFi 연결 후 네트워크 완전 안정화 대기 (DNS 준비 등)
    Serial.println("[WiFi] Waiting for network stabilization...");
    delay(1000);  // 네트워크 스택 안정화 대기

    // 연결 성공 시 NTP 동기화
    Serial.println("[WiFi] Performing initial NTP sync after WiFi connection...");

    // NTP 동기화 시도 (최대 3회)
    for (int i = 0; i < 3; i++) {
      if (syncTimeWithNTP()) {
        // NTP 동기화 성공 - timeManager에 시간 전달
        time_t now = time(nullptr);
        timeManager.setSyncTime(now);
        Serial.println("[WiFi] NTP sync successful on attempt " + String(i + 1));
        return true;
      }
      Serial.println("[WiFi] Retrying NTP sync... (" + String(i + 2) + "/3)");
      delay(1000);  // 재시도 전 대기
    }

    // 동기화 실패 시에도 연결 상태는 유지
    Serial.println("[WiFi] NTP sync attempts completed (WiFi connection maintained)");
    return true;
  } else {
    Serial.println("[WiFi] Failed to connect");
    isConnected = false;
    return false;
  }
}

void WiFiManager::updateStatus() {
  unsigned long currentMs = millis();
  if (currentMs - lastCheckMs >= WIFI_CHECK_INTERVAL_MS) {
    lastCheckMs = currentMs;

    // 현재 WiFi 상태 확인
    bool newStatus = (WiFi.status() == WL_CONNECTED);

    // 상태 변경이 있으면 로그 출력
    if (newStatus != isConnected) {
      isConnected = newStatus;
      if (isConnected) {
        Serial.println("[WiFi] Connected!");
      } else {
        Serial.println("[WiFi] Disconnected!");
      }
    }

    // 연결이 끊어졌으면 재연결 시도
    if (!newStatus && currentSSID.length() > 0) {
      connectToWiFi(currentSSID, currentPassword);
    }
  }
}

bool WiFiManager::isWiFiConnected() {
  return (WiFi.status() == WL_CONNECTED);
}

bool WiFiManager::syncTimeWithNTP() {
  if (!isWiFiConnected()) {
    Serial.println("[NTP] WiFi not connected, cannot sync");
    return false;
  }

  Serial.println("[NTP] Syncing with " + String(NTP_SERVER));

  // configTime(timezone, daylightOffset, server)
  // 한국 시간대: UTC+9
  configTime(9 * 3600, 0, NTP_SERVER);

  // 시간 동기화 완료 대기 (최대 10초)
  time_t now = time(nullptr);
  int attempts = 0;

  Serial.print("[NTP] Waiting for time sync");
  while (now < 86400 && attempts < 20) {  // 유닉스 타임이 1일 이상이면 유효
    delay(500);
    now = time(nullptr);
    attempts++;
    Serial.print(".");
  }
  Serial.println();

  if (now > 86400) {
    char timeStr[50];
    struct tm* timeinfo = localtime(&now);
    strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M:%S", timeinfo);
    Serial.println("[NTP] Time synced successfully: " + String(timeStr));
    return true;
  } else {
    Serial.println("[NTP] Sync failed - time value: " + String(now) + " (need > 86400)");
    Serial.println("[NTP] Check: WiFi connection, DNS resolution, NTP server reachability");
    return false;
  }
}

void WiFiManager::scanNetworks() {
  Serial.println("[WiFi] Scanning networks...");
  int n = WiFi.scanNetworks();
  Serial.println("[WiFi] Found " + String(n) + " networks:");
  for (int i = 0; i < n; i++) {
    Serial.println("  [" + String(i) + "] " +
                   WiFi.SSID(i) + " (RSSI: " +
                   String(WiFi.RSSI(i)) + " dBm)");
  }
}

void WiFiManager::disconnect() {
  WiFi.disconnect(true);  // true = WiFi radio 끄기
  isConnected = false;
  Serial.println("[WiFi] Disconnected");
}

void WiFiManager::clearCredentials() {
  preferences.remove(PREFERENCES_SSID_KEY);
  preferences.remove(PREFERENCES_PASS_KEY);
  currentSSID = "";
  currentPassword = "";
  Serial.println("[Preferences] Credentials cleared");
}

String WiFiManager::getConnectedSSID() {
  if (isWiFiConnected()) {
    return WiFi.SSID();
  }
  return "Not connected";
}
