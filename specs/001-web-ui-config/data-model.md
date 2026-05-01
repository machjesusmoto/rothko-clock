# Data Model: Web UI + Configuration Layer

**Feature**: 001-web-ui-config
**Date**: 2026-01-07
**Source**: Feature specification Key Entities + nixie-clock.spec.yaml

## Entities

### 1. Configuration

Persistent user preferences stored in `/config.json` on ESP8266 LittleFS.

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
  "animationProfile": "FULL"
}
```

| Field | Type | Range/Values | Default | Validation |
|-------|------|--------------|---------|------------|
| `wifi.ssid` | string | 1-32 chars | `""` | Required for STA mode |
| `wifi.password` | string | 8-63 chars | `""` | WPA2 minimum 8 chars |
| `brightness` | integer | 0-255 | 255 | Clamped to range |
| `nightMode.startHour` | integer | 0-23 | 22 | Must differ from endHour |
| `nightMode.endHour` | integer | 0-23 | 6 | Must differ from startHour |
| `nightMode.dim` | integer | 0-255 | 128 | 0=off, 255=no dimming |
| `animationProfile` | enum | "FULL", "MINIMAL" | "FULL" | Case-sensitive |

**Validation Rules**:
- `startHour != endHour` (prevents null time window)
- `wifi.password.length >= 8` when ssid is set
- All integer fields clamped to valid range (not rejected)
- Unknown fields ignored on load (forward compatibility)

### 2. ClockStatus

Runtime state retrieved from AVR via GET_STATUS command. Not persisted.

```cpp
struct ClockStatus {
  uint8_t hour;
  uint8_t minute;
  uint8_t second;
  uint8_t mode;          // 0=STARTUP, 1=NORMAL, 2=TOP_OF_HOUR
  uint8_t brightness;    // Current effective brightness (0-255)
  bool nightModeActive;  // Currently in night mode window
  uint8_t nightStart;
  uint8_t nightEnd;
  uint8_t nightDim;
  uint8_t animProfile;   // 0=FULL, 1=MINIMAL
};
```

| Field | Type | Source | Description |
|-------|------|--------|-------------|
| `hour`, `minute`, `second` | uint8 | TIME= | Current displayed time |
| `mode` | enum | MODE= | Display mode (startup/normal/top-of-hour) |
| `brightness` | uint8 | BR= | Current brightness level |
| `nightModeActive` | bool | NIGHT= | 0 or 1 |
| `nightStart` | uint8 | NSTART= | Night mode start hour |
| `nightEnd` | uint8 | NEND= | Night mode end hour |
| `nightDim` | uint8 | NDIM= | Night mode dim value |
| `animProfile` | enum | PROFILE= | Animation profile |

**Parsing**: From AVR response format:
```
STATUS TIME=14:30:00 MODE=1 BR=180 NIGHT=0 NSTART=22 NEND=6 NDIM=128 PROFILE=0
```

### 3. WiFiState

Runtime WiFi connection state. Not persisted.

```cpp
struct WiFiState {
  bool stationConnected;
  String stationSSID;
  IPAddress stationIP;
  bool apActive;
  String apSSID;
  IPAddress apIP;
  int8_t rssi;
};
```

| Field | Type | Description |
|-------|------|-------------|
| `stationConnected` | bool | Connected to home WiFi |
| `stationSSID` | string | Name of connected network |
| `stationIP` | IP | IP address on home network |
| `apActive` | bool | Access point is broadcasting |
| `apSSID` | string | AP network name (RothkoClock-XXXX) |
| `apIP` | IP | AP gateway IP (typically 192.168.4.1) |
| `rssi` | int8 | Signal strength in dBm |

### 4. OTAProgress

Transient state during firmware update.

```cpp
struct OTAProgress {
  bool inProgress;
  uint32_t totalSize;
  uint32_t uploadedSize;
  uint8_t percentComplete;
  String error;
};
```

## State Transitions

### WiFi Connection State Machine

```
┌─────────────────────────────────────────────────────────────┐
│                                                             │
│  ┌──────────┐    credentials     ┌────────────┐            │
│  │ AP_ONLY  │ ────────────────→ │ CONNECTING │            │
│  │(no creds)│                    │            │            │
│  └──────────┘                    └─────┬──────┘            │
│       ↑                                │                    │
│       │ credentials                    │ success/fail      │
│       │ cleared                        ↓                    │
│       │                          ┌────────────┐            │
│       │                          │  AP+STA    │            │
│       └──────────────────────────│ (normal)   │            │
│                                  └─────┬──────┘            │
│                                        │                    │
│                                        │ disconnect         │
│                                        ↓                    │
│                                  ┌────────────┐            │
│                                  │RECONNECTING│ ──→ AP+STA │
│                                  │ (auto)     │   (success)│
│                                  └────────────┘            │
└─────────────────────────────────────────────────────────────┘
```

**States**:
- `AP_ONLY`: No credentials saved, broadcasting setup network
- `CONNECTING`: Attempting connection with saved credentials
- `AP+STA`: Normal operation, both modes active
- `RECONNECTING`: Lost connection, auto-retry in progress

### Night Mode State Machine

```
                    ┌─────────────────────┐
                    │                     │
    currentHour     │   check every       │  currentHour
    enters window   │   minute            │  exits window
         │          │                     │          │
         ↓          │                     │          ↓
    ┌─────────┐     │                ┌─────────┐
    │  NIGHT  │ ←───┴───────────────→│   DAY   │
    │ (dimmed)│                      │ (normal)│
    └─────────┘                      └─────────┘
```

**Transition Logic**:
```cpp
bool isNightTime(uint8_t hour, uint8_t start, uint8_t end) {
  if (start < end) {
    return hour >= start && hour < end;  // e.g., 6-18
  } else {
    return hour >= start || hour < end;  // e.g., 22-6 (crosses midnight)
  }
}
```

## Relationships

```
┌─────────────────┐
│  Configuration  │──────────────────────────────────┐
│  (persistent)   │                                  │
└────────┬────────┘                                  │
         │ loads on boot                             │
         │ saves on change                           │
         ↓                                           ↓
┌─────────────────┐    GET_STATUS    ┌─────────────────┐
│   ESP8266       │ ←─────────────── │   ATmega2560    │
│   (config +     │ ─────────────→  │   (display      │
│    web server)  │  SET_* commands  │    engine)      │
└────────┬────────┘                  └─────────────────┘
         │                                   │
         │ serves                            │ reads
         ↓                                   ↓
┌─────────────────┐                  ┌─────────────────┐
│   Web Browser   │                  │    DS3231 RTC   │
│   (user)        │                  │    (time)       │
└─────────────────┘                  └─────────────────┘
```

## Default Configuration

```json
{
  "wifi": {
    "ssid": "",
    "password": ""
  },
  "brightness": 255,
  "nightMode": {
    "startHour": 22,
    "endHour": 6,
    "dim": 128
  },
  "animationProfile": "FULL"
}
```

This default is embedded in firmware and used when:
- First boot (no config.json exists)
- Config file corrupted or unparseable
- Factory reset triggered
