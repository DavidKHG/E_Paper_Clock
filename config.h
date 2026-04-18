#ifndef CONFIG_H
#define CONFIG_H

// ============== 디스플레이 핀 설정 (Waveshare 2.9" V2) ==============
// Waveshare 2.9" V2 e-paper 보드 핀 배치
#define EPAPER_CS   15     // Chip Select
#define EPAPER_DC   27     // Data/Command
#define EPAPER_RST  26     // Reset
#define EPAPER_BUSY 25     // Busy signal
// SPI: CLK=13, MOSI=14, MISO=19 (Waveshare 보드 기본값)

// ============== WiFi 설정 ==============
#define WIFI_SSID_MAX_LEN 32
#define WIFI_PASS_MAX_LEN 64

// ============== NTP 설정 ==============
#define NTP_SERVER "kr.pool.ntp.org"
#define NTP_TIMEZONE "KST-9"  // 한국 시간대 (UTC+9)
#define NTP_UPDATE_INTERVAL_HOURS 1  // NTP 동기화 주기 (시간)

// ============== WiFi 체크 주기 ==============
#define WIFI_CHECK_INTERVAL_MS (5 * 60 * 1000)  // 5분

// ============== 디스플레이 갱신 주기 ==============
#define DISPLAY_UPDATE_INTERVAL_MS 1000  // 1초 (초 단위 업데이트)
#define DISPLAY_FULL_UPDATE_INTERVAL_MS (10 * 1000)  // 10초 (WiFi 상태 갱신 시 전체 업데이트)

// ============== Serial 설정 ==============
#define SERIAL_BAUD_RATE 115200

// ============== 디스플레이 해상도 ==============
#define DISPLAY_WIDTH 296
#define DISPLAY_HEIGHT 128

// ============== Preferences 저장소 네임스페이스 ==============
#define PREFERENCES_NS "epaper_clock"
#define PREFERENCES_SSID_KEY "wifi_ssid"
#define PREFERENCES_PASS_KEY "wifi_pass"

#endif // CONFIG_H
