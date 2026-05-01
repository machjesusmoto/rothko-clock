# Research: Web UI + Configuration Layer

**Feature**: 001-web-ui-config
**Date**: 2026-01-07
**Purpose**: Resolve technical decisions and document best practices for ESP8266 web configuration implementation

## 1. ESP8266 Web Server Framework

### Decision: ESP8266WebServer (built-in)

**Rationale**: Native Arduino core library with minimal overhead, well-documented, handles both AP and STA modes seamlessly.

**Alternatives Considered**:
| Option | Pros | Cons | Verdict |
|--------|------|------|---------|
| ESP8266WebServer | Built-in, low memory, simple API | Synchronous handlers | ✅ Selected |
| ESPAsyncWebServer | Async, handles many clients | +30KB flash, complexity | Rejected (overkill for single-user) |
| Mongoose | Feature-rich, TLS | Heavy, commercial licensing | Rejected |

**Best Practices**:
- Use `server.on()` with lambda handlers for clean code
- Return early with `server.send()` to free resources
- Set `Connection: close` header to prevent socket exhaustion
- Monitor free heap with `ESP.getFreeHeap()` during development

## 2. Filesystem: LittleFS vs SPIFFS

### Decision: LittleFS (Arduino ESP8266 3.x default)

**Rationale**: LittleFS is the successor to SPIFFS with better wear leveling, directory support, and reliability. SPIFFS is deprecated in ESP8266 Arduino Core 3.x.

**Alternatives Considered**:
| Option | Pros | Cons | Verdict |
|--------|------|------|---------|
| LittleFS | Wear leveling, directories, faster | Slightly larger overhead | ✅ Selected |
| SPIFFS | Legacy compatibility | Deprecated, no directories | Rejected |
| EEPROM | Simple key-value | Limited size (4KB), wear issues | Rejected |

**Best Practices**:
- Call `LittleFS.begin()` in setup with format-on-fail: `LittleFS.begin(true)`
- Use `/config.json` as single config file (simpler than multiple files)
- Write atomically: write to temp file, then rename
- Check `LittleFS.info()` for space before writes

## 3. JSON Parsing: ArduinoJson

### Decision: ArduinoJson 6.x with StaticJsonDocument

**Rationale**: Industry standard for embedded JSON. StaticJsonDocument uses stack memory, avoiding heap fragmentation on ESP8266.

**Configuration**:
```cpp
// Config file ~200 bytes, use 512 for safety margin
StaticJsonDocument<512> doc;
```

**Best Practices**:
- Use `StaticJsonDocument` for predictable memory usage
- Use `deserializeJson()` error checking: `if (error) { ... }`
- Use `serializeJsonPretty()` for human-readable config files
- Define defaults in code, merge with loaded config

## 4. WiFi AP+STA Mode

### Decision: Simultaneous AP+STA with fallback

**Rationale**: FR-012 requires reconfiguration while connected. ESP8266 supports simultaneous AP+STA mode natively.

**Implementation Pattern**:
```cpp
WiFi.mode(WIFI_AP_STA);           // Enable both modes
WiFi.softAP("RothkoClock-XXXX");  // Always available for setup
WiFi.begin(ssid, password);       // Connect to home network
```

**Alternatives Considered**:
| Option | Pros | Cons | Verdict |
|--------|------|------|---------|
| AP+STA simultaneous | Always accessible | Slight power increase | ✅ Selected |
| AP-only until configured | Simple | Requires physical reset to reconfigure | Rejected |
| STA-only after setup | Lower power | Loses access if credentials invalid | Rejected |

**Best Practices**:
- Generate unique AP name: `RothkoClock-` + last 4 hex of MAC
- Use WiFiManager-style captive portal for setup UX
- Implement WiFi event handlers for reconnection logic
- Store credentials in config.json, not EEPROM

## 5. Web UI Approach

### Decision: Embedded HTML with minimal JavaScript

**Rationale**: Single-binary deployment, no CORS issues, works offline after page load. Mobile-first CSS with vanilla JavaScript for slider/controls.

**Alternatives Considered**:
| Option | Pros | Cons | Verdict |
|--------|------|------|---------|
| Embedded HTML/CSS/JS | Single binary, fast | Larger firmware | ✅ Selected |
| SPIFFS-served files | Easy to update UI | Two-step deployment | Rejected |
| React/Vue SPA | Rich UI | Build complexity, size | Rejected |

**Implementation Pattern**:
- Use PROGMEM for HTML strings to save RAM
- Gzip compress HTML in build process
- Use `server.sendHeader("Content-Encoding", "gzip")`
- Mobile-first CSS with touch-friendly controls (48px min targets)

**UI Components**:
- Brightness: HTML5 `<input type="range">` with real-time preview
- Night mode: Time pickers + percentage slider
- Animation: Radio buttons for Full/Minimal + Demo button
- WiFi: Network scan dropdown + password field

## 6. OTA Updates

### Decision: ArduinoOTA + HTTP upload fallback

**Rationale**: ArduinoOTA provides IDE integration for development. HTTP upload via web UI for end-user firmware updates (FR-014).

**Implementation Pattern**:
```cpp
// Development OTA (IDE upload)
ArduinoOTA.setHostname("rothko-clock");
ArduinoOTA.begin();

// Web-based OTA (user upload)
server.on("/update", HTTP_POST, handleUpdateComplete, handleUpdateUpload);
```

**Security Considerations**:
- Validate firmware magic bytes before flashing
- Display progress and "do not power off" warning
- Boot into previous firmware on update failure (ESP8266 dual-partition)
- Consider MD5 checksum validation

**Best Practices**:
- Reserve ~1MB for OTA partition
- Use `Update.hasError()` to detect failures
- Implement upload progress via chunked transfer
- Reboot with `ESP.restart()` after successful update

## 7. Serial Communication with AVR

### Decision: Non-blocking line-based protocol

**Rationale**: Matches existing nixie-clock.spec.yaml protocol. Non-blocking reads prevent web server hangs.

**Implementation Pattern**:
```cpp
// Non-blocking serial read
String readSerialLine(unsigned long timeout) {
  unsigned long start = millis();
  String line = "";
  while (millis() - start < timeout) {
    if (Serial.available()) {
      char c = Serial.read();
      if (c == '\n') return line;
      line += c;
    }
    yield();  // Allow WiFi stack to run
  }
  return "";  // Timeout
}
```

**Best Practices**:
- Use `yield()` in loops to prevent WDT reset
- Timeout serial reads (500ms reasonable for AVR responses)
- Buffer incoming serial data in main loop
- Parse STATUS response into struct for easy access

## 8. Memory Management

### Decision: Static allocation where possible

**Rationale**: ESP8266 has 80KB RAM with ~40KB usable. Heap fragmentation causes crashes. Static buffers prevent issues.

**Memory Budget**:
| Component | Estimated Usage |
|-----------|-----------------|
| WiFi stack | ~20KB |
| Web server | ~5KB |
| JSON parsing | ~1KB (static) |
| HTML buffers | ~10KB (PROGMEM) |
| Serial buffer | ~256B |
| **Free heap target** | **>15KB** |

**Best Practices**:
- Use `PROGMEM` for constant strings
- Use `F()` macro for Serial.print strings
- Monitor heap: `Serial.println(ESP.getFreeHeap());`
- Avoid String concatenation in loops

## Summary of Decisions

| Topic | Decision | Key Rationale |
|-------|----------|---------------|
| Web Server | ESP8266WebServer | Built-in, low overhead |
| Filesystem | LittleFS | Modern, wear-leveling |
| JSON | ArduinoJson 6.x | Industry standard, static allocation |
| WiFi Mode | AP+STA simultaneous | Always accessible |
| Web UI | Embedded PROGMEM HTML | Single binary, no CORS |
| OTA | ArduinoOTA + HTTP upload | Dev + user workflows |
| Serial | Non-blocking with yield() | Prevent WDT resets |
| Memory | Static allocation | Prevent fragmentation |

## References

- [ESP8266 Arduino Core Documentation](https://arduino-esp8266.readthedocs.io/)
- [ArduinoJson Documentation](https://arduinojson.org/)
- [ESP8266WebServer Examples](https://github.com/esp8266/Arduino/tree/master/libraries/ESP8266WebServer)
- [LittleFS Migration Guide](https://arduino-esp8266.readthedocs.io/en/latest/filesystem.html)
