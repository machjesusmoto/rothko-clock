# Research: Expanded Animation System

**Feature**: 002-expanded-animations
**Date**: 2026-01-08

## Research Summary

This document captures design decisions and technical research for the expanded animation system.

---

## Decision 1: Animation Profile Data Structure

**Context**: Need to store 5+ animation profiles with different timing characteristics for startup, hourly, and digit transitions.

**Decision**: Use enum-indexed profile array with timing parameters in struct

```cpp
enum AnimProfile : uint8_t {
  ANIM_FULL = 0,
  ANIM_MINIMAL = 1,
  ANIM_SUBTLE = 2,
  ANIM_DRAMATIC = 3,
  ANIM_SILENT = 4
};

struct ProfileTiming {
  uint16_t startupDurationMs;    // 0 = skip startup animation
  uint16_t hourlyDurationMs;     // 0 = skip hourly animation
  uint16_t transitionMs;         // Digit transition time
  uint8_t slotMachineSpins;      // Number of digit spins (0 = none)
  bool enableCrossfade;          // Use crossfade or instant
};
```

**Rationale**:
- Compact memory footprint (~8 bytes per profile × 5 = 40 bytes)
- Fast O(1) lookup by profile index
- Easy to extend with new profiles
- Timing values stored as uint16_t for 0-65535ms range

**Alternatives Considered**:
- String-based profile names: Rejected due to memory overhead on AVR
- Function pointers per profile: Rejected due to complexity; timing params sufficient
- PROGMEM storage: Considered for future if RAM constrained

---

## Decision 2: Anti-Cathode Poisoning Implementation

**Context**: Need to exercise all 10 digits (0-9) on each tube periodically to prevent cathode deposits on unused digits.

**Decision**: Timer-based non-blocking digit cycling routine

```cpp
// Anti-poisoning state machine
enum PoisonState : uint8_t {
  POISON_IDLE = 0,
  POISON_RUNNING = 1,
  POISON_COMPLETE = 2
};

// Configuration
struct AntiPoisonConfig {
  bool enabled;
  uint32_t intervalMs;       // 15 min to 24 hours (900000 - 86400000)
  uint32_t lastRunMs;        // millis() of last run
  uint8_t currentTube;       // 0-5 (which tube is cycling)
  uint8_t currentDigit;      // 0-9 (which digit showing)
  uint16_t digitDwellMs;     // Time per digit (~100ms default)
};
```

**Rationale**:
- Non-blocking state machine integrates with main loop
- Per-digit dwell time of ~100ms × 10 digits × 6 tubes = 6 seconds total
- Leaves headroom within 10-second budget
- Uses minimum visible brightness to reduce distraction
- Instant transitions (no crossfade) for efficiency

**Alternatives Considered**:
- Blocking delay loop: Rejected - violates Real-Time Discipline
- All tubes simultaneously: Rejected - can't observe individual tube health
- Random digit order: Rejected - sequential is predictable and verifiable

---

## Decision 3: Crossfade PWM Strategy

**Context**: Smooth digit transitions require PWM to fade brightness between outgoing and incoming digits.

**Decision**: Software PWM with timer interrupt, dual-digit overlap

```cpp
// Crossfade state per tube
struct CrossfadeState {
  uint8_t fromDigit;         // Outgoing digit (0-9, 0xFF = none)
  uint8_t toDigit;           // Incoming digit (0-9)
  uint8_t fromBrightness;    // 0-255 (fading down)
  uint8_t toBrightness;      // 0-255 (fading up)
  uint16_t elapsedMs;        // Time since transition started
  uint16_t durationMs;       // Total crossfade duration
};
```

**Rationale**:
- Timer1 interrupt updates brightness levels at 1kHz
- Actual PWM applied during multiplex ISR blanking periods
- Linear interpolation sufficient for visual smoothness
- fromBrightness + toBrightness always ≤ 255 to prevent overcurrent

**Alternatives Considered**:
- Hardware PWM pins: Rejected - insufficient pins for 6 tubes
- Gamma-corrected curve: Deferred - linear sufficient for initial release
- Per-cathode PWM: Rejected - hardware doesn't support individual cathode dimming

**Real-Time Discipline Verification**:
- Crossfade math in ISR: ~20 cycles for linear interpolation ✓
- No blocking calls during transition ✓
- Uses existing multiplex timing slots ✓

---

## Decision 4: Per-Tube Profile Storage

**Context**: Users may want different animation profiles for different tube positions (e.g., dramatic hours, subtle minutes).

**Decision**: Per-tube profile array with global fallback

```cpp
struct TubeAnimConfig {
  AnimProfile profile;          // ANIM_FULL, etc.
  bool useGlobal;              // If true, use globalProfile instead
};

// Storage: 6 tubes × 2 bytes = 12 bytes
TubeAnimConfig tubeConfigs[6];
AnimProfile globalProfile = ANIM_FULL;
```

**Rationale**:
- Simple boolean flag allows easy global/per-tube toggle
- UI can default to "Use Global" for all tubes (simple mode)
- Advanced users can override individual positions
- Minimal memory overhead

**Alternatives Considered**:
- Inheritance/virtual classes: Rejected - too complex for AVR
- Separate config arrays: Rejected - harder to manage relationships
- Per-tube timing overrides: Deferred - profile selection sufficient for MVP

---

## Decision 5: Animation Speed Multiplier

**Context**: Users want to adjust animation speed from 0.5x (slow) to 2x (fast).

**Decision**: Fixed-point multiplier stored as percentage (50-200)

```cpp
// Speed as percentage: 50 = 0.5x, 100 = 1x, 200 = 2x
uint8_t animationSpeed = 100;  // Default 1x

// Apply to timing:
uint16_t adjustedDuration = baseDuration * 100 / animationSpeed;
// For 2x speed (200): 1000ms * 100 / 200 = 500ms
// For 0.5x speed (50): 1000ms * 100 / 50 = 2000ms
```

**Rationale**:
- Integer math only (no floating point on AVR)
- Single byte storage (50-200 range fits uint8_t)
- Intuitive percentage model for users
- Easy validation: clamp to 50-200

**Alternatives Considered**:
- Float multiplier: Rejected - AVR floating point is expensive
- Enum levels (SLOW/NORMAL/FAST): Rejected - less granular control
- Millisecond offsets: Rejected - harder to reason about proportionally

---

## Decision 6: Configuration Persistence

**Context**: Animation settings must persist across power cycles on both ESP and AVR.

**Decision**: Split storage matching component responsibilities

| Setting | Stored On | Format |
|---------|-----------|--------|
| Animation speed | ESP LittleFS | JSON field |
| Global profile | ESP LittleFS | JSON field |
| Per-tube profiles | ESP LittleFS | JSON array |
| Anti-poisoning config | ESP LittleFS | JSON object |
| Crossfade enable | ESP LittleFS | JSON boolean |
| Current runtime state | AVR RAM | Volatile |

**Rationale**:
- ESP has more storage (4MB vs 4KB EEPROM)
- ESP already handles config.json persistence
- AVR receives settings via serial on startup/change
- EEPROM wear avoided by not writing AVR-side

**Alternatives Considered**:
- AVR EEPROM for all settings: Rejected - limited write cycles, ESP already has config system
- Dual storage with sync: Rejected - complexity, single source of truth preferred

---

## Decision 7: Serial Protocol Extensions

**Context**: Need new commands for animation features.

**Decision**: Extend existing protocol with new commands

```yaml
# New commands to add to nixie-clock.spec.yaml

SET_ANIMATION_PROFILE:
  syntax: "SET_ANIM_PROFILE <profile>"
  args:
    - name: profile
      type: enum
      values: [FULL, MINIMAL, SUBTLE, DRAMATIC, SILENT]
  response: "OK" | "ERR UnknownProfile"

SET_ANIMATION_SPEED:
  syntax: "SET_ANIM_SPEED <percent>"
  args:
    - name: percent
      type: int
      range: [50, 200]
  response: "OK" | "ERR OutOfRange"

SET_CROSSFADE:
  syntax: "SET_CROSSFADE <enable>"
  args:
    - name: enable
      type: int
      values: [0, 1]
  response: "OK"

SET_ANTI_POISON:
  syntax: "SET_ANTI_POISON <enable> <intervalMinutes>"
  args:
    - name: enable
      type: int
      values: [0, 1]
    - name: intervalMinutes
      type: int
      range: [15, 1440]  # 15 min to 24 hours
  response: "OK" | "ERR OutOfRange"

TRIGGER_ANTI_POISON:
  syntax: "TRIGGER_ANTI_POISON"
  description: "Manually trigger anti-poisoning routine"
  response: "OK" | "ERR AlreadyRunning"

SET_TUBE_PROFILE:
  syntax: "SET_TUBE_PROFILE <tubeIndex> <profile|GLOBAL>"
  args:
    - name: tubeIndex
      type: int
      range: [0, 5]
    - name: profile
      type: string
      values: [FULL, MINIMAL, SUBTLE, DRAMATIC, SILENT, GLOBAL]
  response: "OK" | "ERR BadArgs"

GET_ANIM_STATUS:
  syntax: "GET_ANIM_STATUS"
  response: "ANIM PROFILE=<p> SPEED=<s> CROSSFADE=<c> POISON=<e> PINTERVAL=<i>"
```

**Rationale**:
- Follows existing command patterns
- Text-based for debuggability (Constitution Principle I)
- Separate commands for each feature (clear responsibility)
- GET_ANIM_STATUS for full state inspection

**Alternatives Considered**:
- Single SET_ANIMATION with JSON payload: Rejected - AVR parsing overhead
- Binary protocol: Rejected - violates human-readable requirement

---

## Summary of Key Technical Decisions

| Area | Decision | Memory Impact |
|------|----------|---------------|
| Profiles | Enum + timing struct | ~40 bytes |
| Anti-poison | State machine | ~20 bytes |
| Crossfade | Per-tube state | ~60 bytes |
| Per-tube | Profile array | ~12 bytes |
| Speed | Percentage (50-200) | 1 byte |
| Storage | ESP LittleFS only | 0 bytes AVR |
| Protocol | 7 new commands | ~200 bytes code |

**Total estimated AVR RAM: ~133 bytes** (well within 8KB limit)

---

## Open Questions Resolved

1. **Q: How to handle animation during night mode?**
   A: Animations respect current brightness level; anti-poisoning uses minimum visible brightness.

2. **Q: What if anti-poisoning triggers during user animation?**
   A: Wait for current animation to complete before starting.

3. **Q: How do crossfade and slot-machine coexist?**
   A: Slot-machine is an animation type (multiple digit changes); crossfade applies to each digit change within it.
