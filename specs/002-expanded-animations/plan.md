# Implementation Plan: Expanded Animation System

**Branch**: `002-expanded-animations` | **Date**: 2026-01-08 | **Spec**: [spec.md](./spec.md)
**Input**: Feature specification from `/specs/002-expanded-animations/spec.md`

## Summary

Implement an expanded animation system for the Nixie clock that adds new animation profiles (Subtle, Dramatic, Silent) beyond FULL/MINIMAL, configurable animation timing via web UI, anti-cathode poisoning routine for tube preservation, crossfade digit transitions, and per-tube animation control. All animation logic runs on AVR (real-time), with ESP8266 providing configuration endpoints.

## Technical Context

**Language/Version**: C++/Arduino (AVR ATmega2560), C++/Arduino (ESP8266)
**Primary Dependencies**: ArduinoJson 6.x (ESP), DS3231 RTC library (AVR)
**Storage**: LittleFS on ESP8266 (/config.json), EEPROM on AVR (4KB available)
**Testing**: Serial commands (AVR), curl/HTTP (ESP), integration test scripts
**Target Platform**: ATmega2560 + ESP8266 (Mega+WiFi R3 board)
**Project Type**: Embedded dual-MCU system
**Performance Goals**:
- Multiplex frequency ≥100 Hz per tube (no visible flicker)
- Animation timing precision ±5ms
- Anti-poisoning routine completes in <10 seconds
**Constraints**:
- AVR: 8KB SRAM, ISR handlers <100µs
- ESP: >15KB free heap maintained
- PWM frequency ≥156 Hz for crossfade
**Scale/Scope**: 6-tube display (HH:MM:SS or HH:MM with 4 tubes)

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status | Verification |
|-----------|--------|--------------|
| **I. Protocol-First Design** | ✅ PASS | New commands defined in spec before implementation |
| **II. Component Separation** | ✅ PASS | Animations run on AVR, config on ESP |
| **III. Real-Time Discipline** | ⚠️ VERIFY | Crossfade PWM must not block multiplex ISR |
| **IV. Hardware Awareness** | ✅ PASS | PWM frequency constraints documented |
| **V. Incremental Verification** | ✅ PASS | Serial command tests defined per feature |

**Action Items**:
- Verify crossfade implementation uses non-blocking PWM updates
- Ensure anti-poisoning timing doesn't exceed 10s budget

## Project Structure

### Documentation (this feature)

```text
specs/002-expanded-animations/
├── plan.md              # This file
├── research.md          # Phase 0 output - design decisions
├── data-model.md        # Phase 1 output - entity definitions
├── quickstart.md        # Phase 1 output - testing guide
├── contracts/           # Phase 1 output - API specs
│   ├── http-api.yaml    # New/updated HTTP endpoints
│   └── serial-protocol.md # New AVR serial commands
└── tasks.md             # Phase 2 output (/speckit.tasks)
```

### Source Code (repository root)

```text
# AVR Firmware (existing structure, new files for animations)
rothko-clock/
├── src/
│   ├── main.cpp              # Add animation manager integration
│   ├── AnimationManager.h    # NEW: Animation profiles and timing
│   ├── AnimationManager.cpp  # NEW: Profile execution, crossfade, anti-poisoning
│   └── [existing files]
└── include/
    └── [existing headers]

# ESP8266 Firmware (existing structure, config extensions)
esp8266/
├── src/
│   ├── main.cpp             # No changes expected
│   ├── ConfigManager.h      # Extend ClockConfig struct
│   ├── ConfigManager.cpp    # Add animation config fields
│   ├── SerialBridge.h       # Add new command wrappers
│   ├── SerialBridge.cpp     # Implement new commands
│   ├── WebServer.h          # Add animation endpoints
│   └── WebServer.cpp        # Implement new handlers
└── data/
    └── config.json          # Extended schema

# Tests
tests/
├── esp8266/
│   └── curl/
│       ├── test_animation_profiles.sh   # NEW
│       ├── test_anti_poisoning.sh       # NEW
│       └── test_crossfade.sh            # NEW
└── integration/
    └── test_avr_esp.sh                  # Update with new tests
```

**Structure Decision**: Dual-MCU embedded architecture following existing patterns. Animation logic added to AVR firmware; ESP extends existing configuration infrastructure.

## Complexity Tracking

| Area | Complexity | Mitigation |
|------|------------|------------|
| Crossfade PWM | Medium | Use timer-based PWM, not software delays |
| Anti-poisoning timing | Low | Simple sequential digit cycling |
| Per-tube profiles | Medium | Array-based profile storage per tube position |
| Config persistence | Low | Extend existing LittleFS/EEPROM patterns |
