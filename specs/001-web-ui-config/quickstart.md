# Quickstart: Web UI + Configuration Layer

**Feature**: 001-web-ui-config
**Date**: 2026-01-07

## Prerequisites

- PlatformIO CLI or VS Code with PlatformIO extension
- USB cable for ESP8266 flashing
- Mega+WiFi R3 board with DIP switches accessible
- Working AVR firmware (responds to `PING` → `PONG`)

## Development Setup

### 1. Clone and Configure

```bash
# Navigate to project
cd rothko-clock

# Create ESP8266 firmware directory structure
mkdir -p esp8266/src esp8266/data tests/esp8266/curl tests/integration
```

### 2. PlatformIO Configuration

Create `esp8266/platformio.ini`:

```ini
[env:esp8266]
platform = espressif8266
board = esp12e
framework = arduino
monitor_speed = 115200
upload_speed = 921600

lib_deps =
    bblanchon/ArduinoJson@^6.21.0

board_build.filesystem = littlefs
```

### 3. Set DIP Switches for ESP8266 Flash Mode

| Switch | Position | Purpose |
|--------|----------|---------|
| 1-4 | OFF | Disconnect Mega UART |
| 5-7 | ON | Connect ESP to USB, enable flash mode |

### 4. Build and Upload

```bash
cd esp8266

# Build firmware
pio run

# Upload to ESP8266
pio run --target upload

# Upload LittleFS data (config template)
pio run --target uploadfs

# Open serial monitor
pio device monitor
```

### 5. Return DIP Switches to Normal Mode

| Switch | Position | Purpose |
|--------|----------|---------|
| 1-2 | ON | Mega ↔ ESP UART |
| 3-7 | OFF | Normal operation |

## Testing

### Standalone ESP Testing (No AVR)

Test HTTP endpoints without AVR connection:

```bash
# Find ESP IP (check serial output or router DHCP list)
ESP_IP="192.168.1.xxx"

# Test root page
curl http://$ESP_IP/

# Test status (will timeout without AVR)
curl http://$ESP_IP/status

# Test brightness
curl -X POST -H "Content-Type: application/json" \
  -d '{"value": 180}' http://$ESP_IP/brightness

# Test night mode
curl -X POST -H "Content-Type: application/json" \
  -d '{"startHour": 22, "endHour": 6, "dim": 128}' \
  http://$ESP_IP/nightmode

# Test animation
curl -X POST -H "Content-Type: application/json" \
  -d '{"mode": "FULL"}' http://$ESP_IP/animation

# Test WiFi scan
curl http://$ESP_IP/wifi/scan

# Get full config
curl http://$ESP_IP/config
```

### Integration Testing (With AVR)

```bash
# Run integration test suite
./tests/integration/test_avr_esp.sh

# Manual verification
# 1. Open browser to http://$ESP_IP/
# 2. Move brightness slider - tubes should change
# 3. Set night mode - verify timing
# 4. Change animation profile - trigger demo
```

### WiFi Setup Testing

```bash
# Connect to AP (no credentials saved)
# SSID: RothkoClock-XXXX (last 4 hex of MAC)
# No password

# In browser, navigate to http://192.168.4.1/setup
# Enter home WiFi credentials
# Clock should connect and AP may disappear (or remain in AP+STA mode)
```

## Directory Structure After Setup

```
rothko-clock/
├── esp8266/
│   ├── src/
│   │   ├── main.cpp
│   │   ├── WebServer.cpp
│   │   ├── WebServer.h
│   │   ├── ConfigManager.cpp
│   │   ├── ConfigManager.h
│   │   ├── SerialBridge.cpp
│   │   ├── SerialBridge.h
│   │   ├── OTAManager.cpp
│   │   ├── OTAManager.h
│   │   └── html/
│   │       ├── index.html
│   │       ├── setup.html
│   │       └── styles.css
│   ├── data/
│   │   └── config.json
│   ├── platformio.ini
│   └── README.md
├── tests/
│   ├── esp8266/
│   │   └── curl/
│   │       ├── test_brightness.sh
│   │       ├── test_nightmode.sh
│   │       └── test_animation.sh
│   └── integration/
│       └── test_avr_esp.sh
└── specs/
    └── 001-web-ui-config/
        ├── spec.md
        ├── plan.md
        ├── research.md
        ├── data-model.md
        ├── quickstart.md (this file)
        └── contracts/
            ├── http-api.yaml
            └── serial-protocol.md
```

## Common Issues

| Symptom | Cause | Solution |
|---------|-------|----------|
| Upload fails | Wrong DIP settings | Set 1-4 OFF, 5-7 ON |
| No serial output | Wrong monitor speed | Use 115200 baud |
| WiFi not connecting | Wrong credentials | Factory reset, re-enter |
| AVR not responding | DIP in wrong mode | Set 1-2 ON, 3-7 OFF |
| Web page not loading | Wrong IP | Check serial for "Connected to" message |
| OTA fails | Partition too small | Ensure 1MB+ OTA partition |

## Next Steps

After quickstart verification:

1. Run `/speckit.tasks` to generate implementation tasks
2. Implement components in order: ConfigManager → SerialBridge → WebServer → OTAManager
3. Test each component independently before integration
4. Run full integration test suite before merge
