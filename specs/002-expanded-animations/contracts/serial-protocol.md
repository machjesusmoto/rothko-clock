# Serial Protocol Extensions: Expanded Animation System

**Feature**: 002-expanded-animations
**Date**: 2026-01-08
**Extends**: `nixie-clock.spec.yaml` protocol definitions

## Overview

These commands extend the existing AVR serial protocol for animation configuration.
All commands follow the existing pattern: `<VERB> [ARGS...]\n` with `OK` or `ERR` responses.

---

## New Commands

### SET_ANIM_PROFILE

Set the global animation profile.

**Syntax**: `SET_ANIM_PROFILE <profile>`

**Arguments**:
| Name | Type | Values | Description |
|------|------|--------|-------------|
| profile | enum | FULL, MINIMAL, SUBTLE, DRAMATIC, SILENT | Profile name |

**Responses**:
- `OK` - Profile updated successfully
- `ERR UnknownProfile` - Invalid profile name

**Example**:
```
> SET_ANIM_PROFILE DRAMATIC
< OK
```

---

### SET_ANIM_SPEED

Set animation speed multiplier as percentage.

**Syntax**: `SET_ANIM_SPEED <percent>`

**Arguments**:
| Name | Type | Range | Description |
|------|------|-------|-------------|
| percent | int | 50-200 | Speed percentage (100 = normal) |

**Responses**:
- `OK` - Speed updated successfully
- `ERR OutOfRange` - Value outside 50-200

**Example**:
```
> SET_ANIM_SPEED 150
< OK
```

**Behavior**:
- 50 = 0.5x (animations take 2x longer)
- 100 = 1x (normal speed)
- 200 = 2x (animations complete in half time)

---

### SET_CROSSFADE

Enable or disable crossfade digit transitions.

**Syntax**: `SET_CROSSFADE <enable>`

**Arguments**:
| Name | Type | Values | Description |
|------|------|--------|-------------|
| enable | int | 0, 1 | 0=disable, 1=enable |

**Responses**:
- `OK` - Setting updated

**Example**:
```
> SET_CROSSFADE 1
< OK
```

---

### SET_ANTI_POISON

Configure anti-cathode poisoning routine.

**Syntax**: `SET_ANTI_POISON <enable> <intervalMinutes>`

**Arguments**:
| Name | Type | Range | Description |
|------|------|-------|-------------|
| enable | int | 0, 1 | 0=disable, 1=enable |
| intervalMinutes | int | 15-1440 | Minutes between runs |

**Responses**:
- `OK` - Configuration updated
- `ERR OutOfRange` - Interval outside 15-1440

**Example**:
```
> SET_ANTI_POISON 1 60
< OK
```

---

### TRIGGER_ANTI_POISON

Manually trigger the anti-poisoning routine immediately.

**Syntax**: `TRIGGER_ANTI_POISON`

**Arguments**: None

**Responses**:
- `OK` - Routine started
- `ERR AlreadyRunning` - Routine is already in progress

**Example**:
```
> TRIGGER_ANTI_POISON
< OK
```

**Behavior**:
- Starts digit cycling on all tubes immediately
- Respects current brightness level (uses minimum visible if in night mode)
- Completes within 10 seconds
- Does not interrupt current animation (waits for completion)

---

### SET_TUBE_PROFILE

Set animation profile for a specific tube position.

**Syntax**: `SET_TUBE_PROFILE <tubeIndex> <profile>`

**Arguments**:
| Name | Type | Range/Values | Description |
|------|------|--------------|-------------|
| tubeIndex | int | 0-5 | Tube position |
| profile | string | FULL, MINIMAL, SUBTLE, DRAMATIC, SILENT, GLOBAL | Profile or GLOBAL |

**Tube Index Mapping**:
| Index | Position | Label |
|-------|----------|-------|
| 0 | Hours Tens | H10 |
| 1 | Hours Units | H1 |
| 2 | Minutes Tens | M10 |
| 3 | Minutes Units | M1 |
| 4 | Seconds Tens | S10 |
| 5 | Seconds Units | S1 |

**Responses**:
- `OK` - Tube profile updated
- `ERR BadTube` - Invalid tube index
- `ERR UnknownProfile` - Invalid profile name

**Example**:
```
> SET_TUBE_PROFILE 4 SUBTLE
< OK
```

---

### GET_ANIM_STATUS

Get complete animation system status.

**Syntax**: `GET_ANIM_STATUS`

**Arguments**: None

**Response Format**:
```
ANIM PROFILE=<p> SPEED=<s> CROSSFADE=<c> POISON=<e> PINTERVAL=<i> PRUNNING=<r> TUBES=<t0>,<t1>,<t2>,<t3>,<t4>,<t5>
```

**Response Fields**:
| Field | Type | Description |
|-------|------|-------------|
| PROFILE | int | Global profile (0=FULL, 1=MINIMAL, 2=SUBTLE, 3=DRAMATIC, 4=SILENT) |
| SPEED | int | Speed percentage (50-200) |
| CROSSFADE | int | 0=disabled, 1=enabled |
| POISON | int | Anti-poison enabled (0/1) |
| PINTERVAL | int | Anti-poison interval in minutes |
| PRUNNING | int | Anti-poison currently running (0/1) |
| TUBES | string | Comma-separated tube profiles (0-4 or 5 for GLOBAL) |

**Example**:
```
> GET_ANIM_STATUS
< ANIM PROFILE=0 SPEED=100 CROSSFADE=0 POISON=1 PINTERVAL=60 PRUNNING=0 TUBES=5,5,5,5,2,2
```

**Interpretation**: Global profile FULL, normal speed, crossfade off, anti-poison enabled every 60 min (not running), tubes 0-3 use GLOBAL, tubes 4-5 use SUBTLE.

---

## Extended GET_STATUS

The existing `GET_STATUS` command response is extended:

**Old Format**:
```
STATUS TIME=<H>:<M>:<S> MODE=<m> BR=<b> NIGHT=<n> NSTART=<ns> NEND=<ne> NDIM=<nd> PROFILE=<p>
```

**New Format** (backward compatible):
```
STATUS TIME=<H>:<M>:<S> MODE=<m> BR=<b> NIGHT=<n> NSTART=<ns> NEND=<ne> NDIM=<nd> PROFILE=<p> SPEED=<s> XFADE=<x> POISON=<e>
```

**New Fields**:
| Field | Type | Description |
|-------|------|-------------|
| SPEED | int | Animation speed percentage |
| XFADE | int | Crossfade enabled (0/1) |
| POISON | int | Anti-poison enabled (0/1) |

---

## Updated SET_ANIMATION

The existing `SET_ANIMATION` command is **extended** to support new profiles:

**Old Values**: STARTUP_SLOT, MINIMAL, FULL
**New Values**: STARTUP_SLOT, MINIMAL, FULL, SUBTLE, DRAMATIC, SILENT

**Example**:
```
> SET_ANIMATION SUBTLE
< OK
```

**Note**: `STARTUP_SLOT` remains a special trigger for the startup animation, not a profile.

---

## Error Codes

| Code | Meaning |
|------|---------|
| `ERR BadArgs` | Malformed command or wrong number of arguments |
| `ERR OutOfRange` | Numeric argument outside valid range |
| `ERR UnknownProfile` | Invalid profile name |
| `ERR BadTube` | Invalid tube index (not 0-5) |
| `ERR AlreadyRunning` | Anti-poison routine already in progress |

---

## Command Summary Table

| Command | Arguments | Description |
|---------|-----------|-------------|
| `SET_ANIM_PROFILE` | `<profile>` | Set global animation profile |
| `SET_ANIM_SPEED` | `<percent>` | Set animation speed (50-200) |
| `SET_CROSSFADE` | `<0\|1>` | Enable/disable crossfade |
| `SET_ANTI_POISON` | `<0\|1> <interval>` | Configure anti-poisoning |
| `TRIGGER_ANTI_POISON` | - | Start anti-poisoning now |
| `SET_TUBE_PROFILE` | `<tube> <profile>` | Set per-tube profile |
| `GET_ANIM_STATUS` | - | Get animation system status |
