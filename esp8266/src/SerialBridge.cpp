#include "SerialBridge.h"

SerialBridge::SerialBridge()
    : _initialized(false), _lastPingMs(0), _connected(false) {}

void SerialBridge::begin(unsigned long baud) {
  Serial.begin(baud);
  _initialized = true;
  Serial.println(F("[SerialBridge] Initialized"));
}

void SerialBridge::clearInput() {
  while (Serial.available()) {
    Serial.read();
  }
}

String SerialBridge::readLine(unsigned long timeoutMs) {
  String line = "";
  unsigned long start = millis();

  while (millis() - start < timeoutMs) {
    while (Serial.available()) {
      char c = Serial.read();
      if (c == '\n') {
        return line;
      }
      if (c != '\r') {
        line += c;
      }
    }
    yield();  // Allow WiFi stack to run (per research.md)
  }

  return "";  // Timeout
}

String SerialBridge::sendCommand(const String& cmd, unsigned long timeoutMs) {
  if (!_initialized) return "";

  // Clear any pending input
  clearInput();

  // Send command
  Serial.println(cmd);

  // Wait for response
  return readLine(timeoutMs);
}

bool SerialBridge::ping() {
  String response = sendCommand("PING", 500);
  _connected = (response == "PONG");
  _lastPingMs = millis();
  return _connected;
}

bool SerialBridge::isConnected() {
  // Re-ping if last check was over 5 seconds ago
  if (millis() - _lastPingMs > 5000) {
    ping();
  }
  return _connected;
}

String SerialBridge::getStatus() {
  return sendCommand("GET_STATUS", 500);
}

ClockStatus SerialBridge::getStatusParsed() {
  String response = getStatus();
  return parseStatus(response);
}

ClockStatus SerialBridge::parseStatus(const String& response) {
  ClockStatus status = {0};
  status.valid = false;

  if (!response.startsWith("STATUS ")) {
    return status;
  }

  // Parse: STATUS TIME=14:30:00 MODE=1 BR=180 NIGHT=0 NSTART=22 NEND=6 NDIM=128 PROFILE=0
  int timeIdx = response.indexOf("TIME=");
  int modeIdx = response.indexOf("MODE=");
  int brIdx = response.indexOf("BR=");
  int nightIdx = response.indexOf("NIGHT=");
  int nstartIdx = response.indexOf("NSTART=");
  int nendIdx = response.indexOf("NEND=");
  int ndimIdx = response.indexOf("NDIM=");
  int profileIdx = response.indexOf("PROFILE=");

  if (timeIdx >= 0) {
    int colonPos1 = response.indexOf(':', timeIdx);
    int colonPos2 = response.indexOf(':', colonPos1 + 1);
    if (colonPos1 > 0 && colonPos2 > 0) {
      status.hour = response.substring(timeIdx + 5, colonPos1).toInt();
      status.minute = response.substring(colonPos1 + 1, colonPos2).toInt();
      int spaceAfter = response.indexOf(' ', colonPos2);
      if (spaceAfter < 0) spaceAfter = response.length();
      status.second = response.substring(colonPos2 + 1, spaceAfter).toInt();
    }
  }

  if (modeIdx >= 0) {
    status.mode = response.substring(modeIdx + 5, response.indexOf(' ', modeIdx + 5)).toInt();
  }

  if (brIdx >= 0) {
    status.brightness = response.substring(brIdx + 3, response.indexOf(' ', brIdx + 3)).toInt();
  }

  if (nightIdx >= 0) {
    status.nightModeActive = response.substring(nightIdx + 6, response.indexOf(' ', nightIdx + 6)).toInt() == 1;
  }

  if (nstartIdx >= 0) {
    status.nightStart = response.substring(nstartIdx + 7, response.indexOf(' ', nstartIdx + 7)).toInt();
  }

  if (nendIdx >= 0) {
    status.nightEnd = response.substring(nendIdx + 5, response.indexOf(' ', nendIdx + 5)).toInt();
  }

  if (ndimIdx >= 0) {
    status.nightDim = response.substring(ndimIdx + 5, response.indexOf(' ', ndimIdx + 5)).toInt();
  }

  if (profileIdx >= 0) {
    // PROFILE is last, may not have space after
    int spaceAfter = response.indexOf(' ', profileIdx + 8);
    if (spaceAfter < 0) spaceAfter = response.length();
    status.animProfile = response.substring(profileIdx + 8, spaceAfter).toInt();
  }

  status.valid = true;
  return status;
}

bool SerialBridge::setBrightness(uint8_t value) {
  String cmd = "SET_BRIGHTNESS " + String(value);
  String response = sendCommand(cmd, 500);
  return response == "OK";
}

bool SerialBridge::setNightMode(uint8_t startHour, uint8_t endHour, uint8_t dim) {
  String cmd = "SET_NIGHT_MODE " + String(startHour) + " " + String(endHour) + " " + String(dim);
  String response = sendCommand(cmd, 500);
  return response == "OK";
}

bool SerialBridge::setAnimation(const String& mode) {
  String cmd = "SET_ANIMATION " + mode;
  String response = sendCommand(cmd, 500);
  return response == "OK";
}

bool SerialBridge::setTime(int year, int month, int day, int hour, int minute, int second) {
  char cmd[48];
  snprintf(cmd, sizeof(cmd), "SET_TIME %04d %02d %02d %02d %02d %02d",
           year, month, day, hour, minute, second);
  String response = sendCommand(String(cmd), 500);
  return response == "OK";
}

String SerialBridge::getTime() {
  return sendCommand("GET_TIME", 500);
}
