#include "display_manager.h"
#include "config.h"

// ============== SPI 설정 (Waveshare ESP32 Driver Board) ==============
#if defined(ESP32) && defined(USE_HSPI_FOR_EPD)
SPIClass hspi(HSPI);
#endif

// ============== 전역 display 객체 선언 ==============
#if defined(ESP32)
GxEPD2_DISPLAY_CLASS<GxEPD2_DRIVER_CLASS, MAX_HEIGHT(GxEPD2_DRIVER_CLASS)> display(
  GxEPD2_DRIVER_CLASS(/*CS=*/ 15, /*DC=*/ 27, /*RST=*/ 26, /*BUSY=*/ 25)
);
#endif

DisplayManager displayManager;

DisplayManager::DisplayManager()
  : lastUpdateMs(0), lastWiFiStatus(false), needsFullRefresh(true) {}

DisplayManager::~DisplayManager() {}

void DisplayManager::init() {
  Serial.println("[Display] Initializing SPI for e-paper...");

  // Waveshare ESP32 Driver Board 특별 처리
#if defined(ESP32) && defined(USE_HSPI_FOR_EPD)
  Serial.println("[Display] Configuring HSPI...");
  hspi.begin(13, 12, 14, 15);  // CLK=13, MOSI=14, CS=15를 다시 매핑
  display.epd2.selectSPI(hspi, SPISettings(4000000, MSBFIRST, SPI_MODE0));
  Serial.println("[Display] HSPI configured");
#endif

  Serial.println("[Display] Initializing display...");
  display.init(115200);
  Serial.println("[Display] Display initialized");

  display.setRotation(1);
  Serial.println("[Display] Rotation set to 1");

  // 전체 윈도우 설정 후 흰색으로 채우기
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);  // 흰 배경
  } while (display.nextPage());
  Serial.println("[Display] Screen cleared to WHITE");

  showStartupScreen();
  Serial.println("[Display] Initialization complete");
}

void DisplayManager::cleanup() {
  Serial.println("[Display] Powering off display...");
  display.powerOff();
  Serial.println("[Display] Display powered off");
}

void DisplayManager::updateDisplay(const String& dateStr, const String& timeStr, bool wiFiConnected, bool forceFullRefresh) {
  unsigned long currentMs = millis();
  unsigned long elapsedMs = currentMs - lastUpdateMs;

  // WiFi 상태 변경 감지
  if (lastWiFiStatus != wiFiConnected) {
    needsFullRefresh = true;
  }
  lastWiFiStatus = wiFiConnected;

  // 전체 갱신: 30초마다 또는 WiFi 상태 변경 시
  if (elapsedMs >= 30000 || forceFullRefresh || needsFullRefresh) {
    fullUpdate(dateStr, timeStr, wiFiConnected);
    lastUpdateMs = currentMs;
    needsFullRefresh = false;
    delay(2000);  // e-paper 전체 갱신 필요 시간
  }
  // Fast 부분 갱신: 1초마다 (시간 업데이트용)
  else {
    fastPartialUpdate(dateStr, timeStr, wiFiConnected);
    lastUpdateMs = currentMs;
    delay(100);   // e-paper fast 부분 갱신 시간
  }
}

void DisplayManager::partialUpdate(const String& dateStr, const String& timeStr, bool wiFiConnected) {
  display.setPartialWindow(10, 40, 276, 50);
  display.firstPage();
  do {
    display.fillRect(10, 40, 276, 50, GxEPD_WHITE);  // 흰 배경
    drawTime(timeStr);
  } while (display.nextPage());
}

void DisplayManager::fastPartialUpdate(const String& dateStr, const String& timeStr, bool wiFiConnected) {
  // 시간 영역만 빠르게 업데이트 (하단 텍스트 영역 보호)
  display.setPartialWindow(0, 50, DISPLAY_WIDTH, 35);
  display.firstPage();
  do {
    display.fillRect(0, 50, DISPLAY_WIDTH, 85, GxEPD_WHITE);  // 흰 배경
    drawTime(timeStr);
  } while (display.nextPage());
}

void DisplayManager::fullUpdate(const String& dateStr, const String& timeStr, bool wiFiConnected) {
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);  // 흰 배경
    drawClockContent(dateStr, timeStr, wiFiConnected);
  } while (display.nextPage());
}

void DisplayManager::drawClockContent(const String& dateStr, const String& timeStr, bool wiFiConnected) {
  // 날짜 (상단 10px 패딩)
  drawDate(dateStr);

  // WiFi 상태 아이콘
  drawWiFiIcon(wiFiConnected);

  // 시간
  drawTime(timeStr);

  // 구분선 (상단/하단 균형 고려)
  display.drawLine(0, 105, DISPLAY_WIDTH, 105, GxEPD_BLACK);  // 검은 선

  // 하단 정보 (하단 10px 패딩)
  display.setTextSize(1);
  display.setTextColor(GxEPD_BLACK);  // 검은 글씨
  display.setCursor(10, 115);
  String wifiStatus = wiFiConnected ? "Connected" : "Disconnected";
  display.println(wifiStatus);
}

void DisplayManager::drawWiFiIcon(bool connected) {
  int x = DISPLAY_WIDTH - 30;
  int y = 15;  // 상단 패딩에 맞춤

  if (connected) {
    display.drawCircle(x, y, 3, GxEPD_BLACK);   // 검은 선
    display.drawCircle(x, y, 8, GxEPD_BLACK);
    display.drawCircle(x, y, 13, GxEPD_BLACK);
  } else {
    display.drawLine(x - 5, y - 5, x + 5, y + 5, GxEPD_BLACK);
    display.drawLine(x + 5, y - 5, x - 5, y + 5, GxEPD_BLACK);
  }
}

void DisplayManager::drawDate(const String& dateStr) {
  display.setTextSize(2.5);  // 시간과 같은 크기
  display.setTextColor(GxEPD_BLACK);  // 검은 글씨
  display.setCursor(10, 15);  // 상단 10px 패딩
  display.println(dateStr);
}

void DisplayManager::drawTime(const String& timeStr) {
  display.setTextSize(4);
  display.setTextColor(GxEPD_BLACK);  // 검은 글씨

  int x = (DISPLAY_WIDTH - (timeStr.length() * 24)) / 2;
  int y = 55;

  display.setCursor(x, y);
  display.println(timeStr);
}

void DisplayManager::showStartupScreen() {
  Serial.println("[Display] Showing startup screen...");
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);  // 흰 배경
    display.setTextSize(3);
    display.setTextColor(GxEPD_BLACK);  // 검은 글씨
    display.setCursor(30, 50);
    display.println("E-Paper");
    display.setCursor(30, 80);
    display.println("Clock");
    display.setTextSize(1);
    display.setCursor(40, 110);
    display.println("Initializing...");
  } while (display.nextPage());
  Serial.println("[Display] Startup screen displayed");
}

void DisplayManager::showConnectingScreen() {
  Serial.println("[Display] Showing connecting screen...");
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);  // 흰 배경
    display.setTextSize(3);
    display.setTextColor(GxEPD_BLACK);  // 검은 글씨
    display.setCursor(40, 50);
    display.println("WiFi");
    display.setTextSize(2);
    display.setCursor(30, 80);
    display.println("Syncing Time");
  } while (display.nextPage());
  Serial.println("[Display] Connecting screen displayed");
}
