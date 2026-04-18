#ifndef CLI_INTERFACE_H
#define CLI_INTERFACE_H

#include <Arduino.h>

class CLIInterface {
private:
  String inputBuffer;
  const size_t BUFFER_SIZE = 256;

public:
  CLIInterface();

  // 초기화
  void init();

  // Serial 입력 처리
  void handleInput();

  // 명령어 출력
  void printHelp();

private:
  // 명령어 파싱 및 실행
  void processCommand(const String& command);

  // WiFi 관련 명령어
  void handleWiFiCommand(const String& args);

  // 시간 관련 명령어
  void handleTimeCommand(const String& args);

  // 문자열 파싱 유틸리티
  String getArgumentAt(const String& str, int index);
};

extern CLIInterface cliInterface;

#endif // CLI_INTERFACE_H
