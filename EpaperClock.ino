#include "config.h"
#include "time_manager.h"
#include "display_manager.h"
#include "wifi_manager.h"
#include "cli_interface.h"

// ============== 타이밍 관련 변수 ==============
static unsigned long lastWiFiCheckMs = 0;
static unsigned long lastBootButtonCheckMs = 0;
static bool lastBootButtonState = HIGH;

#define BOOT_BUTTON_PIN 0
#define BOOT_BUTTON_DEBOUNCE_MS 200

void setup() {
  // Serial 초기화
  Serial.begin(SERIAL_BAUD_RATE);
  delay(1000);

  // Boot 버튼 초기화
  pinMode(BOOT_BUTTON_PIN, INPUT_PULLUP);

  Serial.println("\n\n[SETUP] E-Paper Clock Initializing...");

  // 시간 관리자 초기화
  Serial.println("[SETUP] Initializing Time Manager...");
  timeManager.init();

  // 디스플레이 초기화 (SPI 설정 포함)
  Serial.println("[SETUP] Initializing Display...");
  displayManager.init();

  // WiFi 관리자 초기화
  Serial.println("[SETUP] Initializing WiFi Manager...");
  wifiManager.init();

  // WiFi 연결 여부 확인
  if (!wifiManager.isWiFiConnected()) {
    Serial.println("\n[SETUP] WARNING: WiFi not connected!");
    Serial.println("[SETUP] Time synchronization not available yet.");
    Serial.println("[SETUP] Configure WiFi using Serial console:");
    Serial.println("[SETUP]   > wifi set <SSID> <PASSWORD>");
    Serial.println();
  } else {
    // WiFi 연결되면 디스플레이 갱신
    Serial.println("[SETUP] Updating display with synced time...");
    String dateStr = timeManager.formatDateOnly(timeManager.getCurrentTime());
    String timeStr = timeManager.formatTimeOnly(timeManager.getCurrentTime());
    displayManager.updateDisplay(dateStr, timeStr, true, true);  // forceFullRefresh = true
  }

  // CLI 초기화
  Serial.println("[SETUP] Initializing CLI...");
  cliInterface.init();
  Serial.print("> ");

  Serial.println("[SETUP] Initialization complete!");
}

void loop() {
  unsigned long currentMs = millis();

  // ============== CLI 입력 처리 ==============
  cliInterface.handleInput();

  // ============== Boot 버튼 확인 (시간 동기화) ==============
  checkBootButton(currentMs);

  // ============== 시간 업데이트 (항상) ==============
  timeManager.update();

  // ============== WiFi 상태 체크 (5분 주기) ==============
  if (currentMs - lastWiFiCheckMs >= WIFI_CHECK_INTERVAL_MS) {
    lastWiFiCheckMs = currentMs;
    wifiManager.updateStatus();

    // NTP 동기화 필요 시
    if (wifiManager.isWiFiConnected() && timeManager.shouldSyncTime()) {
      if (wifiManager.syncTimeWithNTP()) {
        time_t now = time(nullptr);
        timeManager.setSyncTime(now);
        Serial.println("[MAIN] Time synchronized with NTP");
      }
    }
  }

  // ============== 디스플레이 갱신 (time_manager에서 1초 주기 판정) ==============
  if (timeManager.shouldUpdateDisplay()) {
    String dateStr = timeManager.formatDateOnly(timeManager.getCurrentTime());
    String timeStr = timeManager.formatTimeOnly(timeManager.getCurrentTime());
    bool isConnected = wifiManager.isWiFiConnected();

    displayManager.updateDisplay(dateStr, timeStr, isConnected);
  }

  // CPU 부하 감소
  delay(10);
}

void checkBootButton(unsigned long currentMs) {
  // 디바운싱: 200ms 이상 경과 후에만 체크
  if (currentMs - lastBootButtonCheckMs < BOOT_BUTTON_DEBOUNCE_MS) {
    return;
  }

  bool currentState = digitalRead(BOOT_BUTTON_PIN);

  // Boot 버튼 누름 감지 (HIGH -> LOW)
  if (lastBootButtonState == HIGH && currentState == LOW) {
    lastBootButtonCheckMs = currentMs;
    lastBootButtonState = currentState;

    // 시간 동기화 실행
    Serial.println("\n[BOOT] Boot button pressed - syncing time...");
    if (wifiManager.isWiFiConnected()) {
      if (wifiManager.syncTimeWithNTP()) {
        time_t now = time(nullptr);
        timeManager.setSyncTime(now);

        // 디스플레이 강제 갱신
        String dateStr = timeManager.formatDateOnly(timeManager.getCurrentTime());
        String timeStr = timeManager.formatTimeOnly(timeManager.getCurrentTime());
        bool isConnected = wifiManager.isWiFiConnected();
        displayManager.updateDisplay(dateStr, timeStr, isConnected, true);

        Serial.println("[BOOT] Time synchronized successfully!");
      } else {
        Serial.println("[BOOT] Failed to sync time");
      }
    } else {
      Serial.println("[BOOT] WiFi not connected - cannot sync");
    }
    Serial.print("> ");
  } else if (lastBootButtonState == LOW && currentState == HIGH) {
    // 버튼 놓음
    lastBootButtonCheckMs = currentMs;
    lastBootButtonState = currentState;
  }
}
