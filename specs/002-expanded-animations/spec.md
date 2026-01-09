# Feature Specification: Expanded Animation System

**Feature Branch**: `002-expanded-animations`
**Created**: 2026-01-08
**Status**: Draft
**Input**: User description: "Expanded Animation System - Add new animation profiles beyond FULL/MINIMAL, configurable animation timing via web UI, anti-cathode poisoning routine (digit cycling to prevent cathode deposits), crossfade digit transitions, custom animation sequences, and per-tube animation control. Integrate with existing ESP8266 web interface for configuration."

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Anti-Cathode Poisoning Protection (Priority: P1)

Clock owners want to prevent cathode poisoning (dark deposits on unused cathode elements) by periodically exercising all digits in each tube. This extends tube lifespan significantly.

**Why this priority**: Cathode poisoning is irreversible and shortens tube life. This is the highest-value feature for tube preservation - it protects the owner's investment in rare IN-17 tubes.

**Independent Test**: Enable anti-poisoning mode → observe all digits cycling through each tube during the configured interval → verify tubes show no dark spots after extended use.

**Acceptance Scenarios**:

1. **Given** anti-poisoning is enabled, **When** the configured interval elapses, **Then** the system cycles all 10 digits (0-9) through each tube sequentially
2. **Given** the clock is displaying time normally, **When** anti-poisoning activates, **Then** the routine completes within 10 seconds and returns to normal display
3. **Given** anti-poisoning is disabled, **When** the interval elapses, **Then** no digit cycling occurs

---

### User Story 2 - Configure Animation Timing (Priority: P2)

Clock owners want to adjust how fast animations play - some prefer quick snappy transitions, others prefer slower, more dramatic effects.

**Why this priority**: Timing preferences are highly personal and affect daily viewing enjoyment. This provides immediate customization value.

**Independent Test**: Open web UI → adjust animation speed slider → trigger a transition → observe the animation plays at the configured speed.

**Acceptance Scenarios**:

1. **Given** the animation timing is set to "Fast", **When** a digit transition occurs, **Then** the animation completes in under 500ms
2. **Given** the animation timing is set to "Slow", **When** a digit transition occurs, **Then** the animation completes in 2-3 seconds
3. **Given** timing is changed via web UI, **When** the next animation plays, **Then** it uses the new timing immediately

---

### User Story 3 - Expanded Animation Profiles (Priority: P3)

Clock owners want more animation choices beyond just FULL and MINIMAL - including options like "Subtle", "Dramatic", "Retro", and "Silent" to match their mood or environment.

**Why this priority**: Expands personalization beyond the binary choice, but existing FULL/MINIMAL covers most use cases.

**Independent Test**: Select a new profile from web UI → observe the clock behavior matches the profile description.

**Acceptance Scenarios**:

1. **Given** "Subtle" profile is selected, **When** the hour changes, **Then** only a brief fade transition occurs (no slot-machine effect)
2. **Given** "Dramatic" profile is selected, **When** startup occurs, **Then** an extended slot-machine animation with staggered timing plays
3. **Given** "Silent" profile is selected, **When** any time change occurs, **Then** no animation plays (instant digit change)
4. **Given** a profile is selected, **When** the clock reboots, **Then** the selected profile persists

---

### User Story 4 - Crossfade Digit Transitions (Priority: P4)

Clock owners want smooth fading between digits rather than abrupt changes, creating a more elegant visual effect during minute/hour changes.

**Why this priority**: Aesthetic enhancement that adds polish but requires more complex PWM control.

**Independent Test**: Enable crossfade mode → watch a minute change → observe the outgoing digit fades down while the incoming digit fades up simultaneously.

**Acceptance Scenarios**:

1. **Given** crossfade is enabled, **When** a digit changes, **Then** the old digit dims while the new digit brightens over 200-500ms
2. **Given** crossfade is enabled, **When** multiple digits change simultaneously (e.g., 9:59→10:00), **Then** all changing digits crossfade in sync
3. **Given** crossfade is disabled, **When** a digit changes, **Then** the change is instant (no fade)

---

### User Story 5 - Per-Tube Animation Control (Priority: P5)

Advanced users want to control animation behavior for individual tube positions - for example, making the hours tubes more dramatic while keeping minutes subtle.

**Why this priority**: Power-user feature that adds complexity but enables highly customized displays.

**Independent Test**: Configure hours tubes for "Dramatic" and minutes tubes for "Subtle" → observe different behavior during time changes.

**Acceptance Scenarios**:

1. **Given** hours tubes are set to "Dramatic", **When** the hour changes, **Then** only the hours tubes perform the full animation
2. **Given** seconds tube (if present) is set to "Silent", **When** seconds change, **Then** no animation occurs for that tube
3. **Given** different tube settings, **When** viewing the configuration UI, **Then** each tube position shows its current animation setting

---

### Edge Cases

- What happens when anti-poisoning triggers during a user-initiated animation?
  - The anti-poisoning routine waits for the current animation to complete
- How does the system handle animation during night mode (dimmed display)?
  - Animations respect the current brightness level; anti-poisoning uses minimum visible brightness
- What happens if animation timing is set extremely fast or slow?
  - System enforces minimum (100ms) and maximum (5s) bounds
- How do crossfade transitions work with anti-poisoning?
  - Anti-poisoning uses instant transitions (no crossfade) for efficiency

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: System MUST provide at least 5 animation profiles: Full, Minimal, Subtle, Dramatic, Silent
- **FR-002**: System MUST allow users to enable/disable anti-cathode poisoning via web interface
- **FR-003**: System MUST cycle all 10 digits through each tube during anti-poisoning routine
- **FR-004**: System MUST allow configuration of anti-poisoning interval (15 minutes to 24 hours)
- **FR-005**: System MUST provide animation speed control from 0.5x to 2x normal speed
- **FR-006**: System MUST support crossfade digit transitions as an optional mode
- **FR-007**: System MUST persist all animation settings across power cycles
- **FR-008**: System MUST expose animation configuration through the existing web interface
- **FR-009**: System MUST allow per-tube animation profile assignment for advanced users
- **FR-010**: System MUST complete anti-poisoning routine within 10 seconds
- **FR-011**: System MUST not interrupt anti-poisoning once started (runs to completion)
- **FR-012**: System MUST respect night mode brightness during all animations

### Key Entities

- **Animation Profile**: Named configuration defining startup, transition, and hourly animation behavior (e.g., Full, Minimal, Subtle)
- **Tube Position**: Logical position in the display (Hours-Tens, Hours-Units, Minutes-Tens, Minutes-Units, Seconds-Tens, Seconds-Units)
- **Animation Timing**: Speed multiplier and transition duration settings
- **Anti-Poisoning Config**: Enabled/disabled state, interval, and last-run timestamp

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Users can configure all animation settings within 2 minutes using the web interface
- **SC-002**: Anti-poisoning routine cycles all digits in under 10 seconds per activation
- **SC-003**: Animation timing changes take effect within 1 second of saving
- **SC-004**: 100% of configured settings persist correctly across power cycles
- **SC-005**: Crossfade transitions appear smooth with no visible flickering or stuttering
- **SC-006**: System operates within existing memory constraints (>15KB free heap)

## Assumptions

- The existing 6-tube display configuration (HH:MM:SS or HH:MM with 4 tubes) is used
- Anti-poisoning default interval is 1 hour (reasonable balance of tube health vs. distraction)
- Default animation speed is 1x (normal)
- Crossfade is disabled by default (preserves classic Nixie look)
- Per-tube control is exposed as an "Advanced" option to avoid overwhelming basic users
- Anti-poisoning runs at minimum visible brightness to minimize distraction

## Out of Scope

- Custom user-defined animation sequences (beyond selecting profiles)
- Sound/audio feedback during animations
- Integration with external triggers (motion sensors, etc.)
- Remote animation triggering via API (beyond web UI configuration)
