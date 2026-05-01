> **Status: completed** | Last activity: 2026-01-09

# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

**Rothko Clock** is a networked Nixie clock system using IN-17 tubes on a Rothko shield. The project follows specification-driven development using the SpecKit framework.

## System Architecture

The system consists of three tightly-coupled components communicating over specific protocols:

```
┌─────────────────┐     UART (115200 baud)     ┌─────────────────┐
│   ESP8266       │◄──────────────────────────►│   ATmega2560    │
│  (WiFi Bridge)  │                            │ (Display Engine)│
│   - NTP sync    │                            │   - Multiplex   │
│   - HTTP API    │                            │   - Animations  │
│   - Config      │                            │   - Commands    │
└─────────────────┘                            └────────┬────────┘
                                                        │ I²C
                                                        │ (pins 20/21)
                                                   ┌────▼────┐
                                                   │ DS3231  │
                                                   │   RTC   │
                                                   └─────────┘
```

### Component Responsibilities

- **ATmega2560**: Display engine handling tube multiplexing (~1.1 kHz per tube), PWM brightness (5-bit, ~156 Hz), animations (startup slot-machine, bounce, ripple, top-of-hour fade/slide), and serial command API
- **ESP8266**: Network bridge providing WiFi connectivity, NTP time sync, HTTP REST endpoints, and UART-to-HTTP translation
- **DS3231 RTC**: Battery-backed timekeeping with temperature compensation

### AVR Serial Command API

Line-based protocol over UART (115200 baud, 8N1, newline-terminated):

| Command | Description | Example |
|---------|-------------|---------|
| `SET_TIME` | Set datetime | `SET_TIME 2026 01 05 20 51 11` |
| `GET_TIME` | Get current time | Response: `TIME 20:51:16` |
| `SET_BRIGHTNESS` | Set brightness 0-255 | `SET_BRIGHTNESS 180` |
| `SET_NIGHT_MODE` | Configure night dimming | `SET_NIGHT_MODE 21 6 128` (start end dim) |
| `SET_ANIMATION` | Set animation profile | `SET_ANIMATION FULL` or `MINIMAL` or `STARTUP_SLOT` |
| `GET_STATUS` | Get full state snapshot | Response: `STATUS TIME=... MODE=... BR=... NIGHT=...` |
| `PING` | Connectivity check | Response: `PONG` |
| `ARM` / `FIRE` | Manual RTC sync to compile time | Two-step for precision |

### ESP8266 HTTP Endpoints

| Endpoint | Method | Description |
|----------|--------|-------------|
| `/status` | GET | Returns AVR GET_STATUS |
| `/sync` | GET | Forces NTP sync + SET_TIME to AVR |
| `/brightness` | POST | JSON `{"value": 0-255}` |
| `/nightmode` | POST | JSON `{"startHour": 0-23, "endHour": 0-23, "dim": 0-255}` |
| `/animation` | POST | JSON `{"mode": "FULL"|"MINIMAL"|"STARTUP_SLOT"}` |
| `/time` | GET | Returns current time as JSON |

## Hardware Notes

### Pin Mapping (Mega2560)
- **I²C for DS3231**: SDA → pin 20, SCL → pin 21 (NOT A4/A5 like UNO)
- **UART to ESP8266**: TX1/RX1 via DIP switch configuration
- **Nixie multiplexing**: Original Rothko shield pinout remapped in software

### DIP Switch Modes (Mega+WiFi R3 board)
- Flash ESP8266: 1-4 OFF, 5-7 ON
- Monitor ESP8266: 1-4 OFF, 5-6 ON, 7 OFF
- Console ↔ Mega ↔ ESP: 1-4 ON, 5-7 OFF, SW2 → RXD3/TXD3
- Mega ↔ ESP (no monitor): 1-2 ON, 3-7 OFF

### Power
- 12V external powers Nixie HV converter and logic
- USB can be connected simultaneously (backfeed protected)

## SpecKit Workflow

This project uses SpecKit slash commands for specification-driven development:

```bash
/speckit.constitution  # Establish project principles (do first)
/speckit.specify       # Create baseline specification
/speckit.clarify       # (optional) Ask structured questions
/speckit.plan          # Create implementation plan
/speckit.tasks         # Generate actionable tasks
/speckit.analyze       # (optional) Cross-artifact consistency check
/speckit.implement     # Execute implementation
```

Key files:
- `.specify/memory/constitution.md` - Project principles
- `.specify/templates/` - Document templates
- `chat-transcript.md` - Complete development history and decisions

## Project Status

**Phases 1-2 Complete**:
- ✅ AVR firmware architecture and command API
- ✅ RTC integration and time management
- ✅ Brightness control with 5-bit PWM
- ✅ Night mode with scaling (not override)
- ✅ Optimized multiplexing (no ghosting/flicker)
- ✅ ESP8266 UART bridge with NTP
- ✅ HTTP endpoints for /status and /sync

**Phase 3 Planned** (Web UI + Configuration):
- SPIFFS config storage (`/config.json`)
- Web UI with brightness slider, animation selector, night mode config
- REST endpoints for /brightness, /animation, /nightmode, /config
- AP+STA dual mode WiFi
- OTA updates (optional)

## Development Environment

- **Arduino IDE** or **PlatformIO** for AVR/ESP firmware
- **Libraries**: RTClib (Adafruit), Wire.h, ESP8266WebServer
- **Upload**: USB + appropriate DIP switch mode

## Key Design Decisions

1. **Brightness Architecture**: `userBrightness` (persistent, set by command) and `baseBrightness` (scaled by night mode). Night mode multiplies, never overrides.

2. **Animation Profiles**: FULL (all animations) vs MINIMAL (reduced transitions). Profiles affect startup, top-of-hour, and transition behaviors.

3. **AVR as Display Engine**: ESP doesn't manage display timing—it only sends commands. AVR handles all real-time multiplexing independently.

4. **Protocol Stability**: Serial command API is the stable contract between ESP and AVR. Changes require updating both sides.

## Active Technologies
- C++ (Arduino Core for ESP8266 3.x) + ESP8266WebServer, ArduinoJson 6.x, LittleFS/SPIFFS (001-web-ui-config)
- SPIFFS `/config.json` for persistent settings (001-web-ui-config)
- C++/Arduino (AVR ATmega2560), C++/Arduino (ESP8266) + ArduinoJson 6.x (ESP), DS3231 RTC library (AVR) (002-expanded-animations)
- LittleFS on ESP8266 (/config.json), EEPROM on AVR (4KB available) (002-expanded-animations)

## Recent Changes
- 001-web-ui-config: Added C++ (Arduino Core for ESP8266 3.x) + ESP8266WebServer, ArduinoJson 6.x, LittleFS/SPIFFS
