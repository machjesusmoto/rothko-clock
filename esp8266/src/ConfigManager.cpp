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

  // Animation defaults (002-expanded-animations)
  _config.animationProfile = "FULL";
  _config.animationSpeed = 100;         // Normal speed
  _config.crossfadeEnabled = false;

  // Anti-poisoning defaults
  _config.antiPoisonEnabled = true;     // Enabled by default for tube protection
  _config.antiPoisonIntervalMin = 60;   // 60 minutes default

  // Per-tube profiles default to GLOBAL
  for (uint8_t i = 0; i < TUBE_COUNT; i++) {
    _config.tubeProfiles[i] = "GLOBAL";
  }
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

  // Use StaticJsonDocument for predictable memory (1024 bytes for expanded config)
  StaticJsonDocument<1024> doc;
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

  StaticJsonDocument<1024> doc;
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
  // Validate against allowed profiles
  if (profile == "FULL" || profile == "MINIMAL" ||
      profile == "SUBTLE" || profile == "DRAMATIC" || profile == "SILENT") {
    _config.animationProfile = profile;
  }
}

void ConfigManager::setAnimationSpeed(uint8_t speed) {
  // Clamp to valid range 50-200
  if (speed < 50) speed = 50;
  if (speed > 200) speed = 200;
  _config.animationSpeed = speed;
}

void ConfigManager::setCrossfadeEnabled(bool enabled) {
  _config.crossfadeEnabled = enabled;
}

void ConfigManager::setAntiPoison(bool enabled, uint16_t intervalMinutes) {
  _config.antiPoisonEnabled = enabled;
  // Clamp interval to valid range 15-1440
  if (intervalMinutes < 15) intervalMinutes = 15;
  if (intervalMinutes > 1440) intervalMinutes = 1440;
  _config.antiPoisonIntervalMin = intervalMinutes;
}

void ConfigManager::setTubeProfile(uint8_t tubeIndex, const String& profile) {
  if (tubeIndex >= TUBE_COUNT) return;
  // Validate profile name (includes GLOBAL for per-tube)
  if (profile == "FULL" || profile == "MINIMAL" || profile == "SUBTLE" ||
      profile == "DRAMATIC" || profile == "SILENT" || profile == "GLOBAL") {
    _config.tubeProfiles[tubeIndex] = profile;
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

  // Animation settings (002-expanded-animations)
  JsonObject animation = doc.createNestedObject("animation");
  animation["globalProfile"] = _config.animationProfile;
  animation["speed"] = _config.animationSpeed;
  animation["crossfadeEnabled"] = _config.crossfadeEnabled;

  // Per-tube profiles
  JsonArray tubeProfiles = animation.createNestedArray("tubeProfiles");
  for (uint8_t i = 0; i < TUBE_COUNT; i++) {
    tubeProfiles.add(_config.tubeProfiles[i]);
  }

  // Anti-poisoning settings
  JsonObject antiPoison = doc.createNestedObject("antiPoison");
  antiPoison["enabled"] = _config.antiPoisonEnabled;
  antiPoison["intervalMinutes"] = _config.antiPoisonIntervalMin;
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

  // Animation settings (002-expanded-animations)
  // Support both old format (animationProfile at root) and new format (animation object)
  if (doc.containsKey("animation")) {
    JsonObjectConst anim = doc["animation"];
    _config.animationProfile = anim["globalProfile"] | "FULL";
    _config.animationSpeed = anim["speed"] | 100;
    _config.crossfadeEnabled = anim["crossfadeEnabled"] | false;

    // Per-tube profiles
    if (anim.containsKey("tubeProfiles")) {
      JsonArrayConst tubes = anim["tubeProfiles"];
      for (size_t i = 0; i < tubes.size() && i < TUBE_COUNT; i++) {
        _config.tubeProfiles[i] = tubes[i] | "GLOBAL";
      }
    }
  } else {
    // Legacy format: animationProfile at root
    _config.animationProfile = doc["animationProfile"] | "FULL";
    _config.animationSpeed = 100;
    _config.crossfadeEnabled = false;
    for (uint8_t i = 0; i < TUBE_COUNT; i++) {
      _config.tubeProfiles[i] = "GLOBAL";
    }
  }

  // Anti-poisoning settings
  if (doc.containsKey("antiPoison")) {
    JsonObjectConst ap = doc["antiPoison"];
    _config.antiPoisonEnabled = ap["enabled"] | true;
    _config.antiPoisonIntervalMin = ap["intervalMinutes"] | 60;
  } else {
    // Defaults if not present
    _config.antiPoisonEnabled = true;
    _config.antiPoisonIntervalMin = 60;
  }

  return true;
}
