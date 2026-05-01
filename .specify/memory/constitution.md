<!--
Sync Impact Report
==================
Version change: 0.0.0 → 1.0.0 (initial ratification)
Modified principles: N/A (new constitution)
Added sections:
  - Core Principles (5 principles)
  - Hardware Constraints
  - Development Workflow
  - Governance
Removed sections: N/A
Templates requiring updates:
  - .specify/templates/plan-template.md: ✅ Compatible (Constitution Check section exists)
  - .specify/templates/spec-template.md: ✅ Compatible (no changes needed)
  - .specify/templates/tasks-template.md: ✅ Compatible (phase structure aligns)
Follow-up TODOs: None
-->

# Rothko Clock Constitution

## Core Principles

### I. Protocol-First Design

The serial command API is the **stable contract** between AVR and ESP8266 components.

- All inter-component communication MUST use the documented command protocol
- Protocol changes require updating both AVR firmware and ESP firmware simultaneously
- New commands MUST be added to `nixie-clock.spec.yaml` before implementation
- Commands MUST be human-readable (text-based) for debuggability via serial monitor
- Response formats MUST be parseable and documented with examples

**Rationale**: The UART bridge is the integration boundary. Stability here prevents cascading bugs across components.

### II. Component Separation

AVR handles **real-time display**; ESP handles **network and configuration**. No exceptions.

- ATmega2560 responsibilities: tube multiplexing, PWM brightness, animations, RTC reading, command parsing
- ESP8266 responsibilities: WiFi, NTP sync, HTTP API, SPIFFS config, UART-to-HTTP translation
- ESP MUST NOT implement timing-critical display logic
- AVR MUST NOT implement network operations
- Each component MUST be flashable and testable independently

**Rationale**: Real-time multiplexing (~1.1 kHz) cannot coexist with WiFi stack interrupts. Clear separation ensures timing integrity.

### III. Real-Time Discipline

Timing-critical code MUST be interrupt-safe and non-blocking.

- ISR handlers MUST complete in <100µs
- No blocking calls (delay, Serial.readString) in display loop
- Multiplexing timing: 150µs per digit with pre-BCD and post-anode blanking
- PWM frequency MUST remain ≥156 Hz to prevent visible flicker
- State changes from serial commands MUST be atomic (disable interrupts if needed)

**Rationale**: Nixie tube multiplexing requires precise timing. Blocking operations cause visible flicker or ghosting.

### IV. Hardware Awareness

All code MUST respect documented hardware constraints and pin mappings.

- I²C pins: SDA=20, SCL=21 (Mega2560, NOT A4/A5)
- UART to ESP: TX1/RX1 at 115200 baud, 8N1
- Power budget: 12V external for HV, USB safe to connect simultaneously
- Memory constraints: ATmega2560 has 8KB SRAM, 256KB flash; ESP8266 has 80KB RAM, 4MB flash
- DIP switch modes MUST be documented for each operational scenario

**Rationale**: Hardware bugs are the hardest to debug. Explicit documentation prevents wiring and configuration errors.

### V. Incremental Verification

Each component and feature MUST be testable in isolation before integration.

- AVR firmware MUST work standalone with serial commands before ESP integration
- ESP firmware MUST respond to HTTP endpoints before AVR connection
- New features MUST include serial command test sequences
- Hardware changes require I²C scanner and UART loopback verification
- Integration testing: `/status` and `/sync` endpoints verify full stack

**Rationale**: Embedded debugging is time-consuming. Layer-by-layer verification isolates problems quickly.

## Hardware Constraints

**ATmega2560 (Display Engine)**:
- Clock: 16 MHz
- SRAM: 8 KB (watch stack usage in ISRs)
- Flash: 256 KB
- EEPROM: 4 KB (available for persistent settings)
- Timers: Timer used for multiplex ISR

**ESP8266 (Network Bridge)**:
- Clock: 80 MHz (160 MHz boost available)
- RAM: ~80 KB usable
- Flash: 4 MB (SPIFFS for config.json)
- WiFi: 2.4 GHz only
- UART: Shared with flash programming (DIP switch controlled)

**DS3231 RTC**:
- Address: 0x68
- Accuracy: ±2 ppm (±1 minute/year)
- Battery: CR2032 for backup

**Nixie Tubes (IN-17)**:
- Operating voltage: ~170V DC
- Multiplex frequency: ≥100 Hz per tube to avoid flicker
- Brightness control: PWM on anode drivers

## Development Workflow

**Flash Order** (for clean system bring-up):
1. Flash AVR firmware with DIP in Mega-only mode
2. Verify AVR via USB serial (PING → PONG, GET_STATUS)
3. Flash ESP firmware with DIP in ESP-flash mode
4. Verify ESP via serial monitor (WiFi connect, NTP sync)
5. Set DIP to Mega↔ESP mode for integration
6. Verify via HTTP (`/status`, `/sync`)

**Adding New Features**:
1. Update `nixie-clock.spec.yaml` with new commands/endpoints
2. Implement AVR command handler first (test via serial)
3. Implement ESP HTTP endpoint (test via curl)
4. Update documentation (CLAUDE.md, api-reference.md)

**Debugging Priority**:
1. Check DIP switch configuration
2. Verify I²C with scanner sketch (expect 0x68 for RTC)
3. Check UART with loopback (TX→RX on same chip)
4. Use GET_STATUS to verify AVR state
5. Use /status to verify ESP↔AVR communication

## Governance

This constitution supersedes all informal practices and ad-hoc decisions.

**Amendment Process**:
1. Propose change with rationale in PR/issue
2. Verify change doesn't break existing protocol contracts
3. Update constitution version per semantic versioning
4. Update dependent documentation (CLAUDE.md, README.md)

**Versioning**:
- MAJOR: Breaking protocol changes, principle removal
- MINOR: New principles, expanded guidance
- PATCH: Clarifications, typo fixes

**Compliance**:
- All PRs MUST verify protocol stability (no silent breaking changes)
- New commands MUST appear in spec.yaml before code
- Hardware changes MUST update pin mapping documentation

**Version**: 1.0.0 | **Ratified**: 2026-01-07 | **Last Amended**: 2026-01-07
