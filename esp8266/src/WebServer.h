#ifndef CLOCK_WEB_SERVER_H
#define CLOCK_WEB_SERVER_H

#include <Arduino.h>
#include <ESP8266WebServer.h>
#include "ConfigManager.h"
#include "SerialBridge.h"

class ClockWebServer {
public:
  ClockWebServer(ConfigManager& config, SerialBridge& bridge, uint16_t port = 80);

  // Initialize and start the web server
  void begin();

  // Call in loop() to handle client requests
  void handleClient();

  // Get server instance for advanced usage
  ESP8266WebServer& getServer() { return _server; }

private:
  ESP8266WebServer _server;
  ConfigManager& _config;
  SerialBridge& _bridge;

  // Route handlers - API endpoints
  void handleGetStatus();
  void handleGetConfig();
  void handlePostConfig();
  void handlePostBrightness();
  void handlePostNightMode();
  void handlePostAnimation();

  // Animation endpoints (002-expanded-animations: T012-T014)
  void handleGetAnimationProfile();
  void handlePostAnimationProfile();
  void handleGetAnimationStatus();
  void handlePostAnimationSpeed();
  void handlePostAnimationCrossfade();
  void handleGetAntiPoison();
  void handlePostAntiPoison();
  void handlePostAntiPoisonTrigger();
  void handleGetTubeProfile();
  void handlePostTubeProfile();

  void handleGetWiFiStatus();
  void handleGetWiFiScan();
  void handlePostWiFi();
  void handleGetTime();
  void handlePostTime();
  void handlePostReboot();
  void handlePostFactoryReset();
  void handleGetSync();
  void handleGetHealth();

  // Route handlers - Setup pages
  void handleSetup();
  void handleCaptivePortal();

  // Route handlers - OTA update
  void handleUpdate();
  void handleUpdateUpload();
  void handleUpdateStatus();

  // Route handlers - Static files
  void handleRoot();
  void handleCSS();
  void handleNotFound();

  // CORS support
  void sendCORSHeaders();
  void handleOptions();

  // Helper methods
  void sendJSON(int code, const String& json);
  void sendError(int code, const String& message);
  void sendOK(const String& message = "OK");
};

#endif // CLOCK_WEB_SERVER_H
