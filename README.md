# Rothko Clock

A networked Nixie clock system using IN-17 tubes on a Rothko shield, featuring NTP time synchronization, web-based configuration, and rich display animations.

## Features

- **Six IN-17 Nixie tubes** displaying HH:MM:SS with high-frequency multiplexing
- **NTP time synchronization** via ESP8266 WiFi bridge
- **HTTP REST API** for remote control and configuration
- **Animated transitions** including startup slot-machine, bounce, ripple, and top-of-hour effects
- **Night mode** with configurable time window and brightness scaling
- **DS3231 RTC** for battery-backed timekeeping

## System Architecture

```
┌─────────────────┐     UART (115200)      ┌─────────────────┐
│   ESP8266       │◄──────────────────────►│   ATmega2560    │
│  (WiFi Bridge)  │                        │ (Display Engine)│
└─────────────────┘                        └────────┬────────┘
       │                                            │ I²C
       │ HTTP                                  ┌────▼────┐
       ▼                                       │ DS3231  │
   Web Client                                  │   RTC   │
                                               └─────────┘
```

| Component | Role |
|-----------|------|
| **ATmega2560** | Display engine: tube multiplexing (~1.1 kHz), PWM brightness, animations, serial command API |
| **ESP8266** | Network bridge: WiFi, NTP sync, HTTP endpoints, UART-to-HTTP translation |
| **DS3231 RTC** | Battery-backed timekeeping with temperature compensation |

## Hardware Requirements

- Arduino Mega 2560 + WiFi R3 (or Mega + separate ESP8266)
- Rothko IN-17 Nixie Shield
- DS3231 RTC module
- 12V DC power supply (for HV converter)

### Wiring

| Connection | Mega Pin |
|------------|----------|
| DS3231 SDA | Pin 20 |
| DS3231 SCL | Pin 21 |
| ESP8266 | TX1/RX1 (via DIP switch) |

## Quick Start

1. **Flash AVR firmware** to ATmega2560
2. **Flash ESP firmware** to ESP8266 (set DIP: 1-4 OFF, 5-7 ON)
3. **Configure WiFi** credentials in ESP firmware
4. **Set DIP for operation**: 1-2 ON, 3-7 OFF (Mega ↔ ESP mode)
5. **Power on** with 12V supply
6. **Access web UI** at `http://<clock-ip>/`

## HTTP API

| Endpoint | Method | Description |
|----------|--------|-------------|
| `/status` | GET | Current clock status |
| `/sync` | GET | Force NTP sync |
| `/time` | GET | Get current time (JSON) |
| `/brightness` | POST | Set brightness `{"value": 0-255}` |
| `/nightmode` | POST | Configure night mode `{"startHour", "endHour", "dim"}` |
| `/animation` | POST | Set animation profile `{"mode": "FULL"|"MINIMAL"}` |

## Serial Commands

Direct serial control via USB or UART (115200 baud):

```
SET_TIME 2026 01 07 14 30 00    # Set datetime
GET_TIME                         # Get current time
SET_BRIGHTNESS 180               # Set brightness (0-255)
SET_NIGHT_MODE 22 6 100          # Night mode: 10PM-6AM, dim=100
SET_ANIMATION FULL               # Animation profile
GET_STATUS                       # Full status snapshot
PING                             # Connectivity check
ARM / FIRE                       # Manual RTC sync to compile time
```

## Project Structure

```
rothko-clock/
├── CLAUDE.md              # AI assistant context
├── README.md              # This file
├── chat-transcript.md     # Development history
├── .specify/              # SpecKit framework
│   ├── memory/            # Project constitution
│   └── templates/         # Spec templates
├── avr/                   # ATmega2560 firmware (planned)
├── esp/                   # ESP8266 firmware (planned)
└── docs/                  # Documentation (planned)
```

## Development

This project uses [SpecKit](https://github.com/anthropics/speckit) for specification-driven development.

```bash
# Workflow commands (in Claude Code)
/speckit.constitution   # Establish principles
/speckit.specify        # Create specification
/speckit.plan           # Create implementation plan
/speckit.tasks          # Generate tasks
/speckit.implement      # Execute implementation
```

## Status

- **Phase 1-2**: ✅ Complete (AVR firmware, RTC, ESP bridge, NTP sync)
- **Phase 3**: 🚧 In Progress (Web UI, SPIFFS config, OTA updates)

## License

[License TBD]

## Acknowledgments

Based on the [Rothko IN-17 Nixie Shield](https://timewitharduino.blogspot.com/2020/03/rothko-clock-nixie-shield-with-6-in-17.html) design.
