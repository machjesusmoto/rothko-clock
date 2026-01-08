#ifndef OTA_MANAGER_H
#define OTA_MANAGER_H

#include <Arduino.h>
#include <ArduinoOTA.h>

// Firmware version - update with each release
#define FIRMWARE_VERSION "1.0.0"
#define FIRMWARE_BUILD_DATE __DATE__ " " __TIME__

// ESP8266 firmware magic byte
#define ESP8266_MAGIC_BYTE 0xE9

// OTA update states (prefixed to avoid ArduinoOTA conflicts)
enum OTAState {
  ROTHKO_OTA_IDLE,
  ROTHKO_OTA_IN_PROGRESS,
  ROTHKO_OTA_SUCCESS,
  ROTHKO_OTA_ERROR
};

// OTA error codes
enum OTAError {
  OTA_ERR_NONE = 0,
  OTA_ERR_AUTH_FAILED,
  OTA_ERR_BEGIN_FAILED,
  OTA_ERR_CONNECT_FAILED,
  OTA_ERR_RECEIVE_FAILED,
  OTA_ERR_END_FAILED,
  OTA_ERR_INVALID_FIRMWARE,
  OTA_ERR_NO_SPACE,
  OTA_ERR_UPLOAD_FAILED
};

class OTAManager {
public:
  OTAManager();

  // Initialize OTA with optional password
  void begin(const char* hostname = "rothko-clock", const char* password = nullptr);

  // Call in loop() to handle OTA requests
  void handle();

  // Get current state and progress
  OTAState getState() const { return _state; }
  uint8_t getProgress() const { return _progress; }
  OTAError getLastError() const { return _lastError; }
  const char* getErrorString() const;

  // Version information
  static const char* getFirmwareVersion() { return FIRMWARE_VERSION; }
  static const char* getBuildDate() { return FIRMWARE_BUILD_DATE; }

  // Web upload support
  bool beginUpdate(size_t size);
  bool writeUpdate(uint8_t* data, size_t len);
  bool endUpdate();
  void abortUpdate();

  // Firmware validation
  static bool validateFirmware(uint8_t* data, size_t len);
  static bool checkMagicByte(uint8_t firstByte);

  // Callbacks
  void setProgressCallback(void (*callback)(uint8_t progress));
  void setCompletionCallback(void (*callback)(bool success));

private:
  OTAState _state;
  uint8_t _progress;
  OTAError _lastError;
  size_t _updateSize;
  size_t _writtenBytes;

  void (*_progressCallback)(uint8_t);
  void (*_completionCallback)(bool);

  void setState(OTAState state);
  void setError(OTAError error);
};

#endif // OTA_MANAGER_H
