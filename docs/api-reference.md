# API Reference

Complete reference for controlling the Rothko Clock via serial commands and HTTP endpoints.

## Serial Command API

Line-based protocol over UART at 115200 baud, 8N1, newline-terminated.

### Time Commands

#### SET_TIME

Set the RTC and display time.

```
SET_TIME <year> <month> <day> <hour> <minute> <second>
```

| Parameter | Type | Range | Description |
|-----------|------|-------|-------------|
| year | int | 2000-2099 | 4-digit year |
| month | int | 1-12 | Month |
| day | int | 1-31 | Day of month |
| hour | int | 0-23 | Hour (24-hour format) |
| minute | int | 0-59 | Minute |
| second | int | 0-59 | Second |

**Example**:
```
SET_TIME 2026 01 07 14 30 00
```

**Responses**:
- `OK` - Time set successfully
- `ERR BadArgs` - Invalid arguments

---

#### GET_TIME

Get the current displayed time.

```
GET_TIME
```

**Response**:
```
TIME 14:30:00
```

---

### Brightness Commands

#### SET_BRIGHTNESS

Set the display brightness. Night mode will scale this value.

```
SET_BRIGHTNESS <value>
```

| Parameter | Type | Range | Description |
|-----------|------|-------|-------------|
| value | int | 0-255 | Brightness level (0=off, 255=max) |

**Example**:
```
SET_BRIGHTNESS 180
```

**Response**: `OK`

**Behavior**:
- Updates `userBrightness` (persistent setting)
- Recomputes `baseBrightness` based on current night mode state
- Night mode applies a multiplier, never overrides this value

---

### Night Mode Commands

#### SET_NIGHT_MODE

Configure automatic night dimming.

```
SET_NIGHT_MODE <startHour> <endHour> <dim>
```

| Parameter | Type | Range | Description |
|-----------|------|-------|-------------|
| startHour | int | 0-23 | Hour when night mode activates |
| endHour | int | 0-23 | Hour when night mode deactivates |
| dim | int | 0-255 | Brightness multiplier (0=off, 255=no dimming) |

**Example** (dim to 50% from 10PM to 6AM):
```
SET_NIGHT_MODE 22 6 128
```

**Responses**:
- `OK` - Configuration updated
- `ERR BadArgs` - Invalid arguments

**Behavior**:
- Supports time windows crossing midnight (e.g., 22-6)
- `dim` is a multiplier: `baseBrightness = userBrightness * dim / 255`
- Setting `dim=0` effectively turns tubes off during night hours
- Setting `dim=255` disables night dimming

---

### Animation Commands

#### SET_ANIMATION

Set animation profile or trigger animations.

```
SET_ANIMATION <mode>
```

| Mode | Description |
|------|-------------|
| `FULL` | All animations enabled (startup, transitions, top-of-hour) |
| `MINIMAL` | Reduced animations for quieter display |
| `STARTUP_SLOT` | Trigger the startup slot-machine animation |

**Example**:
```
SET_ANIMATION FULL
```

**Responses**:
- `OK` - Mode accepted
- `ERR UnknownAnim` - Invalid animation mode

---

### Status Commands

#### GET_STATUS

Get complete system state snapshot.

```
GET_STATUS
```

**Response Format**:
```
STATUS TIME=14:30:00 MODE=1 BR=180 NIGHT=0 NSTART=22 NEND=6 NDIM=128 PROFILE=0
```

| Field | Type | Description |
|-------|------|-------------|
| TIME | HH:MM:SS | Current displayed time |
| MODE | int | Display mode (0=startup, 1=normal, 2=top-of-hour) |
| BR | int | Current brightness (0-255) |
| NIGHT | int | Night mode active flag (0/1) |
| NSTART | int | Night mode start hour |
| NEND | int | Night mode end hour |
| NDIM | int | Night mode dim value |
| PROFILE | int | Animation profile (0=full, 1=minimal) |

---

#### PING

Connectivity check with no side effects.

```
PING
```

**Response**: `PONG`

---

### RTC Sync Commands

#### ARM / FIRE

Two-step manual RTC sync to firmware compile time. Useful for precise initial time setting.

**Step 1 - Arm**:
```
ARM
```
**Response**: `OK ARM`

**Step 2 - Fire** (at the exact second):
```
FIRE
```
**Responses**:
- `OK FIRE Setting RTC to compile time...` then `OK FIRE DONE`
- `ERR NotArmed` - Must ARM first

**Workflow**:
1. Compile and upload firmware
2. Note the compile time
3. Send `ARM`
4. Wait until clock shows compile time
5. Send `FIRE` at that exact second

---

## HTTP API

REST endpoints exposed by ESP8266 on port 80.

### GET /status

Returns raw AVR status.

**Request**:
```http
GET /status HTTP/1.1
Host: 192.168.x.x
```

**Response**:
```
STATUS TIME=14:30:00 MODE=1 BR=180 NIGHT=0 NSTART=22 NEND=6 NDIM=128 PROFILE=0
```

---

### GET /sync

Force NTP time synchronization and update AVR.

**Request**:
```http
GET /sync HTTP/1.1
Host: 192.168.x.x
```

**Response**:
```
Time synced: SET_TIME 2026 01 07 14 30 00
OK
```

---

### GET /time

Get current time as JSON.

**Request**:
```http
GET /time HTTP/1.1
Host: 192.168.x.x
```

**Response**:
```json
{
  "hour": 14,
  "minute": 30,
  "second": 0
}
```

---

### POST /brightness

Set display brightness.

**Request**:
```http
POST /brightness HTTP/1.1
Host: 192.168.x.x
Content-Type: application/json

{"value": 180}
```

**Response**:
```json
{
  "status": "OK",
  "value": 180
}
```

---

### POST /nightmode

Configure night mode.

**Request**:
```http
POST /nightmode HTTP/1.1
Host: 192.168.x.x
Content-Type: application/json

{
  "startHour": 22,
  "endHour": 6,
  "dim": 128
}
```

**Response**:
```json
{
  "status": "OK",
  "startHour": 22,
  "endHour": 6,
  "dim": 128
}
```

---

### POST /animation

Set animation profile.

**Request**:
```http
POST /animation HTTP/1.1
Host: 192.168.x.x
Content-Type: application/json

{"mode": "FULL"}
```

**Response**:
```json
{
  "status": "OK",
  "mode": "FULL"
}
```

---

### OTA Firmware Update

#### GET /update

Returns the firmware update page with upload form and progress display.

**Request**:
```http
GET /update HTTP/1.1
Host: 192.168.x.x
```

**Response**: HTML page with firmware upload form

---

#### GET /update/status

Get firmware version and update status.

**Request**:
```http
GET /update/status HTTP/1.1
Host: 192.168.x.x
```

**Response**:
```json
{
  "version": "1.0.0",
  "buildDate": "Jan  7 2026 14:30:00",
  "state": 0,
  "progress": 0,
  "freeSpace": 524288,
  "sketchSize": 417624,
  "freeHeap": 32000
}
```

| Field | Type | Description |
|-------|------|-------------|
| version | string | Firmware version (semantic) |
| buildDate | string | Build timestamp |
| state | int | OTA state (0=idle, 1=in progress, 2=success, 3=error) |
| progress | int | Upload progress 0-100% |
| freeSpace | int | Available flash for OTA (bytes) |
| sketchSize | int | Current sketch size (bytes) |
| freeHeap | int | Free RAM (bytes) |
| error | string | Error message (only present if state=3) |

---

#### POST /update

Upload firmware binary.

**Request**:
```http
POST /update HTTP/1.1
Host: 192.168.x.x
Content-Type: multipart/form-data

[firmware.bin file data]
```

**Response** (on success):
```json
{
  "success": true,
  "message": "Update successful. Rebooting..."
}
```

**Response** (on error):
```json
{
  "success": false,
  "error": "Invalid firmware file"
}
```

**Notes**:
- Firmware must be a valid ESP8266 binary (magic byte 0xE9)
- Maximum size limited by available flash (~500KB for 1MB flash, ~1MB for 4MB flash)
- Device will automatically reboot after successful update
- Progress updates available via `/update/status` during upload

---

#### ArduinoOTA Network Updates

The clock also supports ArduinoOTA for IDE-based updates.

**Default Settings**:
- Hostname: `RothkoClock-XXXX` (where XXXX is last 4 hex digits of MAC)
- Port: 8266 (standard ArduinoOTA)
- Password: None (unauthenticated)

**PlatformIO Upload**:
```bash
pio run -t upload --upload-port 192.168.x.x
```

**Arduino IDE**:
1. Select Tools → Port → Network Ports → RothkoClock-XXXX
2. Click Upload

---

### System Endpoints

#### GET /health

Get comprehensive system health and diagnostics.

**Request**:
```http
GET /health HTTP/1.1
Host: 192.168.x.x
```

**Response**:
```json
{
  "heap": {
    "free": 32000,
    "fragmentation": 5,
    "maxFreeBlock": 28000
  },
  "flash": {
    "size": 4194304,
    "speed": 40000000,
    "freeSketch": 524288,
    "sketchSize": 420000
  },
  "system": {
    "chipId": "a1b2c3",
    "cpuFreq": 80,
    "resetReason": "Software/System restart",
    "uptime": 3600
  },
  "wifi": {
    "connected": true,
    "rssi": -65,
    "ssid": "MyNetwork",
    "ip": "192.168.1.100",
    "apClients": 0
  },
  "firmware": {
    "version": "1.0.0",
    "buildDate": "Jan  7 2026 14:30:00"
  }
}
```

---

#### GET /sync

Synchronize time via NTP (requires WiFi connection).

**Request**:
```http
GET /sync HTTP/1.1
Host: 192.168.x.x
```

**Response** (success):
```json
{
  "synced": true,
  "time": {
    "year": 2026,
    "month": 1,
    "day": 7,
    "hour": 14,
    "minute": 30,
    "second": 0
  },
  "avrResponse": "OK"
}
```

**Response** (error - not connected):
```json
{
  "error": "Not connected to WiFi"
}
```

---

#### POST /reset

Factory reset - clears all configuration and WiFi credentials.

**Request**:
```http
POST /reset HTTP/1.1
Host: 192.168.x.x
```

**Response**:
```json
{
  "ok": "Factory reset complete. Rebooting..."
}
```

**Warning**: This will:
- Reset all settings to defaults
- Clear stored WiFi credentials
- Reboot the device

---

## OTA Partition Requirements

### Flash Layout (ESP-12E/F with 4MB flash)

| Partition | Start | Size | Description |
|-----------|-------|------|-------------|
| Boot | 0x00000 | 4KB | Bootloader (eboot) |
| Sketch | 0x01000 | ~1MB | Main application |
| OTA | 0x101000 | ~1MB | OTA staging area |
| SPIFFS/LittleFS | 0x200000 | 1MB | File system |
| EEPROM | 0x3FB000 | 4KB | Emulated EEPROM |
| WiFi Config | 0x3FC000 | 16KB | WiFi settings |

### Important Notes

1. **Dual-Bank OTA**: ESP8266 uses a ping-pong scheme where new firmware is written to the inactive bank, then activated on reboot.

2. **Size Limit**: Maximum firmware size is approximately half of available flash minus file system. For 4MB flash with 1MB SPIFFS, max sketch is ~1MB.

3. **Validation**: Firmware is validated before flashing:
   - Magic byte check (0xE9 for ESP8266)
   - Size check (must fit in available space)
   - CRC verification on completion

4. **Rollback**: If OTA update fails mid-stream, the old firmware remains active.

5. **Power Safety**: Complete power loss during OTA can brick the device. Use wired power during updates.

---

## Quick Reference

### Serial Commands Summary

| Command | Example | Description |
|---------|---------|-------------|
| `SET_TIME` | `SET_TIME 2026 01 07 14 30 00` | Set date/time |
| `GET_TIME` | `GET_TIME` | Get current time |
| `SET_BRIGHTNESS` | `SET_BRIGHTNESS 180` | Set brightness 0-255 |
| `SET_NIGHT_MODE` | `SET_NIGHT_MODE 22 6 128` | Configure night dimming |
| `SET_ANIMATION` | `SET_ANIMATION FULL` | Set animation profile |
| `GET_STATUS` | `GET_STATUS` | Get full state |
| `PING` | `PING` | Connectivity test |
| `ARM` | `ARM` | Arm RTC sync |
| `FIRE` | `FIRE` | Execute armed RTC sync |

### HTTP Endpoints Summary

| Endpoint | Method | Description |
|----------|--------|-------------|
| `/status` | GET | Raw AVR status |
| `/sync` | GET | Force NTP sync |
| `/time` | GET | Current time (JSON) |
| `/brightness` | POST | Set brightness |
| `/nightmode` | POST | Configure night mode |
| `/animation` | POST | Set animation profile |
| `/update` | GET | Firmware update page |
| `/update` | POST | Upload firmware |
| `/update/status` | GET | OTA status (JSON) |
| `/wifi/status` | GET | WiFi connection status |
| `/wifi/scan` | GET | Scan available networks |
| `/wifi` | POST | Configure WiFi credentials |
| `/config` | GET | Full configuration |
| `/health` | GET | System diagnostics |
| `/sync` | GET | NTP time sync |
| `/reset` | POST | Factory reset |
| `/reboot` | POST | Reboot device |

### Curl Examples

```bash
# Get status
curl http://192.168.x.x/status

# Sync time
curl http://192.168.x.x/sync

# Set brightness to 75%
curl -X POST -H "Content-Type: application/json" \
  -d '{"value": 192}' http://192.168.x.x/brightness

# Configure night mode (10PM-6AM, 50% dim)
curl -X POST -H "Content-Type: application/json" \
  -d '{"startHour": 22, "endHour": 6, "dim": 128}' \
  http://192.168.x.x/nightmode

# Enable full animations
curl -X POST -H "Content-Type: application/json" \
  -d '{"mode": "FULL"}' http://192.168.x.x/animation

# Check firmware version
curl http://192.168.x.x/update/status

# Upload firmware (replace firmware.bin with actual file)
curl -X POST -F "firmware=@.pio/build/esp8266/firmware.bin" \
  http://192.168.x.x/update

# Check WiFi status
curl http://192.168.x.x/wifi/status

# Scan for networks
curl http://192.168.x.x/wifi/scan

# Configure WiFi
curl -X POST -H "Content-Type: application/json" \
  -d '{"ssid": "MyNetwork", "password": "mypassword"}' \
  http://192.168.x.x/wifi

# Reboot device
curl -X POST http://192.168.x.x/reboot

# Check system health
curl http://192.168.x.x/health

# Sync time from NTP
curl http://192.168.x.x/sync

# Factory reset (WARNING: clears all settings)
curl -X POST http://192.168.x.x/reset
```
