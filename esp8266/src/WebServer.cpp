#include "WebServer.h"
#include <ArduinoJson.h>
#include "OTAManager.h"

// External function to trigger WiFi reconnection (defined in main.cpp)
extern void notifyWiFiCredentialsChanged();

// External OTA manager (defined in main.cpp)
extern OTAManager otaManager;

// HTML content stored in PROGMEM to save RAM
static const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Rothko Clock</title>
  <link rel="stylesheet" href="/styles.css">
</head>
<body>
  <div class="container">
    <h1>Rothko Clock</h1>
    <div id="status" class="card">
      <h2>Status</h2>
      <div class="status-grid">
        <div class="status-item">
          <span class="label">Time</span>
          <span id="time" class="value">--:--:--</span>
        </div>
        <div class="status-item">
          <span class="label">Mode</span>
          <span id="mode" class="value">--</span>
        </div>
        <div class="status-item">
          <span class="label">Brightness</span>
          <span id="brightness-val" class="value">--</span>
        </div>
        <div class="status-item">
          <span class="label">Night Mode</span>
          <span id="night-mode" class="value">--</span>
        </div>
      </div>
    </div>
    <div class="card">
      <h2>Brightness</h2>
      <input type="range" id="brightness" min="0" max="255" value="255">
      <button onclick="setBrightness()">Set</button>
    </div>
    <div class="card">
      <h2>Animation</h2>
      <select id="animation">
        <option value="FULL">Full</option>
        <option value="MINIMAL">Minimal</option>
      </select>
      <button onclick="setAnimation()">Set Profile</button>
      <button onclick="triggerDemo()" class="btn-secondary">Demo Animation</button>
    </div>
    <div class="card">
      <h2>Night Mode</h2>
      <div class="form-row">
        <label>Start Hour (0-23)</label>
        <input type="number" id="night-start" min="0" max="23" value="22">
      </div>
      <div class="form-row">
        <label>End Hour (0-23)</label>
        <input type="number" id="night-end" min="0" max="23" value="6">
      </div>
      <div class="form-row">
        <label>Dim Level (0-255)</label>
        <input type="number" id="night-dim" min="0" max="255" value="128">
      </div>
      <button onclick="setNightMode()">Set</button>
    </div>
    <div class="card">
      <h2>WiFi</h2>
      <div class="form-row">
        <label>SSID</label>
        <input type="text" id="wifi-ssid" maxlength="32">
      </div>
      <div class="form-row">
        <label>Password</label>
        <input type="password" id="wifi-password" maxlength="64">
      </div>
      <button onclick="setWiFi()">Save &amp; Reconnect</button>
    </div>
    <div class="card">
      <h2>Time Sync</h2>
      <button onclick="syncTime()">Sync from Browser</button>
    </div>
    <div class="card">
      <h2>System</h2>
      <div class="status-grid">
        <div class="status-item">
          <span class="label">Firmware</span>
          <span id="fw-version" class="value">--</span>
        </div>
        <div class="status-item">
          <span class="label">Build</span>
          <span id="fw-build" class="value">--</span>
        </div>
        <div class="status-item">
          <span class="label">Free Memory</span>
          <span id="free-heap" class="value">--</span>
        </div>
      </div>
      <a href="/update" class="btn-link">Firmware Update</a>
      <button onclick="reboot()" class="btn-danger">Reboot</button>
    </div>
  </div>
  <script>
    function api(method, path, body) {
      const opts = { method, headers: { 'Content-Type': 'application/json' } };
      if (body) opts.body = JSON.stringify(body);
      return fetch(path, opts).then(r => r.json());
    }
    function refreshStatus() {
      api('GET', '/status').then(d => {
        if (d.time) document.getElementById('time').textContent = d.time;
        if (d.mode !== undefined) {
          const modes = ['STARTUP', 'NORMAL', 'TOP_OF_HOUR'];
          document.getElementById('mode').textContent = modes[d.mode] || d.mode;
        }
        if (d.brightness !== undefined) document.getElementById('brightness-val').textContent = d.brightness;
        if (d.nightModeActive !== undefined) document.getElementById('night-mode').textContent = d.nightModeActive ? 'Active' : 'Inactive';
      }).catch(e => console.error('Status error:', e));
    }
    function loadConfig() {
      api('GET', '/config').then(d => {
        if (d.brightness !== undefined) document.getElementById('brightness').value = d.brightness;
        if (d.animationProfile) document.getElementById('animation').value = d.animationProfile;
        if (d.nightMode) {
          document.getElementById('night-start').value = d.nightMode.startHour;
          document.getElementById('night-end').value = d.nightMode.endHour;
          document.getElementById('night-dim').value = d.nightMode.dim;
        }
        if (d.wifi && d.wifi.ssid) document.getElementById('wifi-ssid').value = d.wifi.ssid;
      }).catch(e => console.error('Config error:', e));
    }
    function setBrightness() {
      const v = parseInt(document.getElementById('brightness').value);
      api('POST', '/brightness', { value: v }).then(refreshStatus);
    }
    function setAnimation() {
      const m = document.getElementById('animation').value;
      api('POST', '/animation', { mode: m }).then(refreshStatus);
    }
    function triggerDemo() {
      api('POST', '/animation', { mode: 'STARTUP_SLOT' }).then(() => {
        alert('Demo animation triggered!');
        refreshStatus();
      });
    }
    function setNightMode() {
      const s = parseInt(document.getElementById('night-start').value);
      const e = parseInt(document.getElementById('night-end').value);
      const d = parseInt(document.getElementById('night-dim').value);
      api('POST', '/nightmode', { startHour: s, endHour: e, dim: d }).then(refreshStatus);
    }
    function setWiFi() {
      const ssid = document.getElementById('wifi-ssid').value;
      const password = document.getElementById('wifi-password').value;
      api('POST', '/wifi', { ssid, password }).then(() => {
        alert('WiFi settings saved. Device will reconnect.');
      });
    }
    function syncTime() {
      const now = new Date();
      api('POST', '/time', {
        year: now.getFullYear(),
        month: now.getMonth() + 1,
        day: now.getDate(),
        hour: now.getHours(),
        minute: now.getMinutes(),
        second: now.getSeconds()
      }).then(() => refreshStatus());
    }
    function loadSystemInfo() {
      api('GET', '/update/status').then(d => {
        if (d.version) document.getElementById('fw-version').textContent = 'v' + d.version;
        if (d.buildDate) document.getElementById('fw-build').textContent = d.buildDate;
        if (d.freeHeap) document.getElementById('free-heap').textContent = Math.round(d.freeHeap / 1024) + ' KB';
      }).catch(e => console.error('System info error:', e));
    }
    function reboot() {
      if (confirm('Are you sure you want to reboot?')) {
        api('POST', '/reboot').then(() => {
          alert('Rebooting...');
          setTimeout(() => location.reload(), 5000);
        });
      }
    }
    loadConfig();
    loadSystemInfo();
    refreshStatus();
    setInterval(refreshStatus, 5000);
  </script>
</body>
</html>
)rawliteral";

ClockWebServer::ClockWebServer(ConfigManager& config, SerialBridge& bridge, uint16_t port)
    : _server(port), _config(config), _bridge(bridge) {}

void ClockWebServer::begin() {
  // CORS preflight
  _server.on("/status", HTTP_OPTIONS, [this]() { handleOptions(); });
  _server.on("/config", HTTP_OPTIONS, [this]() { handleOptions(); });
  _server.on("/brightness", HTTP_OPTIONS, [this]() { handleOptions(); });
  _server.on("/nightmode", HTTP_OPTIONS, [this]() { handleOptions(); });
  _server.on("/animation", HTTP_OPTIONS, [this]() { handleOptions(); });
  _server.on("/animation/profile", HTTP_OPTIONS, [this]() { handleOptions(); });
  _server.on("/animation/status", HTTP_OPTIONS, [this]() { handleOptions(); });
  _server.on("/animation/speed", HTTP_OPTIONS, [this]() { handleOptions(); });
  _server.on("/animation/crossfade", HTTP_OPTIONS, [this]() { handleOptions(); });
  _server.on("/antipoison", HTTP_OPTIONS, [this]() { handleOptions(); });
  _server.on("/antipoison/trigger", HTTP_OPTIONS, [this]() { handleOptions(); });
  _server.on("/animation/tube", HTTP_OPTIONS, [this]() { handleOptions(); });
  _server.on("/wifi", HTTP_OPTIONS, [this]() { handleOptions(); });
  _server.on("/wifi/status", HTTP_OPTIONS, [this]() { handleOptions(); });
  _server.on("/wifi/scan", HTTP_OPTIONS, [this]() { handleOptions(); });
  _server.on("/time", HTTP_OPTIONS, [this]() { handleOptions(); });
  _server.on("/reboot", HTTP_OPTIONS, [this]() { handleOptions(); });
  _server.on("/update", HTTP_OPTIONS, [this]() { handleOptions(); });
  _server.on("/update/status", HTTP_OPTIONS, [this]() { handleOptions(); });

  // Static files
  _server.on("/", HTTP_GET, [this]() { handleRoot(); });
  _server.on("/setup", HTTP_GET, [this]() { handleSetup(); });
  _server.on("/styles.css", HTTP_GET, [this]() { handleCSS(); });

  // Captive portal detection URLs - redirect to setup page
  _server.on("/generate_204", HTTP_GET, [this]() { handleCaptivePortal(); });     // Android
  _server.on("/hotspot-detect.html", HTTP_GET, [this]() { handleCaptivePortal(); }); // iOS/macOS
  _server.on("/ncsi.txt", HTTP_GET, [this]() { handleCaptivePortal(); });          // Windows
  _server.on("/connecttest.txt", HTTP_GET, [this]() { handleCaptivePortal(); });   // Windows
  _server.on("/success.txt", HTTP_GET, [this]() { handleCaptivePortal(); });       // Firefox
  _server.on("/fwlink", HTTP_GET, [this]() { handleCaptivePortal(); });            // Windows

  // API endpoints
  _server.on("/status", HTTP_GET, [this]() { handleGetStatus(); });
  _server.on("/config", HTTP_GET, [this]() { handleGetConfig(); });
  _server.on("/config", HTTP_POST, [this]() { handlePostConfig(); });
  _server.on("/brightness", HTTP_POST, [this]() { handlePostBrightness(); });
  _server.on("/nightmode", HTTP_POST, [this]() { handlePostNightMode(); });
  _server.on("/animation", HTTP_POST, [this]() { handlePostAnimation(); });

  // Animation endpoints (002-expanded-animations)
  _server.on("/animation/profile", HTTP_GET, [this]() { handleGetAnimationProfile(); });
  _server.on("/animation/profile", HTTP_POST, [this]() { handlePostAnimationProfile(); });
  _server.on("/animation/status", HTTP_GET, [this]() { handleGetAnimationStatus(); });
  _server.on("/animation/speed", HTTP_POST, [this]() { handlePostAnimationSpeed(); });
  _server.on("/animation/crossfade", HTTP_POST, [this]() { handlePostAnimationCrossfade(); });
  _server.on("/antipoison", HTTP_GET, [this]() { handleGetAntiPoison(); });
  _server.on("/antipoison", HTTP_POST, [this]() { handlePostAntiPoison(); });
  _server.on("/antipoison/trigger", HTTP_POST, [this]() { handlePostAntiPoisonTrigger(); });
  _server.on("/animation/tube", HTTP_GET, [this]() { handleGetTubeProfile(); });
  _server.on("/animation/tube", HTTP_POST, [this]() { handlePostTubeProfile(); });

  _server.on("/wifi/status", HTTP_GET, [this]() { handleGetWiFiStatus(); });
  _server.on("/wifi/scan", HTTP_GET, [this]() { handleGetWiFiScan(); });
  _server.on("/wifi", HTTP_POST, [this]() { handlePostWiFi(); });
  _server.on("/time", HTTP_GET, [this]() { handleGetTime(); });
  _server.on("/time", HTTP_POST, [this]() { handlePostTime(); });
  _server.on("/reboot", HTTP_POST, [this]() { handlePostReboot(); });
  _server.on("/reset", HTTP_POST, [this]() { handlePostFactoryReset(); });
  _server.on("/sync", HTTP_GET, [this]() { handleGetSync(); });
  _server.on("/health", HTTP_GET, [this]() { handleGetHealth(); });
  _server.on("/reset", HTTP_OPTIONS, [this]() { handleOptions(); });
  _server.on("/sync", HTTP_OPTIONS, [this]() { handleOptions(); });
  _server.on("/health", HTTP_OPTIONS, [this]() { handleOptions(); });

  // OTA update endpoints
  _server.on("/update", HTTP_GET, [this]() { handleUpdate(); });
  _server.on("/update/status", HTTP_GET, [this]() { handleUpdateStatus(); });
  _server.on("/update", HTTP_POST, [this]() { handleUpdateUpload(); },
    [this]() {
      // File upload handler - called for each chunk
      HTTPUpload& upload = _server.upload();
      if (upload.status == UPLOAD_FILE_START) {
        Serial.printf("[OTA] Upload start: %s\n", upload.filename.c_str());
        if (!otaManager.beginUpdate(upload.totalSize > 0 ? upload.totalSize : 1024 * 1024)) {
          Serial.println(F("[OTA] Begin failed"));
        }
      } else if (upload.status == UPLOAD_FILE_WRITE) {
        if (!otaManager.writeUpdate(upload.buf, upload.currentSize)) {
          Serial.println(F("[OTA] Write failed"));
        }
      } else if (upload.status == UPLOAD_FILE_END) {
        if (otaManager.endUpdate()) {
          Serial.println(F("[OTA] Upload complete"));
        }
      } else if (upload.status == UPLOAD_FILE_ABORTED) {
        otaManager.abortUpdate();
        Serial.println(F("[OTA] Upload aborted"));
      }
    }
  );

  // 404 handler
  _server.onNotFound([this]() { handleNotFound(); });

  _server.begin();
  Serial.println(F("[WebServer] Started on port 80"));
}

void ClockWebServer::handleClient() {
  _server.handleClient();
}

void ClockWebServer::sendCORSHeaders() {
  _server.sendHeader("Access-Control-Allow-Origin", "*");
  _server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  _server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
}

void ClockWebServer::handleOptions() {
  sendCORSHeaders();
  _server.send(204);
}

void ClockWebServer::sendJSON(int code, const String& json) {
  sendCORSHeaders();
  _server.send(code, "application/json", json);
}

void ClockWebServer::sendError(int code, const String& message) {
  StaticJsonDocument<128> doc;
  doc["error"] = message;
  String json;
  serializeJson(doc, json);
  sendJSON(code, json);
}

void ClockWebServer::sendOK(const String& message) {
  StaticJsonDocument<128> doc;
  doc["status"] = "ok";
  doc["message"] = message;
  String json;
  serializeJson(doc, json);
  sendJSON(200, json);
}

void ClockWebServer::handleRoot() {
  _server.send_P(200, "text/html", INDEX_HTML);
}

void ClockWebServer::handleCSS() {
  // CSS will be served from LittleFS in production
  // For now, inline minimal styles
  static const char CSS[] PROGMEM = R"rawliteral(
* { box-sizing: border-box; margin: 0; padding: 0; }
body { font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif; background: #1a1a2e; color: #eee; padding: 1rem; }
.container { max-width: 480px; margin: 0 auto; }
h1 { text-align: center; margin-bottom: 1rem; color: #e94560; }
h2 { font-size: 1rem; margin-bottom: 0.5rem; color: #0f3460; background: #e94560; padding: 0.5rem; border-radius: 4px 4px 0 0; }
.card { background: #16213e; border-radius: 8px; margin-bottom: 1rem; overflow: hidden; }
.card > *:not(h2) { padding: 0 1rem; }
.card > *:last-child { padding-bottom: 1rem; }
.status-grid { display: grid; grid-template-columns: 1fr 1fr; gap: 0.5rem; padding: 1rem !important; }
.status-item { display: flex; flex-direction: column; }
.label { font-size: 0.75rem; color: #888; }
.value { font-size: 1.25rem; font-weight: bold; }
input[type="range"] { width: 100%; margin: 0.5rem 0; }
input[type="number"], input[type="text"], input[type="password"], select { width: 100%; padding: 0.5rem; border: 1px solid #0f3460; border-radius: 4px; background: #1a1a2e; color: #eee; margin-bottom: 0.5rem; }
.form-row { margin-bottom: 0.5rem; }
.form-row label { display: block; font-size: 0.875rem; margin-bottom: 0.25rem; color: #888; }
button { width: 100%; padding: 0.75rem; background: #e94560; color: #fff; border: none; border-radius: 4px; cursor: pointer; font-size: 1rem; margin-top: 0.5rem; }
button:hover { background: #ff6b6b; }
button:active { transform: scale(0.98); }
.btn-secondary { background: #0f3460; }
.btn-secondary:hover { background: #1a4a7a; }
.btn-danger { background: #dc3545; }
.btn-danger:hover { background: #c82333; }
.btn-link { display: block; text-align: center; padding: 0.75rem; background: #0f3460; color: #fff; text-decoration: none; border-radius: 4px; margin-top: 0.5rem; }
.btn-link:hover { background: #1a4a7a; }
)rawliteral";
  _server.send_P(200, "text/css", CSS);
}

void ClockWebServer::handleNotFound() {
  sendError(404, "Not found");
}

// GET /status - Current clock status from AVR
void ClockWebServer::handleGetStatus() {
  ClockStatus status = _bridge.getStatusParsed();

  StaticJsonDocument<256> doc;
  if (status.valid) {
    char timeStr[12];
    snprintf(timeStr, sizeof(timeStr), "%02d:%02d:%02d", status.hour, status.minute, status.second);
    doc["time"] = timeStr;
    doc["mode"] = status.mode;
    doc["brightness"] = status.brightness;
    doc["nightModeActive"] = status.nightModeActive;
    doc["nightStart"] = status.nightStart;
    doc["nightEnd"] = status.nightEnd;
    doc["nightDim"] = status.nightDim;
    doc["animProfile"] = status.animProfile;
    doc["connected"] = true;
  } else {
    doc["connected"] = false;
    doc["error"] = "AVR not responding";
  }

  String json;
  serializeJson(doc, json);
  sendJSON(200, json);
}

// GET /config - Current configuration
void ClockWebServer::handleGetConfig() {
  const ClockConfig& cfg = _config.getConfig();

  StaticJsonDocument<384> doc;
  doc["brightness"] = cfg.brightness;

  JsonObject wifi = doc.createNestedObject("wifi");
  wifi["ssid"] = cfg.wifiSSID;
  // Don't expose password
  wifi["configured"] = cfg.wifiPassword.length() > 0;

  JsonObject nightMode = doc.createNestedObject("nightMode");
  nightMode["startHour"] = cfg.nightStartHour;
  nightMode["endHour"] = cfg.nightEndHour;
  nightMode["dim"] = cfg.nightDim;

  doc["animationProfile"] = cfg.animationProfile;

  String json;
  serializeJson(doc, json);
  sendJSON(200, json);
}

// POST /config - Update full configuration
void ClockWebServer::handlePostConfig() {
  if (!_server.hasArg("plain")) {
    sendError(400, "Missing body");
    return;
  }

  StaticJsonDocument<384> doc;
  DeserializationError error = deserializeJson(doc, _server.arg("plain"));
  if (error) {
    sendError(400, "Invalid JSON");
    return;
  }

  // Update config from JSON
  if (doc.containsKey("brightness")) {
    uint8_t br = doc["brightness"];
    _config.setBrightness(br);
    _bridge.setBrightness(br);
  }

  if (doc.containsKey("nightMode")) {
    JsonObject nm = doc["nightMode"];
    uint8_t start = nm["startHour"] | _config.getConfig().nightStartHour;
    uint8_t end = nm["endHour"] | _config.getConfig().nightEndHour;
    uint8_t dim = nm["dim"] | _config.getConfig().nightDim;
    _config.setNightMode(start, end, dim);
    _bridge.setNightMode(start, end, dim);
  }

  if (doc.containsKey("animationProfile")) {
    String profile = doc["animationProfile"].as<String>();
    _config.setAnimationProfile(profile);
    _bridge.setAnimation(profile);
  }

  _config.save();
  sendOK("Configuration updated");
}

// POST /brightness - Set brightness
void ClockWebServer::handlePostBrightness() {
  if (!_server.hasArg("plain")) {
    sendError(400, "Missing body");
    return;
  }

  StaticJsonDocument<64> doc;
  DeserializationError error = deserializeJson(doc, _server.arg("plain"));
  if (error || !doc.containsKey("value")) {
    sendError(400, "Invalid JSON or missing 'value'");
    return;
  }

  uint8_t value = doc["value"];
  _config.setBrightness(value);
  _config.save();

  if (_bridge.setBrightness(value)) {
    sendOK("Brightness set");
  } else {
    sendError(500, "AVR communication failed");
  }
}

// POST /nightmode - Set night mode parameters
void ClockWebServer::handlePostNightMode() {
  if (!_server.hasArg("plain")) {
    sendError(400, "Missing body");
    return;
  }

  StaticJsonDocument<128> doc;
  DeserializationError error = deserializeJson(doc, _server.arg("plain"));
  if (error) {
    sendError(400, "Invalid JSON");
    return;
  }

  uint8_t start = doc["startHour"] | _config.getConfig().nightStartHour;
  uint8_t end = doc["endHour"] | _config.getConfig().nightEndHour;
  uint8_t dim = doc["dim"] | _config.getConfig().nightDim;

  // Validate hour ranges (0-23)
  if (start > 23 || end > 23) {
    sendError(400, "Hours must be 0-23");
    return;
  }

  // Note: start > end means midnight crossing (e.g., 22:00 to 06:00)
  // This is valid and handled by AVR logic

  _config.setNightMode(start, end, dim);
  _config.save();

  if (_bridge.setNightMode(start, end, dim)) {
    sendOK("Night mode set");
  } else {
    sendError(500, "AVR communication failed");
  }
}

// POST /animation - Set animation profile
void ClockWebServer::handlePostAnimation() {
  if (!_server.hasArg("plain")) {
    sendError(400, "Missing body");
    return;
  }

  StaticJsonDocument<64> doc;
  DeserializationError error = deserializeJson(doc, _server.arg("plain"));
  if (error || !doc.containsKey("mode")) {
    sendError(400, "Invalid JSON or missing 'mode'");
    return;
  }

  String mode = doc["mode"].as<String>();
  if (mode != "FULL" && mode != "MINIMAL" && mode != "STARTUP_SLOT") {
    sendError(400, "Invalid mode. Use 'FULL', 'MINIMAL', or 'STARTUP_SLOT'");
    return;
  }

  // STARTUP_SLOT is a one-time demo trigger, don't persist
  if (mode != "STARTUP_SLOT") {
    _config.setAnimationProfile(mode);
    _config.save();
  }

  if (_bridge.setAnimation(mode)) {
    if (mode == "STARTUP_SLOT") {
      sendOK("Demo animation triggered");
    } else {
      sendOK("Animation profile set");
    }
  } else {
    sendError(500, "AVR communication failed");
  }
}

// POST /wifi - Set WiFi credentials
void ClockWebServer::handlePostWiFi() {
  if (!_server.hasArg("plain")) {
    sendError(400, "Missing body");
    return;
  }

  StaticJsonDocument<192> doc;
  DeserializationError error = deserializeJson(doc, _server.arg("plain"));
  if (error) {
    sendError(400, "Invalid JSON");
    return;
  }

  String ssid = doc["ssid"] | "";
  String password = doc["password"] | "";

  if (ssid.length() == 0) {
    sendError(400, "SSID required");
    return;
  }

  if (password.length() > 0 && password.length() < 8) {
    sendError(400, "Password must be at least 8 characters");
    return;
  }

  _config.setWiFiCredentials(ssid, password);
  _config.save();

  sendOK("WiFi credentials saved. Reconnecting...");

  // Notify main loop to trigger reconnection
  notifyWiFiCredentialsChanged();
}

// GET /wifi/status - Current WiFi connection status
void ClockWebServer::handleGetWiFiStatus() {
  StaticJsonDocument<384> doc;

  // Station (client) mode status
  doc["connected"] = (WiFi.status() == WL_CONNECTED);
  if (WiFi.status() == WL_CONNECTED) {
    doc["ssid"] = WiFi.SSID();
    doc["ip"] = WiFi.localIP().toString();
    doc["rssi"] = WiFi.RSSI();
    doc["channel"] = WiFi.channel();
  }

  // Access Point status
  JsonObject ap = doc.createNestedObject("ap");
  ap["ip"] = WiFi.softAPIP().toString();
  ap["clients"] = WiFi.softAPgetStationNum();

  // Configured credentials (without password)
  const ClockConfig& cfg = _config.getConfig();
  doc["configuredSSID"] = cfg.wifiSSID;
  doc["hasCredentials"] = _config.hasWiFiCredentials();

  String json;
  serializeJson(doc, json);
  sendJSON(200, json);
}

// GET /wifi/scan - Scan for available networks
void ClockWebServer::handleGetWiFiScan() {
  int n = WiFi.scanNetworks();

  StaticJsonDocument<1024> doc;
  JsonArray networks = doc.createNestedArray("networks");

  for (int i = 0; i < n && i < 15; i++) {  // Limit to 15 networks
    JsonObject net = networks.createNestedObject();
    net["ssid"] = WiFi.SSID(i);
    net["rssi"] = WiFi.RSSI(i);
    net["channel"] = WiFi.channel(i);
    net["secure"] = (WiFi.encryptionType(i) != ENC_TYPE_NONE);
  }

  doc["count"] = n;

  String json;
  serializeJson(doc, json);
  sendJSON(200, json);

  // Clean up scan results
  WiFi.scanDelete();
}

// GET /time - Get current time from AVR
void ClockWebServer::handleGetTime() {
  String response = _bridge.getTime();
  if (response.length() > 0) {
    StaticJsonDocument<64> doc;
    doc["time"] = response;
    String json;
    serializeJson(doc, json);
    sendJSON(200, json);
  } else {
    sendError(500, "AVR not responding");
  }
}

// POST /time - Set time on AVR
void ClockWebServer::handlePostTime() {
  if (!_server.hasArg("plain")) {
    sendError(400, "Missing body");
    return;
  }

  StaticJsonDocument<128> doc;
  DeserializationError error = deserializeJson(doc, _server.arg("plain"));
  if (error) {
    sendError(400, "Invalid JSON");
    return;
  }

  int year = doc["year"] | 2024;
  int month = doc["month"] | 1;
  int day = doc["day"] | 1;
  int hour = doc["hour"] | 0;
  int minute = doc["minute"] | 0;
  int second = doc["second"] | 0;

  if (_bridge.setTime(year, month, day, hour, minute, second)) {
    sendOK("Time synchronized");
  } else {
    sendError(500, "AVR communication failed");
  }
}

// POST /reboot - Reboot ESP8266
void ClockWebServer::handlePostReboot() {
  sendOK("Rebooting...");
  delay(500);
  ESP.restart();
}

void ClockWebServer::handlePostFactoryReset() {
  sendCORSHeaders();

  Serial.println(F("[Config] Factory reset requested"));

  // Reset configuration to defaults
  _config.resetToDefaults();
  _config.save();

  // Clear any stored WiFi credentials from ESP flash
  WiFi.disconnect(true);  // true = erase stored credentials

  sendOK("Factory reset complete. Rebooting...");
  delay(500);
  ESP.restart();
}

void ClockWebServer::handleGetHealth() {
  sendCORSHeaders();

  StaticJsonDocument<384> doc;

  // Memory info
  doc["heap"]["free"] = ESP.getFreeHeap();
  doc["heap"]["fragmentation"] = ESP.getHeapFragmentation();
  doc["heap"]["maxFreeBlock"] = ESP.getMaxFreeBlockSize();

  // Flash info
  doc["flash"]["size"] = ESP.getFlashChipRealSize();
  doc["flash"]["speed"] = ESP.getFlashChipSpeed();
  doc["flash"]["freeSketch"] = ESP.getFreeSketchSpace();
  doc["flash"]["sketchSize"] = ESP.getSketchSize();

  // System info
  doc["system"]["chipId"] = String(ESP.getChipId(), HEX);
  doc["system"]["cpuFreq"] = ESP.getCpuFreqMHz();
  doc["system"]["resetReason"] = ESP.getResetReason();
  doc["system"]["uptime"] = millis() / 1000;

  // WiFi info
  doc["wifi"]["connected"] = (WiFi.status() == WL_CONNECTED);
  doc["wifi"]["rssi"] = WiFi.RSSI();
  doc["wifi"]["ssid"] = WiFi.SSID();
  doc["wifi"]["ip"] = WiFi.localIP().toString();
  doc["wifi"]["apClients"] = WiFi.softAPgetStationNum();

  // Firmware info
  doc["firmware"]["version"] = OTAManager::getFirmwareVersion();
  doc["firmware"]["buildDate"] = OTAManager::getBuildDate();

  String json;
  serializeJson(doc, json);
  sendJSON(200, json);
}

void ClockWebServer::handleGetSync() {
  sendCORSHeaders();

  // Get current time from NTP if WiFi connected
  if (WiFi.status() != WL_CONNECTED) {
    sendError(503, "Not connected to WiFi");
    return;
  }

  // Configure NTP
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");

  // Wait for NTP sync (up to 10 seconds)
  Serial.println(F("[NTP] Waiting for time sync..."));
  time_t now = 0;
  int retries = 0;
  while (now < 1000000000 && retries < 20) {
    delay(500);
    time(&now);
    retries++;
  }

  if (now < 1000000000) {
    sendError(504, "NTP sync timeout");
    return;
  }

  // Convert to local time
  struct tm timeinfo;
  gmtime_r(&now, &timeinfo);

  // Send time to AVR
  char cmd[64];
  snprintf(cmd, sizeof(cmd), "SET_TIME %d %d %d %d %d %d",
           timeinfo.tm_year + 1900,
           timeinfo.tm_mon + 1,
           timeinfo.tm_mday,
           timeinfo.tm_hour,
           timeinfo.tm_min,
           timeinfo.tm_sec);

  String response = _bridge.sendCommand(cmd);

  StaticJsonDocument<256> doc;
  doc["synced"] = true;
  doc["time"]["year"] = timeinfo.tm_year + 1900;
  doc["time"]["month"] = timeinfo.tm_mon + 1;
  doc["time"]["day"] = timeinfo.tm_mday;
  doc["time"]["hour"] = timeinfo.tm_hour;
  doc["time"]["minute"] = timeinfo.tm_min;
  doc["time"]["second"] = timeinfo.tm_sec;
  doc["avrResponse"] = response;

  String json;
  serializeJson(doc, json);
  sendJSON(200, json);
}

// Setup page HTML for WiFi configuration
static const char SETUP_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Rothko Clock Setup</title>
  <link rel="stylesheet" href="/styles.css">
</head>
<body>
  <div class="container">
    <h1>WiFi Setup</h1>
    <div id="status-card" class="card">
      <h2>Connection Status</h2>
      <div class="status-grid">
        <div class="status-item">
          <span class="label">WiFi</span>
          <span id="wifi-status" class="value">--</span>
        </div>
        <div class="status-item">
          <span class="label">IP Address</span>
          <span id="ip-addr" class="value">--</span>
        </div>
        <div class="status-item">
          <span class="label">Signal</span>
          <span id="rssi" class="value">--</span>
        </div>
        <div class="status-item">
          <span class="label">AP Clients</span>
          <span id="ap-clients" class="value">--</span>
        </div>
      </div>
      <div class="connection-status" id="conn-indicator">
        <div class="dot"></div>
        <span class="text" id="conn-text">Checking...</span>
      </div>
    </div>
    <div class="card">
      <h2>Select Network</h2>
      <div class="form-row">
        <label>Available Networks</label>
        <select id="network-list" onchange="selectNetwork()">
          <option value="">Scanning...</option>
        </select>
        <button onclick="scanNetworks()" class="btn-secondary">Scan</button>
      </div>
      <div class="form-row">
        <label>SSID</label>
        <input type="text" id="wifi-ssid" maxlength="32" placeholder="Network name">
      </div>
      <div class="form-row">
        <label>Password</label>
        <input type="password" id="wifi-password" maxlength="64" placeholder="Network password">
      </div>
      <button onclick="connectWiFi()">Connect</button>
    </div>
    <div class="card">
      <h2>Actions</h2>
      <button onclick="location.href='/'" class="btn-secondary">Main Dashboard</button>
      <button onclick="rebootDevice()" class="btn-secondary">Reboot Device</button>
    </div>
  </div>
  <script>
    function api(method, path, body) {
      const opts = { method, headers: { 'Content-Type': 'application/json' } };
      if (body) opts.body = JSON.stringify(body);
      return fetch(path, opts).then(r => r.json());
    }
    function refreshStatus() {
      api('GET', '/wifi/status').then(d => {
        document.getElementById('wifi-status').textContent = d.connected ? d.ssid : 'Not connected';
        document.getElementById('ip-addr').textContent = d.connected ? d.ip : d.ap.ip + ' (AP)';
        document.getElementById('rssi').textContent = d.connected ? d.rssi + ' dBm' : '--';
        document.getElementById('ap-clients').textContent = d.ap.clients;
        const ind = document.getElementById('conn-indicator');
        const txt = document.getElementById('conn-text');
        if (d.connected) {
          ind.classList.add('connected');
          txt.textContent = 'Connected to ' + d.ssid;
        } else {
          ind.classList.remove('connected');
          txt.textContent = d.hasCredentials ? 'Connecting to ' + d.configuredSSID + '...' : 'No WiFi configured';
        }
        if (d.configuredSSID && !document.getElementById('wifi-ssid').value) {
          document.getElementById('wifi-ssid').value = d.configuredSSID;
        }
      }).catch(e => console.error('Status error:', e));
    }
    function clearSelect(sel) {
      while (sel.firstChild) sel.removeChild(sel.firstChild);
    }
    function addOption(sel, value, text) {
      const opt = document.createElement('option');
      opt.value = value;
      opt.textContent = text;
      sel.appendChild(opt);
    }
    function scanNetworks() {
      const sel = document.getElementById('network-list');
      clearSelect(sel);
      addOption(sel, '', 'Scanning...');
      sel.disabled = true;
      api('GET', '/wifi/scan').then(d => {
        clearSelect(sel);
        addOption(sel, '', '-- Select Network --');
        d.networks.forEach(n => {
          const lock = n.secure ? '[S]' : '[O]';
          const signal = n.rssi > -50 ? '****' : n.rssi > -70 ? '*** ' : n.rssi > -80 ? '**  ' : '*   ';
          const label = lock + ' ' + n.ssid + ' ' + signal + ' ch' + n.channel;
          addOption(sel, n.ssid, label);
        });
        sel.disabled = false;
      }).catch(e => {
        clearSelect(sel);
        addOption(sel, '', 'Scan failed');
        sel.disabled = false;
      });
    }
    function selectNetwork() {
      const sel = document.getElementById('network-list');
      if (sel.value) {
        document.getElementById('wifi-ssid').value = sel.value;
        document.getElementById('wifi-password').focus();
      }
    }
    function connectWiFi() {
      const ssid = document.getElementById('wifi-ssid').value.trim();
      const password = document.getElementById('wifi-password').value;
      if (!ssid) { alert('Please enter an SSID'); return; }
      if (password && password.length < 8) { alert('Password must be at least 8 characters'); return; }
      api('POST', '/wifi', { ssid, password }).then(d => {
        alert('WiFi settings saved. Device will attempt to connect.');
        setTimeout(refreshStatus, 3000);
      }).catch(e => alert('Failed to save: ' + e));
    }
    function rebootDevice() {
      if (confirm('Reboot the device?')) {
        api('POST', '/reboot').then(() => {
          alert('Device is rebooting...');
        });
      }
    }
    refreshStatus();
    scanNetworks();
    setInterval(refreshStatus, 5000);
  </script>
</body>
</html>
)rawliteral";

// GET /setup - WiFi setup page
void ClockWebServer::handleSetup() {
  _server.send_P(200, "text/html", SETUP_HTML);
}

// Captive portal redirect - redirect to setup page
void ClockWebServer::handleCaptivePortal() {
  _server.sendHeader("Location", "/setup", true);
  _server.send(302, "text/plain", "Redirecting to setup...");
}

// Update page HTML
static const char UPDATE_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Firmware Update</title>
  <link rel="stylesheet" href="/styles.css">
  <style>
    .progress-container { background: #0f3460; border-radius: 8px; height: 24px; margin: 1rem 0; overflow: hidden; }
    .progress-bar { background: linear-gradient(135deg, #e94560 0%, #ff6b6b 100%); height: 100%; width: 0%; transition: width 0.3s; display: flex; align-items: center; justify-content: center; color: white; font-weight: bold; }
    .version-info { font-size: 0.875rem; color: #888; margin-top: 0.5rem; }
    .file-input { display: none; }
    .file-label { display: block; padding: 1rem; border: 2px dashed #0f3460; border-radius: 8px; text-align: center; cursor: pointer; margin-bottom: 1rem; transition: border-color 0.2s; }
    .file-label:hover { border-color: #e94560; }
    .file-label.selected { border-color: #4ecca3; background: rgba(78, 204, 163, 0.1); }
    .status-message { padding: 0.75rem; border-radius: 6px; margin-top: 1rem; display: none; }
    .status-message.success { display: block; background: rgba(78, 204, 163, 0.2); border: 1px solid #4ecca3; }
    .status-message.error { display: block; background: rgba(255, 107, 107, 0.2); border: 1px solid #ff6b6b; }
  </style>
</head>
<body>
  <div class="container">
    <h1>Firmware Update</h1>
    <div class="card">
      <h2>Current Version</h2>
      <div class="status-grid">
        <div class="status-item">
          <span class="label">Version</span>
          <span id="version" class="value">--</span>
        </div>
        <div class="status-item">
          <span class="label">Build Date</span>
          <span id="build-date" class="value">--</span>
        </div>
      </div>
    </div>
    <div class="card">
      <h2>Upload Firmware</h2>
      <form id="upload-form" enctype="multipart/form-data">
        <label class="file-label" id="file-label">
          <input type="file" name="firmware" id="firmware" class="file-input" accept=".bin">
          <span id="file-text">Click to select firmware file (.bin)</span>
        </label>
        <div class="progress-container">
          <div class="progress-bar" id="progress-bar">0%</div>
        </div>
        <button type="submit" id="upload-btn">Upload Firmware</button>
      </form>
      <div id="status-msg" class="status-message"></div>
      <p class="version-info">Select a .bin firmware file to upload. The device will reboot automatically after a successful update.</p>
    </div>
    <div class="card">
      <h2>Navigation</h2>
      <button onclick="location.href='/'" class="btn-secondary">Main Dashboard</button>
      <button onclick="location.href='/setup'" class="btn-secondary">WiFi Setup</button>
    </div>
  </div>
  <script>
    function loadVersion() {
      fetch('/update/status').then(r => r.json()).then(d => {
        document.getElementById('version').textContent = d.version || '--';
        document.getElementById('build-date').textContent = d.buildDate || '--';
      }).catch(e => console.error('Version error:', e));
    }
    document.getElementById('firmware').addEventListener('change', function(e) {
      const label = document.getElementById('file-label');
      const text = document.getElementById('file-text');
      if (this.files.length > 0) {
        const file = this.files[0];
        text.textContent = file.name + ' (' + Math.round(file.size / 1024) + ' KB)';
        label.classList.add('selected');
      } else {
        text.textContent = 'Click to select firmware file (.bin)';
        label.classList.remove('selected');
      }
    });
    document.getElementById('upload-form').addEventListener('submit', function(e) {
      e.preventDefault();
      const fileInput = document.getElementById('firmware');
      if (!fileInput.files.length) {
        alert('Please select a firmware file');
        return;
      }
      const file = fileInput.files[0];
      if (!file.name.endsWith('.bin')) {
        alert('Please select a .bin firmware file');
        return;
      }
      const formData = new FormData();
      formData.append('firmware', file);
      const progressBar = document.getElementById('progress-bar');
      const statusMsg = document.getElementById('status-msg');
      const uploadBtn = document.getElementById('upload-btn');
      uploadBtn.disabled = true;
      uploadBtn.textContent = 'Uploading...';
      statusMsg.className = 'status-message';
      statusMsg.style.display = 'none';
      const xhr = new XMLHttpRequest();
      xhr.upload.addEventListener('progress', function(e) {
        if (e.lengthComputable) {
          const pct = Math.round((e.loaded / e.total) * 100);
          progressBar.style.width = pct + '%';
          progressBar.textContent = pct + '%';
        }
      });
      xhr.addEventListener('load', function() {
        uploadBtn.disabled = false;
        uploadBtn.textContent = 'Upload Firmware';
        if (xhr.status === 200) {
          statusMsg.className = 'status-message success';
          statusMsg.textContent = 'Firmware uploaded successfully! Device is rebooting...';
          setTimeout(function() { location.reload(); }, 10000);
        } else {
          statusMsg.className = 'status-message error';
          try {
            const resp = JSON.parse(xhr.responseText);
            statusMsg.textContent = 'Upload failed: ' + (resp.error || 'Unknown error');
          } catch(e) {
            statusMsg.textContent = 'Upload failed: ' + xhr.statusText;
          }
        }
      });
      xhr.addEventListener('error', function() {
        uploadBtn.disabled = false;
        uploadBtn.textContent = 'Upload Firmware';
        statusMsg.className = 'status-message error';
        statusMsg.textContent = 'Upload failed: Network error';
      });
      xhr.open('POST', '/update');
      xhr.send(formData);
    });
    loadVersion();
  </script>
</body>
</html>
)rawliteral";

// GET /update - Firmware update page
void ClockWebServer::handleUpdate() {
  _server.send_P(200, "text/html", UPDATE_HTML);
}

// POST /update - Handle firmware upload response
void ClockWebServer::handleUpdateUpload() {
  OTAState state = otaManager.getState();

  if (state == ROTHKO_OTA_SUCCESS) {
    sendOK("Firmware uploaded successfully. Rebooting...");
    delay(500);
    ESP.restart();
  } else if (state == ROTHKO_OTA_ERROR) {
    sendError(500, otaManager.getErrorString());
  } else {
    sendError(500, "Update incomplete");
  }
}

// GET /update/status - OTA update status
void ClockWebServer::handleUpdateStatus() {
  StaticJsonDocument<256> doc;

  doc["version"] = OTAManager::getFirmwareVersion();
  doc["buildDate"] = OTAManager::getBuildDate();
  doc["state"] = (int)otaManager.getState();
  doc["progress"] = otaManager.getProgress();

  if (otaManager.getState() == ROTHKO_OTA_ERROR) {
    doc["error"] = otaManager.getErrorString();
  }

  // Free space info
  doc["freeSpace"] = ESP.getFreeSketchSpace();
  doc["sketchSize"] = ESP.getSketchSize();
  doc["freeHeap"] = ESP.getFreeHeap();

  String json;
  serializeJson(doc, json);
  sendJSON(200, json);
}

// ============================================================
// Animation Endpoints (002-expanded-animations: T012-T014)
// ============================================================

// Profile name lookup
static const char* profileNames[] = {"FULL", "MINIMAL", "SUBTLE", "DRAMATIC", "SILENT", "GLOBAL"};

static const char* getProfileName(uint8_t index) {
  if (index < 6) return profileNames[index];
  return "UNKNOWN";
}

// GET /animation/profile - Current animation profile and settings
void ClockWebServer::handleGetAnimationProfile() {
  const ClockConfig& cfg = _config.getConfig();

  StaticJsonDocument<384> doc;
  doc["globalProfile"] = cfg.animationProfile;
  doc["speed"] = cfg.animationSpeed;
  doc["crossfadeEnabled"] = cfg.crossfadeEnabled;

  JsonArray tubes = doc.createNestedArray("tubeProfiles");
  for (uint8_t i = 0; i < 6; i++) {
    tubes.add(cfg.tubeProfiles[i]);
  }

  String json;
  serializeJson(doc, json);
  sendJSON(200, json);
}

// POST /animation/profile - Set animation profile
void ClockWebServer::handlePostAnimationProfile() {
  if (!_server.hasArg("plain")) {
    sendError(400, "Missing body");
    return;
  }

  StaticJsonDocument<128> doc;
  DeserializationError error = deserializeJson(doc, _server.arg("plain"));
  if (error || !doc.containsKey("profile")) {
    sendError(400, "Invalid JSON or missing 'profile'");
    return;
  }

  String profile = doc["profile"].as<String>();
  profile.toUpperCase();

  // Validate profile name (GLOBAL not allowed for global setting)
  if (profile != "FULL" && profile != "MINIMAL" && profile != "SUBTLE" &&
      profile != "DRAMATIC" && profile != "SILENT") {
    sendError(400, "Invalid profile. Use: FULL, MINIMAL, SUBTLE, DRAMATIC, SILENT");
    return;
  }

  _config.setAnimationProfile(profile);
  _config.save();

  if (_bridge.setAnimationProfile(profile)) {
    sendOK("Animation profile set to " + profile);
  } else {
    sendError(500, "AVR communication failed");
  }
}

// GET /animation/status - Full animation status from AVR
void ClockWebServer::handleGetAnimationStatus() {
  AnimationStatus status = _bridge.getAnimationStatusParsed();

  StaticJsonDocument<512> doc;
  if (status.valid) {
    doc["globalProfile"] = getProfileName(status.globalProfile);
    doc["globalProfileIndex"] = status.globalProfile;
    doc["speed"] = status.speed;
    doc["crossfadeEnabled"] = status.crossfadeEnabled;
    doc["antiPoisonEnabled"] = status.antiPoisonEnabled;
    doc["antiPoisonInterval"] = status.antiPoisonInterval;
    doc["antiPoisonRunning"] = status.antiPoisonRunning;

    JsonArray tubes = doc.createNestedArray("tubeProfiles");
    for (uint8_t i = 0; i < 6; i++) {
      JsonObject tube = tubes.createNestedObject();
      tube["index"] = i;
      tube["profileIndex"] = status.tubeProfiles[i];
      tube["profile"] = getProfileName(status.tubeProfiles[i]);
    }

    doc["connected"] = true;
  } else {
    doc["connected"] = false;
    doc["error"] = "AVR not responding";
  }

  String json;
  serializeJson(doc, json);
  sendJSON(200, json);
}

// POST /animation/speed - Set animation speed
void ClockWebServer::handlePostAnimationSpeed() {
  if (!_server.hasArg("plain")) {
    sendError(400, "Missing body");
    return;
  }

  StaticJsonDocument<64> doc;
  DeserializationError error = deserializeJson(doc, _server.arg("plain"));
  if (error || !doc.containsKey("speed")) {
    sendError(400, "Invalid JSON or missing 'speed'");
    return;
  }

  int speed = doc["speed"];
  if (speed < 50 || speed > 200) {
    sendError(400, "Speed must be 50-200 (percentage)");
    return;
  }

  _config.setAnimationSpeed((uint8_t)speed);
  _config.save();

  if (_bridge.setAnimationSpeed((uint8_t)speed)) {
    sendOK("Animation speed set to " + String(speed) + "%");
  } else {
    sendError(500, "AVR communication failed");
  }
}

// POST /animation/crossfade - Enable/disable crossfade
void ClockWebServer::handlePostAnimationCrossfade() {
  if (!_server.hasArg("plain")) {
    sendError(400, "Missing body");
    return;
  }

  StaticJsonDocument<64> doc;
  DeserializationError error = deserializeJson(doc, _server.arg("plain"));
  if (error || !doc.containsKey("enabled")) {
    sendError(400, "Invalid JSON or missing 'enabled'");
    return;
  }

  bool enabled = doc["enabled"];
  _config.setCrossfadeEnabled(enabled);
  _config.save();

  if (_bridge.setCrossfade(enabled)) {
    sendOK(enabled ? "Crossfade enabled" : "Crossfade disabled");
  } else {
    sendError(500, "AVR communication failed");
  }
}

// GET /antipoison - Anti-poisoning configuration
void ClockWebServer::handleGetAntiPoison() {
  const ClockConfig& cfg = _config.getConfig();

  StaticJsonDocument<128> doc;
  doc["enabled"] = cfg.antiPoisonEnabled;
  doc["intervalMinutes"] = cfg.antiPoisonIntervalMin;

  String json;
  serializeJson(doc, json);
  sendJSON(200, json);
}

// POST /antipoison - Configure anti-poisoning
void ClockWebServer::handlePostAntiPoison() {
  if (!_server.hasArg("plain")) {
    sendError(400, "Missing body");
    return;
  }

  StaticJsonDocument<128> doc;
  DeserializationError error = deserializeJson(doc, _server.arg("plain"));
  if (error) {
    sendError(400, "Invalid JSON");
    return;
  }

  const ClockConfig& cfg = _config.getConfig();
  bool enabled = doc["enabled"] | cfg.antiPoisonEnabled;
  uint16_t interval = doc["intervalMinutes"] | cfg.antiPoisonIntervalMin;

  if (interval < 15 || interval > 1440) {
    sendError(400, "Interval must be 15-1440 minutes");
    return;
  }

  _config.setAntiPoison(enabled, interval);
  _config.save();

  if (_bridge.setAntiPoison(enabled, interval)) {
    sendOK("Anti-poisoning configured");
  } else {
    sendError(500, "AVR communication failed");
  }
}

// POST /antipoison/trigger - Manually trigger anti-poisoning
void ClockWebServer::handlePostAntiPoisonTrigger() {
  if (_bridge.triggerAntiPoison()) {
    sendOK("Anti-poisoning routine triggered");
  } else {
    // Could be already running or AVR not responding
    sendError(409, "Anti-poisoning already running or AVR error");
  }
}

// GET /animation/tube/{index} - Get tube profile (handled via query param)
void ClockWebServer::handleGetTubeProfile() {
  // This would require path parameter parsing - for simplicity, use query param
  if (!_server.hasArg("tube")) {
    sendError(400, "Missing 'tube' query parameter");
    return;
  }

  int tubeIndex = _server.arg("tube").toInt();
  if (tubeIndex < 0 || tubeIndex > 5) {
    sendError(400, "Tube index must be 0-5");
    return;
  }

  const ClockConfig& cfg = _config.getConfig();

  StaticJsonDocument<64> doc;
  doc["tube"] = tubeIndex;
  doc["profile"] = cfg.tubeProfiles[tubeIndex];

  String json;
  serializeJson(doc, json);
  sendJSON(200, json);
}

// POST /animation/tube - Set tube profile
void ClockWebServer::handlePostTubeProfile() {
  if (!_server.hasArg("plain")) {
    sendError(400, "Missing body");
    return;
  }

  StaticJsonDocument<128> doc;
  DeserializationError error = deserializeJson(doc, _server.arg("plain"));
  if (error || !doc.containsKey("tube") || !doc.containsKey("profile")) {
    sendError(400, "Invalid JSON or missing 'tube'/'profile'");
    return;
  }

  int tubeIndex = doc["tube"];
  if (tubeIndex < 0 || tubeIndex > 5) {
    sendError(400, "Tube index must be 0-5");
    return;
  }

  String profile = doc["profile"].as<String>();
  profile.toUpperCase();

  // Validate profile name (GLOBAL is allowed for per-tube)
  if (profile != "FULL" && profile != "MINIMAL" && profile != "SUBTLE" &&
      profile != "DRAMATIC" && profile != "SILENT" && profile != "GLOBAL") {
    sendError(400, "Invalid profile");
    return;
  }

  _config.setTubeProfile((uint8_t)tubeIndex, profile);
  _config.save();

  if (_bridge.setTubeProfile((uint8_t)tubeIndex, profile)) {
    sendOK("Tube " + String(tubeIndex) + " profile set to " + profile);
  } else {
    sendError(500, "AVR communication failed");
  }
}
