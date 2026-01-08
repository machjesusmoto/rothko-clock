#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <DNSServer.h>
#include "ConfigManager.h"
#include "SerialBridge.h"
#include "WebServer.h"
#include "OTAManager.h"

// Global instances
ConfigManager configManager;
SerialBridge serialBridge;
ClockWebServer* webServer = nullptr;
DNSServer dnsServer;
OTAManager otaManager;

// AP mode configuration
static const char* AP_PASSWORD = "nixieclock";
static const IPAddress AP_IP(192, 168, 4, 1);
static const IPAddress AP_GATEWAY(192, 168, 4, 1);
static const IPAddress AP_SUBNET(255, 255, 255, 0);
static char apSSID[24];  // "RothkoClock-XXXX" format
static const uint16_t DNS_PORT = 53;

// WiFi state
enum WiFiStateEnum {
  WIFI_STATE_DISCONNECTED,
  WIFI_STATE_CONNECTING,
  WIFI_STATE_CONNECTED,
  WIFI_STATE_AP_ONLY
};

static WiFiStateEnum wifiState = WIFI_STATE_DISCONNECTED;
static unsigned long lastWiFiAttempt = 0;
static const unsigned long WIFI_RETRY_INTERVAL = 30000;  // 30 seconds
static bool wifiCredentialsChanged = false;  // Flag set when credentials change

// AP auto-disable when connected to WiFi
static bool apActive = false;
static unsigned long connectedTime = 0;
static const unsigned long AP_SHUTDOWN_DELAY = 60000;  // 60 seconds after WiFi connect

// WiFi event handlers (stored to prevent deallocation)
WiFiEventHandler stationConnectedHandler;
WiFiEventHandler stationDisconnectedHandler;
WiFiEventHandler stationGotIPHandler;

// Forward declarations
void generateAPName();
void setupAP();
void setupWiFiEvents();
void connectWiFi();
void checkWiFiStatus();
void syncConfigToAVR();
void onWiFiConnect(const WiFiEventStationModeConnected& event);
void onWiFiDisconnect(const WiFiEventStationModeDisconnected& event);
void onWiFiGotIP(const WiFiEventStationModeGotIP& event);

void setup() {
  // Initialize serial for AVR communication (uses Serial)
  serialBridge.begin(115200);

  // Small delay for serial to stabilize
  delay(100);

  Serial.println(F("\n[Main] Rothko Clock ESP8266 Starting..."));

  // Initialize configuration
  if (!configManager.begin()) {
    Serial.println(F("[Main] CRITICAL: Config init failed!"));
  }

  // Setup WiFi event handlers
  setupWiFiEvents();

  // Always start AP mode for configuration access
  setupAP();

  // Attempt to connect to configured WiFi
  if (configManager.hasWiFiCredentials()) {
    connectWiFi();
  } else {
    Serial.println(F("[Main] No WiFi credentials, AP-only mode"));
    wifiState = WIFI_STATE_AP_ONLY;
  }

  // Initialize web server
  webServer = new ClockWebServer(configManager, serialBridge, 80);
  webServer->begin();

  // Initialize OTA updates
  otaManager.begin(apSSID, nullptr);  // Use AP name as OTA hostname, no password

  // Check AVR connection and sync config
  if (serialBridge.ping()) {
    Serial.println(F("[Main] AVR connection OK"));
    syncConfigToAVR();
  } else {
    Serial.println(F("[Main] WARNING: AVR not responding"));
  }

  Serial.println(F("[Main] Setup complete"));
  Serial.print(F("[Main] AP IP: "));
  Serial.println(WiFi.softAPIP());
}

void loop() {
  // Process captive portal DNS requests
  dnsServer.processNextRequest();

  // Handle web server requests
  webServer->handleClient();

  // Handle OTA updates (ArduinoOTA)
  otaManager.handle();

  // Check WiFi connection status periodically
  checkWiFiStatus();

  // Yield to allow WiFi stack processing
  yield();
}

void generateAPName() {
  // Generate unique AP name using last 4 hex digits of MAC address
  uint8_t mac[6];
  WiFi.macAddress(mac);
  snprintf(apSSID, sizeof(apSSID), "RothkoClock-%02X%02X", mac[4], mac[5]);
}

void setupAP() {
  Serial.println(F("[WiFi] Starting AP mode..."));

  WiFi.mode(WIFI_AP_STA);  // Both AP and Station mode

  // Generate unique AP name from MAC
  generateAPName();

  // Configure AP
  WiFi.softAPConfig(AP_IP, AP_GATEWAY, AP_SUBNET);
  WiFi.softAP(apSSID, AP_PASSWORD);
  apActive = true;

  // Start captive portal DNS - redirect all domains to our IP
  dnsServer.start(DNS_PORT, "*", AP_IP);
  Serial.println(F("[WiFi] Captive portal DNS started"));

  Serial.print(F("[WiFi] AP SSID: "));
  Serial.println(apSSID);
  Serial.print(F("[WiFi] AP IP: "));
  Serial.println(WiFi.softAPIP());
}

void connectWiFi() {
  const ClockConfig& cfg = configManager.getConfig();

  Serial.print(F("[WiFi] Connecting to: "));
  Serial.println(cfg.wifiSSID);

  WiFi.begin(cfg.wifiSSID.c_str(), cfg.wifiPassword.c_str());
  wifiState = WIFI_STATE_CONNECTING;
  lastWiFiAttempt = millis();
}

void checkWiFiStatus() {
  // Handle credential changes from web interface
  if (wifiCredentialsChanged) {
    wifiCredentialsChanged = false;
    Serial.println(F("[WiFi] Credentials changed, reconnecting..."));
    WiFi.disconnect();
    delay(100);
    if (configManager.hasWiFiCredentials()) {
      connectWiFi();
    } else {
      wifiState = WIFI_STATE_AP_ONLY;
    }
    return;
  }

  switch (wifiState) {
    case WIFI_STATE_CONNECTING:
      // Event handlers update state on success
      // Check for timeout
      if (millis() - lastWiFiAttempt > WIFI_RETRY_INTERVAL) {
        Serial.println(F("[WiFi] Connection timeout, retrying..."));
        WiFi.disconnect();
        connectWiFi();
      }
      break;

    case WIFI_STATE_CONNECTED:
      // Auto-disable AP after delay when connected to WiFi
      if (apActive && (millis() - connectedTime > AP_SHUTDOWN_DELAY)) {
        Serial.println(F("[WiFi] Connected to network - disabling AP for security"));
        WiFi.softAPdisconnect(true);
        dnsServer.stop();
        apActive = false;
        WiFi.mode(WIFI_STA);  // Switch to station-only mode
      }
      break;

    case WIFI_STATE_DISCONNECTED:
      if (configManager.hasWiFiCredentials()) {
        if (millis() - lastWiFiAttempt > WIFI_RETRY_INTERVAL) {
          connectWiFi();
        }
      } else {
        wifiState = WIFI_STATE_AP_ONLY;
      }
      break;

    case WIFI_STATE_AP_ONLY:
      // Check if credentials have been configured
      if (configManager.hasWiFiCredentials()) {
        connectWiFi();
      }
      break;
  }
}

void syncConfigToAVR() {
  const ClockConfig& cfg = configManager.getConfig();

  Serial.println(F("[Main] Syncing config to AVR..."));

  // Sync brightness
  if (serialBridge.setBrightness(cfg.brightness)) {
    Serial.print(F("[Main] Brightness: "));
    Serial.println(cfg.brightness);
  }

  // Sync night mode
  if (serialBridge.setNightMode(cfg.nightStartHour, cfg.nightEndHour, cfg.nightDim)) {
    Serial.print(F("[Main] Night mode: "));
    Serial.print(cfg.nightStartHour);
    Serial.print(F("-"));
    Serial.print(cfg.nightEndHour);
    Serial.print(F(" dim="));
    Serial.println(cfg.nightDim);
  }

  // Sync animation profile
  if (serialBridge.setAnimation(cfg.animationProfile)) {
    Serial.print(F("[Main] Animation: "));
    Serial.println(cfg.animationProfile);
  }

  Serial.println(F("[Main] Config sync complete"));
}

// Setup WiFi event handlers for robust connection management
void setupWiFiEvents() {
  stationConnectedHandler = WiFi.onStationModeConnected(onWiFiConnect);
  stationDisconnectedHandler = WiFi.onStationModeDisconnected(onWiFiDisconnect);
  stationGotIPHandler = WiFi.onStationModeGotIP(onWiFiGotIP);
  Serial.println(F("[WiFi] Event handlers registered"));
}

// Event: WiFi connected to AP (before IP)
void onWiFiConnect(const WiFiEventStationModeConnected& event) {
  Serial.print(F("[WiFi] Connected to: "));
  Serial.println(event.ssid);
}

// Event: WiFi disconnected from AP
void onWiFiDisconnect(const WiFiEventStationModeDisconnected& event) {
  Serial.print(F("[WiFi] Disconnected from: "));
  Serial.print(event.ssid);
  Serial.print(F(" reason: "));
  Serial.println(event.reason);

  // Update state if we thought we were connected
  if (wifiState == WIFI_STATE_CONNECTED) {
    wifiState = WIFI_STATE_DISCONNECTED;
    lastWiFiAttempt = millis();  // Start retry timer

    // Re-enable AP for recovery if it was disabled
    if (!apActive) {
      Serial.println(F("[WiFi] Re-enabling AP for recovery"));
      WiFi.mode(WIFI_AP_STA);
      WiFi.softAPConfig(AP_IP, AP_GATEWAY, AP_SUBNET);
      WiFi.softAP(apSSID, AP_PASSWORD);
      dnsServer.start(DNS_PORT, "*", AP_IP);
      apActive = true;
    }
  }
}

// Event: WiFi got IP address
void onWiFiGotIP(const WiFiEventStationModeGotIP& event) {
  Serial.println(F("[WiFi] Got IP!"));
  Serial.print(F("[WiFi] Station IP: "));
  Serial.println(event.ip);
  Serial.print(F("[WiFi] Gateway: "));
  Serial.println(event.gw);

  wifiState = WIFI_STATE_CONNECTED;
  connectedTime = millis();  // Start AP shutdown timer
}

// Called from web server when credentials are updated
void notifyWiFiCredentialsChanged() {
  wifiCredentialsChanged = true;
}
