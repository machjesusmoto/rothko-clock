# Quickstart: Expanded Animation System

**Feature**: 002-expanded-animations
**Date**: 2026-01-08

## Prerequisites

- PlatformIO CLI or VS Code with PlatformIO extension
- USB cable for flashing
- Mega+WiFi R3 board with DIP switches accessible
- Working Phase 1 firmware (ESP responds to HTTP, AVR responds to serial)
- Clock connected to WiFi (or accessible via AP mode at 192.168.4.1)

## Development Setup

### 1. Branch and Dependencies

```bash
# Checkout feature branch
cd rothko-clock
git checkout 002-expanded-animations

# No new dependencies required - using existing ArduinoJson
```

### 2. Flash Order

Follow the standard flash procedure from 001-web-ui-config:

1. **Flash AVR** (DIP: 1-2 ON, 3-7 OFF for Mega mode)
   ```bash
   cd rothko-clock
   pio run --target upload
   ```

2. **Verify AVR** via USB serial
   ```
   > PING
   < PONG
   > GET_ANIM_STATUS
   < ANIM PROFILE=0 SPEED=100 CROSSFADE=0 POISON=1 PINTERVAL=60 PRUNNING=0 TUBES=5,5,5,5,5,5
   ```

3. **Flash ESP** (DIP: 1-4 OFF, 5-7 ON for ESP flash mode)
   ```bash
   cd esp8266
   pio run --target upload
   pio run --target uploadfs
   ```

4. **Return to normal operation** (DIP: 1-2 ON, 3-7 OFF)

## Testing

### Serial Command Tests (AVR Direct)

Connect USB, open serial monitor at 115200 baud:

```bash
# Test new animation profiles
> SET_ANIM_PROFILE SUBTLE
< OK

> SET_ANIM_PROFILE DRAMATIC
< OK

> SET_ANIM_PROFILE INVALID
< ERR UnknownProfile

# Test speed control
> SET_ANIM_SPEED 150
< OK

> SET_ANIM_SPEED 300
< ERR OutOfRange

# Test crossfade
> SET_CROSSFADE 1
< OK

# Test anti-poisoning config
> SET_ANTI_POISON 1 30
< OK

# Test manual trigger
> TRIGGER_ANTI_POISON
< OK
# Observe: All digits should cycle on each tube

# Test per-tube profiles
> SET_TUBE_PROFILE 4 SUBTLE
< OK

> SET_TUBE_PROFILE 5 SUBTLE
< OK

# Verify full status
> GET_ANIM_STATUS
< ANIM PROFILE=3 SPEED=150 CROSSFADE=1 POISON=1 PINTERVAL=30 PRUNNING=0 TUBES=5,5,5,5,2,2
```

### HTTP API Tests (ESP via curl)

Set clock IP:
```bash
export CLOCK_IP="192.168.1.100"  # Or 192.168.4.1 for AP mode
```

#### Test Animation Profile Endpoints

```bash
# Get current animation config
curl -s http://$CLOCK_IP/animation/profile | jq .

# Set global profile to DRAMATIC
curl -s -X POST -H "Content-Type: application/json" \
  -d '{"profile": "DRAMATIC"}' \
  http://$CLOCK_IP/animation/profile | jq .

# Set animation speed to 1.5x
curl -s -X POST -H "Content-Type: application/json" \
  -d '{"speed": 150}' \
  http://$CLOCK_IP/animation/speed | jq .

# Enable crossfade
curl -s -X POST -H "Content-Type: application/json" \
  -d '{"enabled": true}' \
  http://$CLOCK_IP/animation/crossfade | jq .
```

#### Test Per-Tube Profiles

```bash
# Set seconds tubes (4, 5) to SUBTLE
curl -s -X POST -H "Content-Type: application/json" \
  -d '{"profile": "SUBTLE"}' \
  http://$CLOCK_IP/animation/tube/4 | jq .

curl -s -X POST -H "Content-Type: application/json" \
  -d '{"profile": "SUBTLE"}' \
  http://$CLOCK_IP/animation/tube/5 | jq .

# Reset to global
curl -s -X POST -H "Content-Type: application/json" \
  -d '{"profile": "GLOBAL"}' \
  http://$CLOCK_IP/animation/tube/4 | jq .
```

#### Test Anti-Poisoning

```bash
# Get anti-poison config
curl -s http://$CLOCK_IP/antipoison | jq .

# Configure: enable with 2-hour interval
curl -s -X POST -H "Content-Type: application/json" \
  -d '{"enabled": true, "intervalMinutes": 120}' \
  http://$CLOCK_IP/antipoison | jq .

# Manually trigger
curl -s -X POST http://$CLOCK_IP/antipoison/trigger | jq .
# Watch clock: all digits should cycle through each tube
```

#### Get Full Animation Status

```bash
curl -s http://$CLOCK_IP/animation/status | jq .
```

Expected response:
```json
{
  "profile": "DRAMATIC",
  "speed": 150,
  "crossfadeEnabled": true,
  "antiPoisonEnabled": true,
  "antiPoisonInterval": 120,
  "antiPoisonRunning": false,
  "tubeProfiles": ["GLOBAL", "GLOBAL", "GLOBAL", "GLOBAL", "SUBTLE", "SUBTLE"]
}
```

### Integration Test Script

Run the full integration test:

```bash
./tests/integration/test_avr_esp.sh
```

The script will include animation-specific tests after implementation.

## Visual Verification

### Animation Profiles

| Profile | Startup Behavior | Hour Change | Digit Transition |
|---------|-----------------|-------------|------------------|
| FULL | 3s slot-machine | 2s spin effect | Quick spin + crossfade |
| MINIMAL | 1s quick spin | 0.5s brief spin | Fast switch |
| SUBTLE | No animation | No animation | Smooth 400ms fade |
| DRAMATIC | 5s extended spin | 3s dramatic effect | Slow spin + fade |
| SILENT | Instant display | No animation | Instant change |

### Anti-Poisoning Routine

When triggered:
1. Each tube cycles digits 0→9 sequentially
2. Duration per tube: ~1 second
3. Total duration: ~6 seconds (6 tubes)
4. Uses minimum visible brightness
5. Returns to normal display after completion

### Crossfade Transition

When enabled:
1. Old digit fades from 100% to 0%
2. New digit simultaneously fades from 0% to 100%
3. Duration: ~200-500ms depending on profile
4. Both digits visible briefly during overlap

## Troubleshooting

| Symptom | Cause | Solution |
|---------|-------|----------|
| ERR UnknownProfile | Typo in profile name | Use exact names: FULL, MINIMAL, SUBTLE, DRAMATIC, SILENT |
| Anti-poison not running | disabled | Check `enabled: true` in config |
| Crossfade looks instant | Profile uses instant | Profiles MINIMAL and SILENT don't crossfade |
| Animation too fast/slow | Speed setting | Verify speed is 50-200 (100 = normal) |
| Per-tube setting not working | GLOBAL override | Set individual profile, not "GLOBAL" |
| HTTP endpoint 404 | ESP not updated | Re-flash ESP firmware |

## Config Persistence Check

1. Configure settings via HTTP
2. Power cycle the clock
3. Verify settings restored:
   ```bash
   curl -s http://$CLOCK_IP/animation/status | jq .
   ```

Settings should persist: profile, speed, crossfade, anti-poison config, per-tube profiles.

## Next Steps

After quickstart verification:

1. Run `/speckit.tasks` to generate implementation task list
2. Implement in user story priority order (P1→P5)
3. Run integration tests after each user story
4. Update `nixie-clock.spec.yaml` with new commands before implementation
