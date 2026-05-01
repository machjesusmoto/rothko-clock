# Serial Protocol Contract: ESP8266 ↔ AVR

**Feature**: 001-web-ui-config
**Date**: 2026-01-07
**Source**: nixie-clock.spec.yaml

## Transport Configuration

| Parameter | Value |
|-----------|-------|
| Baud Rate | 115200 |
| Data Bits | 8 |
| Parity | None |
| Stop Bits | 1 |
| Line Ending | `\n` (LF) |
| Encoding | ASCII |
| Timeout | 500ms |

## Commands Used by Web UI

### SET_BRIGHTNESS

Sets the display brightness level.

**Request**: `SET_BRIGHTNESS <value>\n`

| Parameter | Type | Range | Description |
|-----------|------|-------|-------------|
| value | int | 0-255 | Brightness level (0=off, 255=max) |

**Response**: `OK\n`

**Example**:
```
→ SET_BRIGHTNESS 180
← OK
```

**Web UI Mapping**: `POST /brightness` → `SET_BRIGHTNESS {value}`

---

### SET_NIGHT_MODE

Configures automatic night dimming schedule.

**Request**: `SET_NIGHT_MODE <startHour> <endHour> <dim>\n`

| Parameter | Type | Range | Description |
|-----------|------|-------|-------------|
| startHour | int | 0-23 | Hour when night mode activates |
| endHour | int | 0-23 | Hour when night mode ends |
| dim | int | 0-255 | Brightness multiplier during night |

**Response**: `OK\n` or `ERR BadArgs\n`

**Example** (10 PM to 6 AM at 50% brightness):
```
→ SET_NIGHT_MODE 22 6 128
← OK
```

**Web UI Mapping**: `POST /nightmode` → `SET_NIGHT_MODE {startHour} {endHour} {dim}`

---

### SET_ANIMATION

Sets animation profile or triggers startup animation.

**Request**: `SET_ANIMATION <mode>\n`

| Parameter | Type | Values | Description |
|-----------|------|--------|-------------|
| mode | enum | FULL, MINIMAL, STARTUP_SLOT | Animation mode |

**Response**: `OK\n` or `ERR UnknownAnim\n`

**Examples**:
```
→ SET_ANIMATION FULL
← OK

→ SET_ANIMATION STARTUP_SLOT
← OK
```

**Web UI Mapping**: `POST /animation` → `SET_ANIMATION {mode}`

---

### GET_STATUS

Retrieves complete clock state snapshot.

**Request**: `GET_STATUS\n`

**Response**: `STATUS TIME=<HH:MM:SS> MODE=<mode> BR=<brightness> NIGHT=<flag> NSTART=<hour> NEND=<hour> NDIM=<dim> PROFILE=<profile>\n`

| Field | Type | Values | Description |
|-------|------|--------|-------------|
| TIME | string | HH:MM:SS | Current displayed time |
| MODE | int | 0, 1, 2 | 0=startup, 1=normal, 2=top-of-hour |
| BR | int | 0-255 | Current brightness |
| NIGHT | int | 0, 1 | Night mode currently active |
| NSTART | int | 0-23 | Night mode start hour |
| NEND | int | 0-23 | Night mode end hour |
| NDIM | int | 0-255 | Night mode dim value |
| PROFILE | int | 0, 1 | 0=FULL, 1=MINIMAL |

**Example**:
```
→ GET_STATUS
← STATUS TIME=14:30:00 MODE=1 BR=180 NIGHT=0 NSTART=22 NEND=6 NDIM=128 PROFILE=0
```

**Web UI Mapping**: `GET /status` → `GET_STATUS`

---

### GET_TIME

Retrieves current displayed time.

**Request**: `GET_TIME\n`

**Response**: `TIME <HH:MM:SS>\n`

**Example**:
```
→ GET_TIME
← TIME 14:30:00
```

**Web UI Mapping**: `GET /time` → `GET_TIME` (parsed to JSON)

---

### SET_TIME

Sets the RTC and display time (used by NTP sync).

**Request**: `SET_TIME <year> <month> <day> <hour> <minute> <second>\n`

| Parameter | Type | Range | Description |
|-----------|------|-------|-------------|
| year | int | 2000-2099 | 4-digit year |
| month | int | 1-12 | Month |
| day | int | 1-31 | Day of month |
| hour | int | 0-23 | Hour (24-hour format) |
| minute | int | 0-59 | Minute |
| second | int | 0-59 | Second |

**Response**: `OK\n` or `ERR BadArgs\n`

**Example**:
```
→ SET_TIME 2026 01 07 14 30 00
← OK
```

**Web UI Mapping**: `GET /sync` → NTP fetch → `SET_TIME {components}`

---

### PING

Connectivity check with no side effects.

**Request**: `PING\n`

**Response**: `PONG\n`

**Example**:
```
→ PING
← PONG
```

**Web UI Mapping**: Health check, not exposed via HTTP

---

## Implementation Notes

### Non-Blocking Read Pattern

```cpp
String readSerialLine(unsigned long timeoutMs = 500) {
  String line = "";
  unsigned long start = millis();

  while (millis() - start < timeoutMs) {
    while (Serial.available()) {
      char c = Serial.read();
      if (c == '\n') {
        return line;
      }
      if (c != '\r') {
        line += c;
      }
    }
    yield();  // Allow WiFi stack to run
  }

  return "";  // Timeout, return empty string
}
```

### Command Sender Pattern

```cpp
String sendCommand(const String& cmd) {
  // Clear any pending input
  while (Serial.available()) Serial.read();

  // Send command
  Serial.println(cmd);

  // Wait for response
  return readSerialLine(500);
}
```

### Response Validation

```cpp
bool isSuccess(const String& response) {
  return response.startsWith("OK") ||
         response.startsWith("STATUS") ||
         response.startsWith("TIME") ||
         response == "PONG";
}

bool isError(const String& response) {
  return response.startsWith("ERR") || response.isEmpty();
}
```

## Error Handling

| Error Response | Cause | Recovery |
|----------------|-------|----------|
| `ERR BadArgs` | Invalid parameters | Validate input before sending |
| `ERR UnknownAnim` | Invalid animation mode | Use only FULL/MINIMAL/STARTUP_SLOT |
| `ERR NotArmed` | FIRE without ARM | Not applicable for web UI |
| Empty response | AVR not responding | Check UART connection, DIP switches |
| Timeout | Communication failure | Retry once, then report error to user |
