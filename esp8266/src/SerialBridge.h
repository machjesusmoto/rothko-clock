#ifndef SERIAL_BRIDGE_H
#define SERIAL_BRIDGE_H

#include <Arduino.h>

// Parsed status from AVR GET_STATUS response (extended for 002-expanded-animations)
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
  uint8_t animProfile;    // 0=FULL, 1=MINIMAL, 2=SUBTLE, 3=DRAMATIC, 4=SILENT
  uint8_t animSpeed;      // Speed percentage (50-200)
  bool crossfadeEnabled;  // Crossfade transitions enabled
  bool antiPoisonEnabled; // Anti-poisoning routine enabled
  bool valid;             // True if successfully parsed
};

// Parsed animation status from AVR GET_ANIM_STATUS response
struct AnimationStatus {
  uint8_t globalProfile;      // 0=FULL, 1=MINIMAL, 2=SUBTLE, 3=DRAMATIC, 4=SILENT
  uint8_t speed;              // Speed percentage (50-200)
  bool crossfadeEnabled;
  bool antiPoisonEnabled;
  uint16_t antiPoisonInterval; // Interval in minutes
  bool antiPoisonRunning;
  uint8_t tubeProfiles[6];    // Per-tube profiles (5=GLOBAL)
  bool valid;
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
  bool setAnimation(const String& mode);  // "FULL", "MINIMAL", "STARTUP_SLOT", "SUBTLE", "DRAMATIC", "SILENT"
  bool setTime(int year, int month, int day, int hour, int minute, int second);
  String getTime();

  // Animation wrappers (002-expanded-animations: T010, T011)
  bool setAnimationProfile(const String& profile);  // SET_ANIM_PROFILE
  String getAnimationStatus();                       // GET_ANIM_STATUS (raw)
  AnimationStatus getAnimationStatusParsed();        // GET_ANIM_STATUS (parsed)
  bool setAnimationSpeed(uint8_t speed);             // SET_ANIM_SPEED
  bool setCrossfade(bool enabled);                   // SET_CROSSFADE
  bool setAntiPoison(bool enabled, uint16_t intervalMinutes);  // SET_ANTI_POISON
  bool triggerAntiPoison();                          // TRIGGER_ANTI_POISON
  bool setTubeProfile(uint8_t tubeIndex, const String& profile);  // SET_TUBE_PROFILE

  // Check if AVR is responding
  bool isConnected();

private:
  // Non-blocking line read with timeout
  String readLine(unsigned long timeoutMs);

  // Clear any pending input
  void clearInput();

  // Parse STATUS response into struct
  ClockStatus parseStatus(const String& response);

  // Parse ANIM status response into struct
  AnimationStatus parseAnimStatus(const String& response);

  bool _initialized;
  unsigned long _lastPingMs;
  bool _connected;
};

#endif // SERIAL_BRIDGE_H
