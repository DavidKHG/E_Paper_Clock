#include "cli_interface.h"
#include "wifi_manager.h"
#include "time_manager.h"
#include "display_manager.h"
#include "config.h"
#include <WiFi.h>

CLIInterface cliInterface;

CLIInterface::CLIInterface() {}

void CLIInterface::init() {
  Serial.println("\n\n=== E-Paper Clock Started ===");
  Serial.println("Type 'help' for commands\n");
}

void CLIInterface::handleInput() {
  while (Serial.available()) {
    char c = Serial.read();

    if (c == '\n' || c == '\r') {
      if (inputBuffer.length() > 0) {
        Serial.println();  // 줄 바꿈
        processCommand(inputBuffer);
        inputBuffer = "";
        Serial.print("> ");  // 프롬프트
      }
    } else if (c == '\b' || c == 0x7F) {  // 백스페이스
      if (inputBuffer.length() > 0) {
        inputBuffer.remove(inputBuffer.length() - 1);
        Serial.print("\b \b");
      }
    } else {
      inputBuffer += c;
      Serial.print(c);
    }
  }
}

void CLIInterface::processCommand(const String& command) {
  String cmd = command;
  cmd.trim();

  // 명령어만 소문자로 변환 (SSID/password는 원본 유지)
  String cmdLower = cmd;
  cmdLower.toLowerCase();

  if (cmdLower.equals("help")) {
    printHelp();
  } else if (cmdLower.startsWith("wifi")) {
    String args = cmd.substring(4);  // 원본 command에서 args 추출
    args.trim();
    handleWiFiCommand(args);
  } else if (cmdLower.startsWith("time")) {
    String args = cmd.substring(4);  // 원본 command에서 args 추출
    args.trim();
    handleTimeCommand(args);
  } else if (cmdLower.equals("scan")) {
    wifiManager.scanNetworks();
  } else if (cmdLower.equals("reset")) {
    Serial.println("Resetting preferences...");
    wifiManager.clearCredentials();
    Serial.println("Done!");
  } else if (cmd.length() > 0) {
    Serial.println("Unknown command: " + cmd);
  }
}

void CLIInterface::printHelp() {
  Serial.println("\n=== Available Commands ===");
  Serial.println("help                           - Show this help message");
  Serial.println("wifi show                      - Show saved WiFi settings");
  Serial.println("wifi set <ssid> <password>     - Set WiFi credentials");
  Serial.println("wifi connect                   - Connect to saved WiFi");
  Serial.println("wifi status                    - Show WiFi connection status");
  Serial.println("wifi disconnect                - Disconnect from WiFi");
  Serial.println("scan                           - Scan available WiFi networks");
  Serial.println("time show                      - Show current time");
  Serial.println("time sync                      - Sync time with NTP server");
  Serial.println("reset                          - Clear all saved settings");
  Serial.println("================================\n");
}

void CLIInterface::handleWiFiCommand(const String& args) {
  String cmd = args;
  cmd.trim();

  // 명령어 부분만 소문자로 변환 (set 다음 SSID/password는 원본 유지)
  String cmdFirst = cmd;
  int spacePos = cmdFirst.indexOf(' ');
  if (spacePos > 0) {
    cmdFirst = cmdFirst.substring(0, spacePos);
  }
  cmdFirst.toLowerCase();

  if (cmdFirst.equals("show")) {
    String ssid, password;
    if (wifiManager.loadCredentials(ssid, password)) {
      Serial.println("Saved SSID: " + ssid);
      Serial.println("Saved Password: " + String(String(password.length()).c_str()) + " characters");
    } else {
      Serial.println("No saved WiFi credentials");
    }

  } else if (cmdFirst.equals("set")) {
    String params = cmd.substring(3);  // "set " 이후 전체 (원본 유지)
    params.trim();

    // SSID와 password 분리
    int spacePos = params.indexOf(' ');
    if (spacePos > 0) {
      String ssid = params.substring(0, spacePos);
      String password = params.substring(spacePos + 1);

      Serial.println("Saving WiFi: " + ssid);
      wifiManager.saveCredentials(ssid, password);

      Serial.println("Connecting...");
      if (wifiManager.connectToWiFi(ssid, password)) {
        Serial.println("Connected successfully!");
      } else {
        Serial.println("Failed to connect");
      }
    } else {
      Serial.println("Usage: wifi set <ssid> <password>");
    }

  } else if (cmdFirst.equals("connect")) {
    String ssid, password;
    if (wifiManager.loadCredentials(ssid, password)) {
      Serial.println("Connecting to: " + ssid);
      if (wifiManager.connectToWiFi(ssid, password)) {
        Serial.println("Connected!");
      } else {
        Serial.println("Failed to connect");
      }
    } else {
      Serial.println("No saved WiFi credentials. Use 'wifi set'");
    }

  } else if (cmdFirst.equals("status")) {
    if (wifiManager.isWiFiConnected()) {
      Serial.println("WiFi Status: Connected");
      Serial.println("SSID: " + wifiManager.getConnectedSSID());
      Serial.println("IP: " + WiFi.localIP().toString());
    } else {
      Serial.println("WiFi Status: Disconnected");
    }

  } else if (cmdFirst.equals("disconnect")) {
    wifiManager.disconnect();

  } else {
    Serial.println("Usage: wifi [show|set|connect|status|disconnect]");
  }
}

void CLIInterface::handleTimeCommand(const String& args) {
  String cmd = args;
  cmd.trim();

  if (cmd.equals("show")) {
    time_t now = timeManager.getCurrentTime();
    Serial.println("Current time: " + timeManager.formatTime(now));

  } else if (cmd.equals("sync")) {
    if (wifiManager.syncTimeWithNTP()) {
      // NTP에서 받은 시간을 TimeManager에 설정
      time_t now = time(nullptr);
      timeManager.setSyncTime(now);
      Serial.println("Time synchronized!");

      // 디스플레이 강제 갱신 (날짜 포함)
      String dateStr = timeManager.formatDateOnly(timeManager.getCurrentTime());
      String timeStr = timeManager.formatTimeOnly(timeManager.getCurrentTime());
      bool isConnected = wifiManager.isWiFiConnected();
      displayManager.updateDisplay(dateStr, timeStr, isConnected, true);  // forceFullRefresh = true
    } else {
      Serial.println("Failed to sync time");
    }

  } else {
    Serial.println("Usage: time [show|sync]");
  }
}

String CLIInterface::getArgumentAt(const String& str, int index) {
  int count = 0;
  int startPos = 0;

  for (int i = 0; i < str.length(); i++) {
    if (str[i] == ' ') {
      if (count == index) {
        return str.substring(startPos, i);
      }
      count++;
      startPos = i + 1;
    }
  }

  if (count == index) {
    return str.substring(startPos);
  }

  return "";
}
