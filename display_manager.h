#ifndef DISPLAY_MANAGER_H
#define DISPLAY_MANAGER_H

#include <Arduino.h>
#include <GxEPD2_BW.h>
#include <GxEPD2_3C.h>
#include <GxEPD2_4C.h>
#include <GxEPD2_7C.h>

// Waveshare ESP32 Driver Board SPI 설정
// BUSY -> 25, RST -> 26, DC -> 27, CS-> 15, CLK -> 13, DIN -> 14
#define USE_HSPI_FOR_EPD

// display 클래스 선택
#define GxEPD2_DISPLAY_CLASS GxEPD2_BW

// 2.9" e-paper 드라이버 선택
#define GxEPD2_DRIVER_CLASS GxEPD2_290_T94_V2

// 매크로 정의
#define GxEPD2_BW_IS_GxEPD2_BW true
#define GxEPD2_3C_IS_GxEPD2_3C true
#define GxEPD2_4C_IS_GxEPD2_4C true
#define GxEPD2_7C_IS_GxEPD2_7C true
#define IS_GxEPD(c, x) (c##x)
#define IS_GxEPD2_BW(x) IS_GxEPD(GxEPD2_BW_IS_, x)
#define IS_GxEPD2_3C(x) IS_GxEPD(GxEPD2_3C_IS_, x)
#define IS_GxEPD2_4C(x) IS_GxEPD(GxEPD2_4C_IS_, x)
#define IS_GxEPD2_7C(x) IS_GxEPD(GxEPD2_7C_IS_, x)

// 버퍼 사이즈
#if defined(ESP32)
#define MAX_DISPLAY_BUFFER_SIZE 65536ul
#if IS_GxEPD2_BW(GxEPD2_DISPLAY_CLASS)
#define MAX_HEIGHT(EPD) (EPD::HEIGHT <= MAX_DISPLAY_BUFFER_SIZE / (EPD::WIDTH / 8) ? EPD::HEIGHT : MAX_DISPLAY_BUFFER_SIZE / (EPD::WIDTH / 8))
#elif IS_GxEPD2_3C(GxEPD2_DISPLAY_CLASS)
#define MAX_HEIGHT(EPD) (EPD::HEIGHT <= (MAX_DISPLAY_BUFFER_SIZE / 2) / (EPD::WIDTH / 8) ? EPD::HEIGHT : (MAX_DISPLAY_BUFFER_SIZE / 2) / (EPD::WIDTH / 8))
#endif
// 전역 display 객체 (핵심!)
extern GxEPD2_DISPLAY_CLASS<GxEPD2_DRIVER_CLASS, MAX_HEIGHT(GxEPD2_DRIVER_CLASS)> display;
#endif

class DisplayManager {
private:
  unsigned long lastUpdateMs;
  bool lastWiFiStatus;
  bool needsFullRefresh;

public:
  DisplayManager();
  ~DisplayManager();

  // 초기화 (SPI 설정 포함)
  void init();

  // e-paper 클린업
  void cleanup();

  // 디스플레이 갱신
  void updateDisplay(const String& dateStr, const String& timeStr, bool wiFiConnected, bool forceFullRefresh = false);

  // 부분 갱신
  void partialUpdate(const String& dateStr, const String& timeStr, bool wiFiConnected);

  // Fast 부분 갱신 (1초 주기용)
  void fastPartialUpdate(const String& dateStr, const String& timeStr, bool wiFiConnected);

  // 전체 갱신
  void fullUpdate(const String& dateStr, const String& timeStr, bool wiFiConnected);

  // 시작 화면
  void showStartupScreen();

  // 연결 중 화면
  void showConnectingScreen();

private:
  void drawClockContent(const String& dateStr, const String& timeStr, bool wiFiConnected);
  void drawWiFiIcon(bool connected);
  void drawDate(const String& dateStr);
  void drawTime(const String& timeStr);
};

extern DisplayManager displayManager;

#endif // DISPLAY_MANAGER_H
