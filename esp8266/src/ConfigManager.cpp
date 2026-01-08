#include "ConfigManager.h"
#include <LittleFS.h>

static const char* CONFIG_FILE = "/config.json";

ConfigManager::ConfigManager() : _initialized(false) {
  applyDefaults();
}

void ConfigManager::applyDefaults() {
  // Defaults from data-model.md
  _config.wifiSSID = "";
  _config.wifiPassword = "";
  _config.brightness = 255;
  _config.nightStartHour = 22;
  _config.nightEndHour = 6;
  _config.nightDim = 128;
  _config.animationProfile = "FULL";
}

bool ConfigManager::begin() {
  if (!LittleFS.begin()) {
    Serial.println(F("[ConfigManager] LittleFS mount failed, formatting..."));
    if (!LittleFS.format()) {
      Serial.println(F("[ConfigManager] LittleFS format failed"));
      return false;
    }
    if (!LittleFS.begin()) {
      Serial.println(F("[ConfigManager] LittleFS mount failed after format"));
      return false;
    }
  }

  _initialized = true;
  Serial.println(F("[ConfigManager] LittleFS mounted"));

  // Try to load existing config
  if (!load()) {
    Serial.println(F("[ConfigManager] No config found, using defaults"));
    // Save defaults to create initial config file
    save();
  }

  return true;
}

bool ConfigManager::load() {
  if (!_initialized) return false;

  File file = LittleFS.open(CONFIG_FILE, "r");
  if (!file) {
    Serial.println(F("[ConfigManager] Config file not found"));
    return false;
  }

  // Use StaticJsonDocument for predictable memory (512 bytes per research.md)
  StaticJsonDocument<512> doc;
  DeserializationError error = deserializeJson(doc, file);
  file.close();

  if (error) {
    Serial.print(F("[ConfigManager] JSON parse error: "));
    Serial.println(error.c_str());
    return false;
  }

  if (!jsonToConfig(doc)) {
    Serial.println(F("[ConfigManager] Invalid config structure"));
    return false;
  }

  Serial.println(F("[ConfigManager] Config loaded successfully"));
  return true;
}

bool ConfigManager::save() {
  if (!_initialized) return false;

  StaticJsonDocument<512> doc;
  configToJson(doc);

  File file = LittleFS.open(CONFIG_FILE, "w");
  if (!file) {
    Serial.println(F("[ConfigManager] Failed to open config for writing"));
    return false;
  }

  if (serializeJsonPretty(doc, file) == 0) {
    Serial.println(F("[ConfigManager] Failed to write config"));
    file.close();
    return false;
  }

  file.close();
  Serial.println(F("[ConfigManager] Config saved successfully"));
  return true;
}

void ConfigManager::resetToDefaults() {
  applyDefaults();
  if (_initialized) {
    save();
  }
  Serial.println(F("[ConfigManager] Reset to factory defaults"));
}

bool ConfigManager::hasWiFiCredentials() const {
  return _config.wifiSSID.length() > 0 && _config.wifiPassword.length() >= 8;
}

void ConfigManager::setBrightness(uint8_t value) {
  _config.brightness = value;
}

void ConfigManager::setNightMode(uint8_t startHour, uint8_t endHour, uint8_t dim) {
  _config.nightStartHour = startHour % 24;
  _config.nightEndHour = endHour % 24;
  _config.nightDim = dim;
}

void ConfigManager::setAnimationProfile(const String& profile) {
  if (profile == "FULL" || profile == "MINIMAL") {
    _config.animationProfile = profile;
  }
}

void ConfigManager::setWiFiCredentials(const String& ssid, const String& password) {
  _config.wifiSSID = ssid;
  _config.wifiPassword = password;
}

void ConfigManager::configToJson(JsonDocument& doc) const {
  JsonObject wifi = doc.createNestedObject("wifi");
  wifi["ssid"] = _config.wifiSSID;
  wifi["password"] = _config.wifiPassword;

  doc["brightness"] = _config.brightness;

  JsonObject nightMode = doc.createNestedObject("nightMode");
  nightMode["startHour"] = _config.nightStartHour;
  nightMode["endHour"] = _config.nightEndHour;
  nightMode["dim"] = _config.nightDim;

  doc["animationProfile"] = _config.animationProfile;
}

bool ConfigManager::jsonToConfig(const JsonDocument& doc) {
  // WiFi (optional - may not be configured yet)
  if (doc.containsKey("wifi")) {
    JsonObjectConst wifi = doc["wifi"];
    _config.wifiSSID = wifi["ssid"] | "";
    _config.wifiPassword = wifi["password"] | "";
  }

  // Brightness
  _config.brightness = doc["brightness"] | 255;

  // Night mode
  if (doc.containsKey("nightMode")) {
    JsonObjectConst nm = doc["nightMode"];
    _config.nightStartHour = nm["startHour"] | 22;
    _config.nightEndHour = nm["endHour"] | 6;
    _config.nightDim = nm["dim"] | 128;
  }

  // Animation profile
  _config.animationProfile = doc["animationProfile"] | "FULL";

  return true;
}
