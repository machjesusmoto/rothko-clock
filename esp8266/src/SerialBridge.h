#ifndef SERIAL_BRIDGE_H
#define SERIAL_BRIDGE_H

#include <Arduino.h>

// Parsed status from AVR GET_STATUS response
struct ClockStatus {
  uint8_t hour;
  uint8_t minute;
  uint8_t second;
  uint8_t mode;           // 0=STARTUP, 1=NORMAL, 2=TOP_OF_HOUR
  uint8_t brightness;     // Current effective brightness
  bool nightModeActive;   // Currently in night window
  uint8_t nightStart;
  uint8_t nightEnd;
  uint8_t nightDim;
  uint8_t animProfile;    // 0=FULL, 1=MINIMAL
  bool valid;             // True if successfully parsed
};

class SerialBridge {
public:
  SerialBridge();

  // Initialize serial connection to AVR
  void begin(unsigned long baud = 115200);

  // Send command and get response (non-blocking with timeout)
  String sendCommand(const String& cmd, unsigned long timeoutMs = 500);

  // High-level command wrappers
  bool ping();
  String getStatus();
  ClockStatus getStatusParsed();
  bool setBrightness(uint8_t value);
  bool setNightMode(uint8_t startHour, uint8_t endHour, uint8_t dim);
  bool setAnimation(const String& mode);  // "FULL", "MINIMAL", "STARTUP_SLOT"
  bool setTime(int year, int month, int day, int hour, int minute, int second);
  String getTime();

  // Check if AVR is responding
  bool isConnected();

private:
  // Non-blocking line read with timeout
  String readLine(unsigned long timeoutMs);

  // Clear any pending input
  void clearInput();

  // Parse STATUS response into struct
  ClockStatus parseStatus(const String& response);

  bool _initialized;
  unsigned long _lastPingMs;
  bool _connected;
};

#endif // SERIAL_BRIDGE_H
