# Data Model: Expanded Animation System

**Feature**: 002-expanded-animations
**Date**: 2026-01-08

## Entity Overview

```
┌─────────────────────────────────────────────────────────────────────┐
│                      ESP8266 Configuration                          │
│  ┌─────────────────┐  ┌──────────────────┐  ┌───────────────────┐  │
│  │ AnimationConfig │  │ AntiPoisonConfig │  │ TubeAnimConfig[]  │  │
│  └────────┬────────┘  └────────┬─────────┘  └─────────┬─────────┘  │
│           │                    │                      │             │
│           └────────────────────┴──────────────────────┘             │
│                                │                                     │
│                    ┌───────────▼───────────┐                        │
│                    │    config.json        │                        │
│                    └───────────┬───────────┘                        │
└────────────────────────────────┼────────────────────────────────────┘
                                 │ Serial Commands
                                 ▼
┌─────────────────────────────────────────────────────────────────────┐
│                      AVR Runtime State                              │
│  ┌─────────────────┐  ┌──────────────────┐  ┌───────────────────┐  │
│  │ AnimationState  │  │ CrossfadeState[] │  │ AntiPoisonState   │  │
│  └─────────────────┘  └──────────────────┘  └───────────────────┘  │
└─────────────────────────────────────────────────────────────────────┘
```

---

## ESP8266 Entities (Persistent Configuration)

### AnimationConfig

Configuration for global animation behavior.

| Field | Type | Range/Values | Default | Description |
|-------|------|--------------|---------|-------------|
| `globalProfile` | string | FULL, MINIMAL, SUBTLE, DRAMATIC, SILENT | "FULL" | Default animation profile |
| `speed` | uint8_t | 50-200 | 100 | Speed percentage (100 = normal) |
| `crossfadeEnabled` | bool | true/false | false | Enable crossfade transitions |

**Validation Rules**:
- `speed` MUST be clamped to range [50, 200]
- `globalProfile` MUST be one of the defined profile names

**JSON Representation**:
```json
{
  "animation": {
    "globalProfile": "FULL",
    "speed": 100,
    "crossfadeEnabled": false
  }
}
```

---

### AntiPoisonConfig

Configuration for cathode anti-poisoning routine.

| Field | Type | Range/Values | Default | Description |
|-------|------|--------------|---------|-------------|
| `enabled` | bool | true/false | true | Enable anti-poisoning |
| `intervalMinutes` | uint16_t | 15-1440 | 60 | Interval between runs (minutes) |

**Validation Rules**:
- `intervalMinutes` MUST be ≥15 (minimum 15 minutes)
- `intervalMinutes` MUST be ≤1440 (maximum 24 hours)

**JSON Representation**:
```json
{
  "antiPoison": {
    "enabled": true,
    "intervalMinutes": 60
  }
}
```

---

### TubeAnimConfig

Per-tube animation profile configuration.

| Field | Type | Range/Values | Default | Description |
|-------|------|--------------|---------|-------------|
| `tubeIndex` | uint8_t | 0-5 | - | Tube position (0=H10, 1=H1, 2=M10, 3=M1, 4=S10, 5=S1) |
| `profile` | string | FULL, MINIMAL, SUBTLE, DRAMATIC, SILENT, GLOBAL | "GLOBAL" | Profile or GLOBAL for fallback |

**Validation Rules**:
- `tubeIndex` MUST be in range [0, 5]
- `profile` = "GLOBAL" means use `AnimationConfig.globalProfile`

**JSON Representation**:
```json
{
  "tubeProfiles": [
    { "tube": 0, "profile": "GLOBAL" },
    { "tube": 1, "profile": "GLOBAL" },
    { "tube": 2, "profile": "GLOBAL" },
    { "tube": 3, "profile": "GLOBAL" },
    { "tube": 4, "profile": "SUBTLE" },
    { "tube": 5, "profile": "SUBTLE" }
  ]
}
```

---

## AVR Entities (Runtime State)

### AnimProfile (Enum)

```cpp
enum AnimProfile : uint8_t {
  ANIM_FULL = 0,      // Full slot-machine animations
  ANIM_MINIMAL = 1,   // Brief transitions only
  ANIM_SUBTLE = 2,    // Fade transitions, no slot-machine
  ANIM_DRAMATIC = 3,  // Extended animations with stagger
  ANIM_SILENT = 4     // Instant digit changes, no animation
};
```

---

### ProfileTiming

Timing parameters for each animation profile.

| Field | Type | Range | Description |
|-------|------|-------|-------------|
| `startupDurationMs` | uint16_t | 0-10000 | Total startup animation time (0=skip) |
| `hourlyDurationMs` | uint16_t | 0-5000 | Top-of-hour animation time (0=skip) |
| `transitionMs` | uint16_t | 0-3000 | Per-digit transition duration |
| `slotMachineSpins` | uint8_t | 0-20 | Number of digit cycles |
| `enableCrossfade` | bool | - | Use crossfade if available |

**Profile Defaults**:

| Profile | Startup | Hourly | Transition | Spins | Crossfade |
|---------|---------|--------|------------|-------|-----------|
| FULL | 3000 | 2000 | 300 | 10 | true |
| MINIMAL | 1000 | 500 | 150 | 3 | false |
| SUBTLE | 0 | 0 | 400 | 0 | true |
| DRAMATIC | 5000 | 3000 | 500 | 15 | true |
| SILENT | 0 | 0 | 0 | 0 | false |

---

### CrossfadeState

Per-tube crossfade transition state.

| Field | Type | Description |
|-------|------|-------------|
| `fromDigit` | uint8_t | Outgoing digit (0-9, 0xFF=none) |
| `toDigit` | uint8_t | Incoming digit (0-9) |
| `fromBrightness` | uint8_t | Current brightness of outgoing (fading down) |
| `toBrightness` | uint8_t | Current brightness of incoming (fading up) |
| `elapsedMs` | uint16_t | Time since transition started |
| `durationMs` | uint16_t | Total transition duration |

**State Transitions**:
```
IDLE (fromDigit=0xFF) → CROSSFADING (elapsedMs=0) → COMPLETE (fromDigit=0xFF)
```

**Invariants**:
- `fromBrightness + toBrightness ≤ 255` (prevent overcurrent)
- When `elapsedMs >= durationMs`: transition complete

---

### AntiPoisonState

Runtime state for anti-poisoning routine.

| Field | Type | Description |
|-------|------|-------------|
| `state` | enum | IDLE, RUNNING, COMPLETE |
| `enabled` | bool | Configuration: enable/disable |
| `intervalMs` | uint32_t | Milliseconds between runs |
| `lastRunMs` | uint32_t | millis() of last completed run |
| `currentTube` | uint8_t | Which tube is currently cycling (0-5) |
| `currentDigit` | uint8_t | Which digit is currently displayed (0-9) |
| `digitStartMs` | uint32_t | millis() when current digit started |

**State Machine**:
```
IDLE ─────────────────► RUNNING ─────────────────► COMPLETE
     (interval elapsed)         (all tubes done)       │
        ▲                                              │
        └──────────────────────────────────────────────┘
                    (reset lastRunMs)
```

**Timing Budget**:
- 10 digits × ~100ms dwell = 1 second per tube
- 6 tubes × 1 second = 6 seconds total
- Well within 10-second requirement

---

## Extended ClockConfig (ESP8266)

The existing `ClockConfig` struct extends to include:

```cpp
struct ClockConfig {
  // Existing fields...
  String wifiSSID;
  String wifiPassword;
  uint8_t brightness;
  uint8_t nightStartHour;
  uint8_t nightEndHour;
  uint8_t nightDim;
  String animationProfile;  // Renamed: was profile, now global profile

  // New animation fields
  uint8_t animationSpeed;           // 50-200 (percentage)
  bool crossfadeEnabled;            // Enable crossfade transitions

  // Anti-poisoning
  bool antiPoisonEnabled;           // Enable routine
  uint16_t antiPoisonIntervalMin;   // Interval in minutes

  // Per-tube profiles (array of 6)
  String tubeProfiles[6];           // "GLOBAL" or profile name
};
```

---

## Extended config.json Schema

```json
{
  "wifi": {
    "ssid": "string",
    "password": "string"
  },
  "brightness": 255,
  "nightMode": {
    "startHour": 22,
    "endHour": 6,
    "dim": 128
  },
  "animation": {
    "globalProfile": "FULL",
    "speed": 100,
    "crossfadeEnabled": false,
    "tubeProfiles": ["GLOBAL", "GLOBAL", "GLOBAL", "GLOBAL", "GLOBAL", "GLOBAL"]
  },
  "antiPoison": {
    "enabled": true,
    "intervalMinutes": 60
  }
}
```

---

## Tube Position Mapping

| Index | Position | Label | Description |
|-------|----------|-------|-------------|
| 0 | Hours Tens | H10 | Left-most tube |
| 1 | Hours Units | H1 | |
| 2 | Minutes Tens | M10 | |
| 3 | Minutes Units | M1 | |
| 4 | Seconds Tens | S10 | |
| 5 | Seconds Units | S1 | Right-most tube (if 6-tube) |

**Note**: For 4-tube displays (HH:MM only), indices 4-5 are ignored.
