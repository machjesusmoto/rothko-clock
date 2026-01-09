#ifndef CONFIG_MANAGER_H
#define CONFIG_MANAGER_H

#include <Arduino.h>
#include <ArduinoJson.h>

// Number of tubes in the display
#define TUBE_COUNT 6

// Configuration structure matching data-model.md
struct ClockConfig {
  // WiFi credentials
  String wifiSSID;
  String wifiPassword;

  // Display settings
  uint8_t brightness;        // 0-255

  // Night mode settings
  uint8_t nightStartHour;    // 0-23
  uint8_t nightEndHour;      // 0-23
  uint8_t nightDim;          // 0-255 (multiplier)

  // Animation settings (expanded for 002-expanded-animations)
  String animationProfile;   // "FULL", "MINIMAL", "SUBTLE", "DRAMATIC", "SILENT"
  uint8_t animationSpeed;    // 50-200 (percentage, 100 = normal)
  bool crossfadeEnabled;     // Enable smooth crossfade digit transitions

  // Anti-poisoning settings
  bool antiPoisonEnabled;    // Enable cathode anti-poisoning routine
  uint16_t antiPoisonIntervalMin;  // Interval between runs in minutes (15-1440)

  // Per-tube animation profiles (H10, H1, M10, M1, S10, S1)
  String tubeProfiles[TUBE_COUNT];  // "GLOBAL" or specific profile name
};

class ConfigManager {
public:
  ConfigManager();

  // Initialize LittleFS and load config
  bool begin();

  // Load config from /config.json
  bool load();

  // Save current config to /config.json
  bool save();

  // Reset to factory defaults
  void resetToDefaults();

  // Check if WiFi credentials are configured
  bool hasWiFiCredentials() const;

  // Getters
  const ClockConfig& getConfig() const { return _config; }

  // Individual setters (for partial updates)
  void setBrightness(uint8_t value);
  void setNightMode(uint8_t startHour, uint8_t endHour, uint8_t dim);
  void setAnimationProfile(const String& profile);
  void setWiFiCredentials(const String& ssid, const String& password);

  // Animation setters (002-expanded-animations)
  void setAnimationSpeed(uint8_t speed);
  void setCrossfadeEnabled(bool enabled);
  void setAntiPoison(bool enabled, uint16_t intervalMinutes);
  void setTubeProfile(uint8_t tubeIndex, const String& profile);

private:
  ClockConfig _config;
  bool _initialized;

  // Default values from data-model.md
  void applyDefaults();

  // JSON serialization
  void configToJson(JsonDocument& doc) const;
  bool jsonToConfig(const JsonDocument& doc);
};

#endif // CONFIG_MANAGER_H
