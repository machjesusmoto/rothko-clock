#include "OTAManager.h"
#include <Updater.h>

OTAManager::OTAManager()
    : _state(ROTHKO_OTA_IDLE),
      _progress(0),
      _lastError(OTA_ERR_NONE),
      _updateSize(0),
      _writtenBytes(0),
      _progressCallback(nullptr),
      _completionCallback(nullptr) {}

void OTAManager::begin(const char* hostname, const char* password) {
  ArduinoOTA.setHostname(hostname);

  if (password != nullptr && strlen(password) > 0) {
    ArduinoOTA.setPassword(password);
  }

  ArduinoOTA.onStart([this]() {
    Serial.println(F("[OTA] Network update starting..."));
    setState(ROTHKO_OTA_IN_PROGRESS);
    _progress = 0;
    _lastError = OTA_ERR_NONE;
  });

  ArduinoOTA.onEnd([this]() {
    Serial.println(F("\n[OTA] Update complete!"));
    setState(ROTHKO_OTA_SUCCESS);
    _progress = 100;
    if (_completionCallback) {
      _completionCallback(true);
    }
  });

  ArduinoOTA.onProgress([this](unsigned int progress, unsigned int total) {
    uint8_t pct = (progress * 100) / total;
    if (pct != _progress) {
      _progress = pct;
      Serial.printf("[OTA] Progress: %u%%\r", pct);
      if (_progressCallback) {
        _progressCallback(pct);
      }
    }
  });

  ArduinoOTA.onError([this](ota_error_t error) {
    Serial.printf("\n[OTA] Error[%u]: ", error);
    switch (error) {
      case OTA_AUTH_ERROR:
        Serial.println(F("Auth Failed"));
        setError(OTA_ERR_AUTH_FAILED);
        break;
      case OTA_BEGIN_ERROR:
        Serial.println(F("Begin Failed"));
        setError(OTA_ERR_BEGIN_FAILED);
        break;
      case OTA_CONNECT_ERROR:
        Serial.println(F("Connect Failed"));
        setError(OTA_ERR_CONNECT_FAILED);
        break;
      case OTA_RECEIVE_ERROR:
        Serial.println(F("Receive Failed"));
        setError(OTA_ERR_RECEIVE_FAILED);
        break;
      case OTA_END_ERROR:
        Serial.println(F("End Failed"));
        setError(OTA_ERR_END_FAILED);
        break;
    }
    setState(ROTHKO_OTA_ERROR);
    if (_completionCallback) {
      _completionCallback(false);
    }
  });

  ArduinoOTA.begin();
  Serial.println(F("[OTA] ArduinoOTA initialized"));
  Serial.print(F("[OTA] Firmware version: "));
  Serial.println(FIRMWARE_VERSION);
}

void OTAManager::handle() {
  ArduinoOTA.handle();
}

void OTAManager::setState(OTAState state) {
  _state = state;
}

void OTAManager::setError(OTAError error) {
  _lastError = error;
}

const char* OTAManager::getErrorString() const {
  switch (_lastError) {
    case OTA_ERR_NONE:
      return "No error";
    case OTA_ERR_AUTH_FAILED:
      return "Authentication failed";
    case OTA_ERR_BEGIN_FAILED:
      return "Update begin failed";
    case OTA_ERR_CONNECT_FAILED:
      return "Connection failed";
    case OTA_ERR_RECEIVE_FAILED:
      return "Receive failed";
    case OTA_ERR_END_FAILED:
      return "Update end failed";
    case OTA_ERR_INVALID_FIRMWARE:
      return "Invalid firmware file";
    case OTA_ERR_NO_SPACE:
      return "Not enough space";
    case OTA_ERR_UPLOAD_FAILED:
      return "Upload failed";
    default:
      return "Unknown error";
  }
}

bool OTAManager::beginUpdate(size_t size) {
  Serial.printf("[OTA] Web update starting, size: %u bytes\n", size);

  // Check available space
  size_t maxSize = (ESP.getFreeSketchSpace() - 0x1000) & 0xFFFFF000;
  if (size > maxSize) {
    Serial.printf("[OTA] Not enough space: need %u, have %u\n", size, maxSize);
    setError(OTA_ERR_NO_SPACE);
    setState(ROTHKO_OTA_ERROR);
    return false;
  }

  if (!Update.begin(size)) {
    Serial.println(F("[OTA] Update.begin() failed"));
    setError(OTA_ERR_BEGIN_FAILED);
    setState(ROTHKO_OTA_ERROR);
    return false;
  }

  _updateSize = size;
  _writtenBytes = 0;
  _progress = 0;
  _lastError = OTA_ERR_NONE;
  setState(ROTHKO_OTA_IN_PROGRESS);

  return true;
}

bool OTAManager::writeUpdate(uint8_t* data, size_t len) {
  if (_state != ROTHKO_OTA_IN_PROGRESS) {
    return false;
  }

  // Validate first chunk (must contain magic byte)
  if (_writtenBytes == 0) {
    if (!validateFirmware(data, len)) {
      Serial.println(F("[OTA] Invalid firmware file"));
      setError(OTA_ERR_INVALID_FIRMWARE);
      setState(ROTHKO_OTA_ERROR);
      Update.end(false);
      return false;
    }
  }

  size_t written = Update.write(data, len);
  if (written != len) {
    Serial.printf("[OTA] Write failed: wrote %u of %u\n", written, len);
    setError(OTA_ERR_UPLOAD_FAILED);
    setState(ROTHKO_OTA_ERROR);
    Update.end(false);
    return false;
  }

  _writtenBytes += written;

  // Calculate and report progress
  if (_updateSize > 0) {
    uint8_t newProgress = (_writtenBytes * 100) / _updateSize;
    if (newProgress != _progress) {
      _progress = newProgress;
      if (_progressCallback) {
        _progressCallback(_progress);
      }
    }
  }

  return true;
}

bool OTAManager::endUpdate() {
  if (_state != ROTHKO_OTA_IN_PROGRESS) {
    return false;
  }

  if (!Update.end(true)) {
    Serial.println(F("[OTA] Update.end() failed"));
    setError(OTA_ERR_END_FAILED);
    setState(ROTHKO_OTA_ERROR);
    return false;
  }

  Serial.println(F("[OTA] Update successful!"));
  _progress = 100;
  setState(ROTHKO_OTA_SUCCESS);

  if (_completionCallback) {
    _completionCallback(true);
  }

  return true;
}

void OTAManager::abortUpdate() {
  if (_state == ROTHKO_OTA_IN_PROGRESS) {
    Update.end(false);
    setState(ROTHKO_OTA_IDLE);
    Serial.println(F("[OTA] Update aborted"));
  }
}

bool OTAManager::validateFirmware(uint8_t* data, size_t len) {
  if (len < 1) {
    return false;
  }
  return checkMagicByte(data[0]);
}

bool OTAManager::checkMagicByte(uint8_t firstByte) {
  // ESP8266 firmware must start with magic byte 0xE9
  if (firstByte != ESP8266_MAGIC_BYTE) {
    Serial.printf("[OTA] Invalid magic byte: 0x%02X (expected 0x%02X)\n",
                  firstByte, ESP8266_MAGIC_BYTE);
    return false;
  }
  return true;
}

void OTAManager::setProgressCallback(void (*callback)(uint8_t)) {
  _progressCallback = callback;
}

void OTAManager::setCompletionCallback(void (*callback)(bool)) {
  _completionCallback = callback;
}
