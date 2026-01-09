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

  // Helper to extract field value (handles both mid-string and end-of-string cases)
  auto extractField = [&response](const char* key, int keyLen) -> int {
    int idx = response.indexOf(key);
    if (idx < 0) return -1;
    int startPos = idx + keyLen;
    int endPos = response.indexOf(' ', startPos);
    if (endPos < 0) endPos = response.length();
    return response.substring(startPos, endPos).toInt();
  };

  // Parse: STATUS TIME=14:30:00 MODE=1 BR=180 NIGHT=0 NSTART=22 NEND=6 NDIM=128 PROFILE=0 SPEED=100 XFADE=0 POISON=1
  int timeIdx = response.indexOf("TIME=");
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

  int val;
  if ((val = extractField("MODE=", 5)) >= 0) status.mode = (uint8_t)val;
  if ((val = extractField("BR=", 3)) >= 0) status.brightness = (uint8_t)val;
  if ((val = extractField("NIGHT=", 6)) >= 0) status.nightModeActive = (val == 1);
  if ((val = extractField("NSTART=", 7)) >= 0) status.nightStart = (uint8_t)val;
  if ((val = extractField("NEND=", 5)) >= 0) status.nightEnd = (uint8_t)val;
  if ((val = extractField("NDIM=", 5)) >= 0) status.nightDim = (uint8_t)val;
  if ((val = extractField("PROFILE=", 8)) >= 0) status.animProfile = (uint8_t)val;

  // Extended animation fields (002-expanded-animations)
  if ((val = extractField("SPEED=", 6)) >= 0) status.animSpeed = (uint8_t)val;
  if ((val = extractField("XFADE=", 6)) >= 0) status.crossfadeEnabled = (val == 1);
  if ((val = extractField("POISON=", 7)) >= 0) status.antiPoisonEnabled = (val == 1);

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

// ============================================================
// Animation Wrappers (002-expanded-animations: T010, T011)
// ============================================================

bool SerialBridge::setAnimationProfile(const String& profile) {
  String cmd = "SET_ANIM_PROFILE " + profile;
  String response = sendCommand(cmd, 500);
  return response == "OK";
}

String SerialBridge::getAnimationStatus() {
  return sendCommand("GET_ANIM_STATUS", 500);
}

AnimationStatus SerialBridge::getAnimationStatusParsed() {
  String response = getAnimationStatus();
  return parseAnimStatus(response);
}

bool SerialBridge::setAnimationSpeed(uint8_t speed) {
  String cmd = "SET_ANIM_SPEED " + String(speed);
  String response = sendCommand(cmd, 500);
  return response == "OK";
}

bool SerialBridge::setCrossfade(bool enabled) {
  String cmd = "SET_CROSSFADE " + String(enabled ? 1 : 0);
  String response = sendCommand(cmd, 500);
  return response == "OK";
}

bool SerialBridge::setAntiPoison(bool enabled, uint16_t intervalMinutes) {
  String cmd = "SET_ANTI_POISON " + String(enabled ? 1 : 0) + " " + String(intervalMinutes);
  String response = sendCommand(cmd, 500);
  return response == "OK";
}

bool SerialBridge::triggerAntiPoison() {
  String response = sendCommand("TRIGGER_ANTI_POISON", 500);
  return response == "OK";
}

bool SerialBridge::setTubeProfile(uint8_t tubeIndex, const String& profile) {
  if (tubeIndex > 5) return false;
  String cmd = "SET_TUBE_PROFILE " + String(tubeIndex) + " " + profile;
  String response = sendCommand(cmd, 500);
  return response == "OK";
}

AnimationStatus SerialBridge::parseAnimStatus(const String& response) {
  AnimationStatus status = {0};
  status.valid = false;

  // Expected format: ANIM PROFILE=0 SPEED=100 CROSSFADE=0 POISON=1 PINTERVAL=60 PRUNNING=0 TUBES=5,5,5,5,5,5
  if (!response.startsWith("ANIM ")) {
    return status;
  }

  // Helper lambda to extract integer value after key
  auto extractInt = [&response](const char* key) -> int {
    int idx = response.indexOf(key);
    if (idx < 0) return -1;
    int startPos = idx + strlen(key);
    int endPos = response.indexOf(' ', startPos);
    if (endPos < 0) endPos = response.length();
    return response.substring(startPos, endPos).toInt();
  };

  int profile = extractInt("PROFILE=");
  int speed = extractInt("SPEED=");
  int crossfade = extractInt("CROSSFADE=");
  int poison = extractInt("POISON=");
  int pinterval = extractInt("PINTERVAL=");
  int prunning = extractInt("PRUNNING=");

  if (profile >= 0) status.globalProfile = (uint8_t)profile;
  if (speed >= 0) status.speed = (uint8_t)speed;
  status.crossfadeEnabled = (crossfade == 1);
  status.antiPoisonEnabled = (poison == 1);
  if (pinterval >= 0) status.antiPoisonInterval = (uint16_t)pinterval;
  status.antiPoisonRunning = (prunning == 1);

  // Parse TUBES=5,5,5,5,5,5
  int tubesIdx = response.indexOf("TUBES=");
  if (tubesIdx >= 0) {
    String tubesStr = response.substring(tubesIdx + 6);
    int tubeIndex = 0;
    int startPos = 0;
    int commaPos;

    while (tubeIndex < 6) {
      commaPos = tubesStr.indexOf(',', startPos);
      if (commaPos < 0) {
        // Last value or end of string
        status.tubeProfiles[tubeIndex] = tubesStr.substring(startPos).toInt();
        break;
      }
      status.tubeProfiles[tubeIndex] = tubesStr.substring(startPos, commaPos).toInt();
      startPos = commaPos + 1;
      tubeIndex++;
    }
  }

  status.valid = true;
  return status;
}
