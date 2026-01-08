# Rothko Clock ESP8266 Firmware

WiFi and web interface component for the Rothko Nixie Clock.

## Overview

The ESP8266 module provides:
- Web-based configuration interface
- WiFi connectivity (AP + STA dual mode)
- NTP time synchronization
- OTA firmware updates
- Serial bridge to AVR controller

## Building

```bash
# Install PlatformIO
pip install platformio

# Build firmware
cd esp8266
pio run

# Upload via USB
pio run -t upload

# Upload via OTA (replace IP)
pio run -t upload --upload-port 192.168.1.xxx
```

## Configuration

### WiFi Setup

1. Connect to the `RothkoClock-XXXX` WiFi network (password: `nixieclock`)
2. Open http://192.168.4.1/setup in your browser
3. Select your WiFi network and enter the password
4. The clock will connect and be available on your network

### Web Interface

Once connected, access the web interface at the clock's IP address:

- **Main UI** (`/`): Control brightness, night mode, animations
- **Setup** (`/setup`): WiFi configuration
- **Firmware Update** (`/update`): Upload new firmware
- **Health** (`/health`): System status and diagnostics

## API Endpoints

| Endpoint | Method | Description |
|----------|--------|-------------|
| `/status` | GET | Clock status from AVR |
| `/config` | GET | Current configuration |
| `/brightness` | POST | Set brightness (0-255) |
| `/nightmode` | POST | Configure night mode |
| `/animation` | POST | Set animation profile |
| `/wifi` | POST | Configure WiFi |
| `/wifi/status` | GET | WiFi connection status |
| `/wifi/scan` | GET | Scan available networks |
| `/time` | GET/POST | Get/set time |
| `/sync` | GET | Sync time via NTP |
| `/update` | GET/POST | Firmware update page/upload |
| `/update/status` | GET | OTA status |
| `/health` | GET | System health info |
| `/reset` | POST | Factory reset |
| `/reboot` | POST | Reboot device |

See [API Reference](../docs/api-reference.md) for full documentation.

## Hardware

- **Module**: ESP-12E/F (ESP8266)
- **Flash**: 4MB
- **RAM**: 80KB
- **Serial**: 115200 baud to AVR

### Pin Connections

| ESP8266 | AVR | Function |
|---------|-----|----------|
| TX | RX | Serial data to AVR |
| RX | TX | Serial data from AVR |
| GND | GND | Ground |

## File Structure

```
esp8266/
├── src/
│   ├── main.cpp           # Main entry point
│   ├── ConfigManager.h/cpp # SPIFFS configuration storage
│   ├── SerialBridge.h/cpp  # AVR communication
│   ├── WebServer.h/cpp     # HTTP server and API
│   └── OTAManager.h/cpp    # Firmware updates
├── platformio.ini          # Build configuration
└── README.md              # This file
```

## Memory Usage

- **Flash**: ~420KB / 1MB (40%)
- **RAM**: ~32KB / 80KB (40%)
- **SPIFFS**: 1MB for configuration

## Troubleshooting

### Cannot connect to WiFi AP
- Wait 30 seconds after power-on
- Check if AP SSID is `RothkoClock-XXXX`
- Default password is `nixieclock`

### Web interface not responding
- Check http://192.168.4.1 (AP mode)
- Verify WiFi connection
- Try `/health` endpoint

### OTA upload fails
- Check available flash space at `/update/status`
- Verify firmware is valid ESP8266 binary
- Ensure stable WiFi connection

### Time not syncing
- Verify WiFi is connected to internet
- Check NTP servers are reachable
- Use `/sync` endpoint manually
