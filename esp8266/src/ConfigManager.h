#ifndef CONFIG_MANAGER_H
#define CONFIG_MANAGER_H

#include <Arduino.h>
#include <ArduinoJson.h>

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

  // Animation profile: "FULL" or "MINIMAL"
  String animationProfile;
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
