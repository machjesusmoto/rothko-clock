# Implementation Plan: Web UI + Configuration Layer

**Branch**: `001-web-ui-config` | **Date**: 2026-01-07 | **Spec**: [spec.md](./spec.md)
**Input**: Feature specification from `/specs/001-web-ui-config/spec.md`

## Summary

Implement a web-based configuration interface for the Rothko Clock, enabling users to adjust brightness, configure night mode, select animation profiles, and manage WiFi settings through a responsive web UI served by the ESP8266. Configuration persists to SPIFFS and syncs with the AVR display engine via the established serial command protocol. Optional OTA firmware updates provide maintenance convenience.

## Technical Context

**Language/Version**: C++ (Arduino Core for ESP8266 3.x)
**Primary Dependencies**: ESP8266WebServer, ArduinoJson 6.x, LittleFS/SPIFFS
**Storage**: SPIFFS `/config.json` for persistent settings
**Testing**: Serial command verification + curl HTTP endpoint testing
**Target Platform**: ESP8266 (Mega+WiFi R3 board, 80MHz, 80KB RAM, 4MB flash)
**Project Type**: Embedded firmware (ESP8266 component of dual-MCU system)
**Performance Goals**: <2s brightness update, <3s page load, <3min WiFi setup, <2min OTA
**Constraints**: 80KB RAM, 4MB flash, 2.4GHz WiFi only, UART shared with flash programming
**Scale/Scope**: Single-user local network access, 6 HTTP endpoints, 1 config file

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Gate Criteria | Status | Evidence |
|-----------|---------------|--------|----------|
| I. Protocol-First Design | New commands documented in spec.yaml before implementation | ✅ PASS | All serial commands (SET_BRIGHTNESS, SET_NIGHT_MODE, SET_ANIMATION, GET_STATUS) already defined in nixie-clock.spec.yaml |
| II. Component Separation | ESP handles network/config only; no display logic | ✅ PASS | Web UI sends commands to AVR; all display logic remains in ATmega2560 |
| III. Real-Time Discipline | No blocking calls in web handlers | ✅ PASS | Design uses async WiFi events, non-blocking serial, chunked responses |
| IV. Hardware Awareness | Respects UART pins, memory limits, DIP switch modes | ✅ PASS | Uses TX1/RX1 at 115200 baud; monitors heap; DIP config documented |
| V. Incremental Verification | HTTP endpoints testable before AVR connection | ✅ PASS | Mock serial responses for standalone ESP testing phase |

**Gate Result**: PASS - Proceed to Phase 0

## Project Structure

### Documentation (this feature)

```text
specs/001-web-ui-config/
├── plan.md              # This file
├── research.md          # Phase 0: Technology decisions
├── data-model.md        # Phase 1: Config schema and entities
├── quickstart.md        # Phase 1: Developer setup guide
├── contracts/           # Phase 1: OpenAPI specs
│   ├── http-api.yaml    # REST endpoint specifications
│   └── serial-protocol.md  # AVR command reference
└── tasks.md             # Phase 2: Implementation tasks (via /speckit.tasks)
```

### Source Code (repository root)

```text
esp8266/
├── src/
│   ├── main.cpp           # Setup, loop, WiFi management
│   ├── WebServer.cpp      # HTTP endpoint handlers
│   ├── WebServer.h
│   ├── ConfigManager.cpp  # SPIFFS config read/write
│   ├── ConfigManager.h
│   ├── SerialBridge.cpp   # UART communication with AVR
│   ├── SerialBridge.h
│   ├── OTAManager.cpp     # Firmware update handling
│   ├── OTAManager.h
│   └── html/              # Embedded web UI assets
│       ├── index.html     # Main control page
│       ├── setup.html     # WiFi configuration page
│       └── styles.css     # Mobile-friendly styles
├── data/                  # SPIFFS filesystem image
│   └── config.json        # Default configuration template
├── platformio.ini         # Build configuration
└── README.md              # ESP8266 component documentation

tests/
├── esp8266/
│   ├── test_config.cpp    # ConfigManager unit tests
│   ├── test_serial.cpp    # SerialBridge mock tests
│   └── curl/              # HTTP endpoint integration tests
│       ├── test_brightness.sh
│       ├── test_nightmode.sh
│       └── test_animation.sh
└── integration/
    └── test_avr_esp.sh    # Full stack verification
```

**Structure Decision**: Embedded firmware structure with separated concerns (WebServer, ConfigManager, SerialBridge, OTAManager). HTML assets embedded in firmware for single-binary deployment. Tests split between unit (C++) and integration (curl scripts).

## Complexity Tracking

> No constitution violations requiring justification. Design follows all five principles.

| Aspect | Decision | Rationale |
|--------|----------|-----------|
| HTML Embedding | Inline in firmware vs SPIFFS files | Reduces complexity; single binary deployment |
| Config Format | JSON via ArduinoJson | Standard, human-readable, library support |
| WiFi Mode | AP+STA simultaneous | Allows reconfiguration while connected |
| OTA Approach | ArduinoOTA library | Built-in, proven, minimal code |
