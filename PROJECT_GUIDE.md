# E-Paper Clock WiFi 동기화 프로젝트 - 완전 구현 가이드

**작성일**: 2026-04-13  
**프로젝트**: Waveshare 2.9" e-paper + ESP32 WiFi 시계  
**상태**: ✅ 완성

---

## 📋 프로젝트 개요

Waveshare 2.9" Black & White e-paper 디스플레이와 ESP32를 이용한 WiFi 연동 시계입니다.

### 주요 기능
- ✅ 실시간 시계 표시 (YYYY-MM-DD HH:MM:SS)
- ✅ 내부 타이머를 활용한 1초 단위 카운트
- ✅ WiFi를 통한 NTP 시간 동기화 (10분 주기)
- ✅ CLI를 통한 WiFi SSID/비밀번호 설정 (대소문자 보존)
- ✅ 내부 플래시(NVS)에 WiFi 자격증명 저장
- ✅ WiFi 상태 표시 (e-paper 우측 상단)
- ✅ 자동 재연결 (5분 주기 체크)

---

## 🔧 하드웨어 설정

### 마이크로컨트롤러
- **보드**: ESP32 (WROOM-32)
- **USB**: 데이터 전송 지원 케이블 필수

### 핀 배치 (Waveshare 2.9" V2 보드)

| 신호 | ESP32 GPIO | Waveshare 핀 |
|------|-----------|-------------|
| CS | 15 | CS |
| DC | 27 | DC |
| RST | 26 | RST |
| BUSY | 25 | BUSY |
| CLK (SPI) | 13 | CLK |
| MOSI (SPI) | 14 | DIN |
| MISO (SPI) | 19 | DOUT |
| **3.3V** | 3.3V | VCC |
| **GND** | GND | GND |

⚠️ **중요**: e-paper는 3.3V만 지원! 5V 연결 시 손상됨

### 드라이버 모델
- **주 모델**: Waveshare 2.9" V2 (GxEPD2_290_T94_V2)


---

## 📦 라이브러리 설치

### Arduino IDE 라이브러리 매니저에서 설치

1. **GxEPD2** by Jean-Marc Zingg (v1.4.6+)
   - e-paper 디스플레이 드라이버
   - 이 프로젝트의 핵심

2. **Adafruit GFX Library**
   - GxEPD2의 의존성

3. **ESP32 Board Package** (v2.0.0+)
   - Arduino IDE → Tools → Board Manager → "esp32" 검색

### Arduino IDE 설정

```
Tools → Board: ESP32 Dev Module
Tools → Port: /dev/cu.usbmodem* (또는 COM*)
Tools → Upload Speed: 460800 (또는 115200)
Tools → CPU Frequency: 80 MHz
Tools → Flash Size: 4MB
Tools → Partition Scheme: Default 4MB with spiffs
Tools → Erase all flash before sketch upload: Yes
```

---

## 📁 프로젝트 파일 구조

```
EpaperClock/
├── EpaperClock.ino              # 메인 스케치
├── config.h                     # 핀 설정, 상수 정의
├── time_manager.h/.cpp          # 시간 관리 (ms 기반 정확도)
├── display_manager.h/.cpp       # e-paper 제어
├── wifi_manager.h/.cpp          # WiFi/NTP 관리
├── cli_interface.h/.cpp         # Serial CLI 인터페이스
├── GxEPD2_display_selection.h   # GxEPD2 드라이버 선택 파일
├── README.md                    # 사용자 가이드
└── PROJECT_GUIDE.md             # 이 파일
```

---

## 🔑 핵심 구현 세부사항

### 1. config.h - 핀 및 타이밍 설정

```cpp
#define EPAPER_CS   15     // Chip Select
#define EPAPER_DC   27     // Data/Command
#define EPAPER_RST  26     // Reset
#define EPAPER_BUSY 25     // Busy signal

#define WIFI_CHECK_INTERVAL_MS (5 * 60 * 1000)           // 5분
#define DISPLAY_UPDATE_INTERVAL_MS 3000                  // 3초 (부분 갱신)
#define DISPLAY_FULL_UPDATE_INTERVAL_MS (10 * 1000)      // 10초 (전체 갱신)
#define NTP_UPDATE_INTERVAL_HOURS 0.2                    // 1시간 * 0.2 마다 동기화
```

⚠️ **중요**: 드라이버를 변경할 때 이 파일의 핀을 실제 배선과 일치시켜야 함

### 2. time_manager - 시간 관리

**특징**:
- ms 기반의 정확한 초 단위 업데이트
- NTP 동기화 시간 추적
- 자동 10분 주기 동기화

**주요 함수**:
```cpp
timeManager.update();                    // 메인 루프에서 호출 (초마다)
timeManager.setSyncTime(time_t newTime); // NTP 동기화 후 호출
```

### 3. display_manager - e-paper 디스플레이 제어

⚠️️ **중요사항**:

1. **색상**: Black & White만 지원
   - 황색/적색 e-paper는 별도 드라이버 필요
   - 현재 설정: 검은 배경, 흰 글씨

2. **Delay 필수**:
   ```cpp
   delay(2000);  // 전체 갱신 후 2초 대기
   delay(500);   // 부분 갱신 후 500ms 대기
   ```
   - e-paper는 LCD와 다르게 업데이트에 시간 소요
   - Delay 없으면 화면이 제대로 표시 안 됨

3. **부분 갱신 (Partial Update)**:
   - 시간만 업데이트할 때 사용 (배터리 절약)
   - 전체 갱신보다 빠름 (500ms vs 2초)

**주요 코드**:
```cpp
// 백그라운드 색상 (검은색)
display->fillScreen(GxEPD_BLACK);

// 글씨 색상 (흰색)
display->setTextColor(GxEPD_WHITE);

// 반드시 리프레시 호출
display->refresh();

// 리프레시 후 대기
delay(2000);
```

### 4. wifi_manager - WiFi 및 NTP 관리

**WiFi 설정 저장**:
```cpp
// ESP32의 NVS (Non-Volatile Storage)에 저장
// 부팅 후 자동으로 저장된 WiFi로 연결 시도
```

**NTP 동기화**:
```cpp
bool success = wifiManager.syncTimeWithNTP();
if (success) {
  time_t now = time(nullptr);
  timeManager.setSyncTime(now);
}
```

**시간대 설정** (wifi_manager.cpp):
```cpp
// configTime(타임존_초, DST_오프셋, NTP_서버1, NTP_서버2, NTP_서버3)
configTime(9 * 3600, 0, NTP_SERVER, "time.nist.gov", "time.google.com");
// 한국: UTC+9 (9 * 3600)
```

### 5. cli_interface - Serial CLI

**명령어 예시**:
```bash
> wifi set MyNetwork@WiFi MyPassword123  # SSID/비밀번호 저장 (대소문자 보존)
> wifi show                               # 저장된 설정 확인
> wifi status                             # 연결 상태 확인
> time show                               # 현재 시간 표시
> time sync                               # 즉시 NTP 동기화
> scan                                    # 주변 WiFi 네트워크 스캔
> reset                                   # 모든 설정 초기화
> help                                    # 도움말
```

**중요**: SSID와 password는 **대소문자가 정확히 보존**되어 저장됨

### 6. EpaperClock.ino - 메인 루프

**초기화 순서** (setup()):
```
1. Serial 초기화 (115200 보드레이트)
2. 시간 관리자 초기화
3. e-paper 디스플레이 초기화
4. WiFi 매니저 초기화 (저장된 자격증명 로드)
5. CLI 초기화
6. 초기 화면 표시
```

**메인 루프** (loop()):
```
1. CLI 입력 처리 (블로킹 없음)
2. 시간 업데이트 (1초마다)
3. 초마다 e-paper 화면 갱신
4. 5분마다 WiFi 상태 체크
5. 1시간마다 NTP 동기화
```

---

## ⚡ e-paper 특성 및 주의사항


### 1. Refresh 딜레이

e-paper는 LCD와 다르게 업데이트에 시간 소요:

| 작업 | 소요 시간 | 권장 Delay |
|------|----------|-----------|
| 초기화 | 1-3초 | - |
| 전체 갱신 | 1-2초 | 2000ms |
| 부분 갱신 | 300-500ms | 500ms |

→ Delay 없으면 화면 오류 또는 갱신 불가

---

## 🚀 구현 단계

### Step 1: 라이브러리 설치 (10분)
```
Arduino IDE → Tools → Manage Libraries
- GxEPD2 (최신 버전)
- Adafruit GFX Library
```

### Step 2: 핀 확인 (5분)
- 실제 Waveshare 2.9" V2 보드의 핀 배치 확인
- config.h의 핀 설정 일치 확인

### Step 3: 코드 작성 및 업로드 (10분)
```
모든 파일을 프로젝트 폴더에 복사
→ Arduino IDE에서 EpaperClock.ino 열기
→ Sketch → Upload (또는 Ctrl+U)
```

### Step 4: Serial 모니터 확인 (5분)
```
Tools → Serial Monitor (115200 보드레이트)
```

예상 출력:
```
[SETUP] E-Paper Clock Initializing...
[SETUP] Initializing Time Manager...
[SETUP] Initializing Display...
[Display] Initializing GxEPD2...
[Display] Init complete
[Display] Startup screen shown
[SETUP] Initializing WiFi Manager...
[SETUP] Initializing CLI...
[SETUP] Initialization complete!

> (CLI 프롬프트)
```

### Step 5: WiFi 설정 (2분)
```
> wifi set YOUR_SSID YOUR_PASSWORD
```

### Step 6: 시간 동기화 확인 (2분)
```
> time show
> wifi status
```

---

## 🔧 문제 해결

### e-paper 화면에 아무것도 안 보임

**확인 사항** (순서대로):

1. **Serial 모니터 확인**
   - `[Display] Init complete` 메시지 나타나는가?
   - 에러 메시지는?

2. **하드웨어 연결 확인**
   - 3.3V 전원 공급되는가?
   - 모든 SPI 핀(CS, DC, RST, BUSY) 올바르게 연결?
   - 도킹 커넥터가 제대로 삽입되었는가?

3. **화면 시야각 확인**
   - e-paper를 다양한 각도에서 봤는가?
   - 밝은 조명 아래에서 확인했는가?

4. **색상 반전 시도**
   - display_manager.cpp에서 GxEPD_BLACK ↔ GxEPD_WHITE 교체

5. **드라이버 변경 시도**
   - display_manager.h에서 다른 290 드라이버 시도
   - GxEPD2_290_T5, GxEPD2_290 등

### WiFi 연결 실패

```
> wifi set SSID PASSWORD
> wifi status
```

- SSID와 비밀번호가 정확한가?
- 2.4GHz WiFi인가? (5GHz 미지원)
- 특수문자나 공백이 있는가?

### 시간이 00:00:00으로 고정

```
> wifi status          # WiFi 연결되었는가?
> time sync            # NTP 동기화 수행
> time show            # 시간 확인
```

### USB 업로드 실패

```
Error: Failed to write to target RAM (Checksum error)
```

**해결**:
1. USB 데이터 케이블 교체
2. 다른 USB 포트 시도
3. 업로드 속도 낮추기 (460800 → 115200)
4. "Erase all flash before sketch upload" 활성화

---

## 📊 디스플레이 레이아웃

```
┌─────────────────────────────────┐
│ 2026-04-13         [WiFi 아이콘]│
│ (날짜)             (● ● ● 또는 ✕)
├─────────────────────────────────┤
│                                 │
│           14:35:42              │
│           (시간)                │
│                                 │
├─────────────────────────────────┤
│ Connected                       │
│ (WiFi 상태)                     │
└─────────────────────────────────┘
```

### WiFi 아이콘
- `● ● ●` = 연결됨 (동심원 3개)
- `✕` = 미연결 (X 표시)

---

## 🔄 개발 이력

| 날짜 | 항목 | 상태 |
|------|------|------|
| 2026-04-13 | 초기 프로젝트 설계 | ✅ |
| 2026-04-13 | config.h 작성 | ✅ |
| 2026-04-13 | time_manager 구현 | ✅ |
| 2026-04-13 | display_manager 구현 | ✅ |
| 2026-04-13 | wifi_manager 구현 | ✅ |
| 2026-04-13 | cli_interface 구현 | ✅ |
| 2026-04-13 | 메인 루프 완성 | ✅ |
| 2026-04-13 | e-paper 화면 부분 갱신 구현 | ✅ |
| 2026-04-13 | 색상 및 delay 최적화 | ✅ |
| 2026-04-13 | 최종 테스트 및 디버깅 | ✅ |

---

## 📚 참고 자료

- **GxEPD2 GitHub**: https://github.com/ZinggJM/GxEPD2
- **Waveshare 2.9" 문서**: https://www.waveshare.com/wiki/2.9inch_e-Paper_Module
- **ESP32 Arduino 코어**: https://github.com/espressif/arduino-esp32
- **NTP 프로토콜**: RFC 5905

---

## 📝 라이선스

교육 및 개인 프로젝트용 자유롭게 사용 가능합니다.

---

**이 문서를 참조하여 동일한 프로젝트를 언제든 재구현할 수 있습니다.**

마지막 수정: 2026-04-13
