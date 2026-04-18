# E-Paper Clock with WiFi Synchronization

Waveshare 2.9" e-paper 디스플레이와 ESP32를 이용한 WiFi 연동 시계입니다. NTP를 통한 시간 동기화, 내부 플래시 저장소에 WiFi 설정을 보관합니다.

## 기능

- ✅ **실시간 시계**: 년, 월, 일, 시간(HH:MM:SS)을 초 단위로 표시
- ✅ **WiFi 연동**: WiFi를 통한 NTP 시간 동기화 (1시간 주기)
- ✅ **WiFi 설정 저장**: 내부 플래시(NVS)에 WiFi SSID/비밀번호 저장
- ✅ **CLI 관리**: Serial 모니터를 통한 명령어 기반 설정 관리
- ✅ **WiFi 상태 표시**: e-paper 우측 상단에 연결/미연결 상태 표시
- ✅ **자동 재연결**: WiFi 단절 시 자동 재연결 (5분 주기 체크)

## 필수 하드웨어

- **마이크로컨트롤러**: ESP32 (또는 ESP32-S3)
- **e-paper 디스플레이**: Waveshare 2.9" Black/White (296x128)
- **USB 케이블**: 프로그래밍 및 시리얼 통신용
- **점프 와이어**: 디스플레이 연결용

ESP32과 Waveshare ESP32 Driver Board를 통한 e-paper 연결 (HSPI):

```
ESP32          →  Waveshare Driver Board  →  e-paper
GPIO 13  (CLK) →  CLK                     →  CLK
GPIO 14 (MOSI) →  DIN                     →  DIN
GPIO 15  (CS)  →  CS                      →  CS
GPIO 27  (DC)  →  DC                      →  DC
GPIO 26  (RST) →  RST                     →  RST
GPIO 25 (BUSY) →  BUSY                    →  BUSY
GPIO 19 (MISO) →  DOUT                    →  DOUT
GND            →  GND                     →  GND
3.3V           →  3.3V                    →  3.3V
```

**주의**: HSPI를 사용하여 핀을 재매핑합니다. Waveshare ESP32 Driver Board가 필요합니다.

## 필요한 라이브러리

Arduino IDE의 라이브러리 매니저에서 설치합니다 (`Sketch` → `Include Library` → `Manage Libraries...`):

1. **GxEPD2** by Jean-Marc Zingg
   - e-paper 디스플레이 드라이버
   - 버전 1.4.6 이상 필수
   - https://github.com/ZinggJM/GxEPD2

2. **Adafruit GFX Library**
   - GxEPD2의 의존성 라이브러리
   - 자동으로 필요한 라이브러리로 설치됨

3. **ESP32 Board Package**
   - Arduino IDE: Tools → Board Manager에서 "esp32" 검색 후 설치
   - 버전 2.0.0 이상 권장

## Arduino IDE 설정

1. **보드 선택**: Tools → Board → ESP32 → "ESP32 Dev Module" 또는 사용하는 모델
2. **CPU 속도**: Tools → CPU Frequency → 80 MHz (절전 권장)
3. **포트 선택**: Tools → Port → `/dev/cu.SLAB_USBtoUART` 또는 COM 포트
4. **보드 레이트**: 115200 (기본값)

## 첫 번째 사용

### 1. 코드 업로드

```bash
# Arduino IDE에서:
1. File → Open → EpaperClock.ino 선택
2. Sketch → Upload (또는 Ctrl+U)
3. 컴파일 및 업로드 완료 대기
```

### 2. Serial 모니터 열기

```bash
Tools → Serial Monitor (또는 Ctrl+Shift+M)
보드 레이트: 115200 선택
```

### 3. 초기 WiFi 설정

```bash
# Serial 모니터에서:
> wifi set YOUR_SSID YOUR_PASSWORD

# 예시:
> wifi set MyNetwork password123

# 연결 성공 후 자동으로 NTP 동기화
```

## CLI 명령어

### WiFi 관련

```bash
# 저장된 WiFi 설정 확인
> wifi show

# WiFi 자격증명 변경
> wifi set <SSID> <password>
예: > wifi set MyNetwork mypassword

# 현재 WiFi 연결 상태 확인
> wifi status

# WiFi 재연결
> wifi connect

# WiFi 연결 해제
> wifi disconnect

# 주변 WiFi 네트워크 스캔
> scan
```

### 시간 관련

```bash
# 현재 시간 확인
> time show

# NTP 서버에서 즉시 시간 동기화
> time sync
```

### 시스템 명령어

```bash
# 모든 저장된 설정 초기화
> reset

# 명령어 도움말
> help
```

## 디스플레이 레이아웃

```
┌────────────────────────────────────┐
│  2026-04-13         [WiFi 아이콘]  │
├────────────────────────────────────┤
│                                    │
│           14:35:42                 │
│                                    │
├────────────────────────────────────┤
│  Connection: Connected             │
└────────────────────────────────────┘

WiFi 아이콘:
- ⚫ ⚪ ⚪ = 연결됨 (동심원 3개)
- ✕ = 미연결 (X 표시)
```

## 트러블슈팅

### WiFi 연결 실패

1. SSID와 비밀번호가 정확한지 확인
2. 2.4GHz WiFi 사용 확인 (ESP32는 5GHz 미지원)
3. `wifi disconnect` 후 다시 시도
4. Serial 모니터에서 오류 메시지 확인

### 시간이 00:00:00으로 표시

1. WiFi가 연결되어 있는지 확인: `> wifi status`
2. NTP 동기화 수동 실행: `> time sync`
3. 인터넷 연결 상태 확인

### e-paper 디스플레이 오류

1. 핀 연결 확인 (특히 CS, DC, RST, BUSY)
2. GxEPD2 라이브러리 최신 버전 확인
3. 디스플레이 전원이 3.3V인지 확인 (5V 연결 시 손상)
4. `config.h`의 핀 설정이 실제 연결과 일치하는지 확인

### Serial 모니터에 아무것도 출력안됨

1. 보드 레이트가 115200인지 확인
2. 올바른 포트가 선택되었는지 확인
3. ESP32 보드가 설치되어 있는지 확인 (Tools → Board 에서 확인)
4. USB 케이블이 제대로 연결되었는지 확인

## 전력 소비

이 프로젝트는 다음과 같이 전력 효율적으로 설계되었습니다:

- **e-paper 디스플레이**: 부분 갱신으로 일부만 업데이트 (배터리 절약)
- **WiFi**: 필요한 시간만 활성화 (1시간 주기 동기화)
- **부팅 초기화 시**: 자동으로 저장된 WiFi에 연결

배터리 또는 저전력 시나리오의 경우, `config.h`에서 업데이트 주기를 조정 가능합니다.

## 파일 구조

```
EpaperClock/
├── EpaperClock.ino          # 메인 스케치
├── config.h                 # 설정 및 상수
├── time_manager.h/.cpp      # 시간 관리
├── display_manager.h/.cpp   # e-paper 제어
├── wifi_manager.h/.cpp      # WiFi/NTP 관리
├── cli_interface.h/.cpp     # Serial CLI
└── README.md                # 이 파일
```

## 수정 및 확장

### NTP 서버 변경

`config.h`에서:
```cpp
#define NTP_SERVER "pool.ntp.org"  // 다른 서버로 변경 가능
```

### 시간대 변경 (한국에서 다른 지역)

`config.h`에서:
```cpp
#define NTP_TIMEZONE "KST-9"  // 시간대 변경
// UTC+9: "KST-9"
// UTC+8: "CST-8"
// UTC+0: "UTC0"
```

### WiFi 체크 주기 변경

`config.h`에서:
```cpp
#define WIFI_CHECK_INTERVAL_MS (5 * 60 * 1000)  // 5분을 다른 값으로 변경
```

### 디스플레이 갱신 주기 변경

`config.h`에서:
```cpp
#define DISPLAY_UPDATE_INTERVAL_MS 1000  // 1초
#define DISPLAY_FULL_UPDATE_INTERVAL_MS (10 * 1000)  // 10초
```

## 라이선스 및 기여

교육 및 개인 프로젝트용 자유롭게 사용 가능합니다.

## 참고

- Waveshare e-paper 공식 문서: https://www.waveshare.com/w/upload/2/25/2.9inch_e-Paper_Module_User_Manual_EN.pdf
- GxEPD2 GitHub: https://github.com/ZinggJM/GxEPD2
- NTP 프로토콜: RFC 5905

---

**마지막 수정**: 2026-04-18
