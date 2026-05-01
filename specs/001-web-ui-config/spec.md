# Feature Specification: Web UI + Configuration Layer

**Feature Branch**: `001-web-ui-config`
**Created**: 2026-01-07
**Status**: Draft
**Input**: User description: "Phase 3: Web UI + Configuration Layer - SPIFFS config storage, web UI with brightness slider, animation selector, night mode config, REST endpoints for /brightness, /animation, /nightmode, /config, AP+STA dual mode WiFi, optional OTA updates"

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Adjust Brightness (Priority: P1)

As a clock owner, I want to adjust the display brightness from my phone or computer so that the clock is comfortable to view in any lighting condition without walking to the clock.

**Why this priority**: Brightness adjustment is the most frequently needed control. Users adjust brightness daily based on ambient light, and remote control eliminates the friction of physical interaction.

**Independent Test**: Can be fully tested by opening the web interface, moving the brightness slider, and observing the Nixie tube brightness change in real-time. Delivers immediate visual feedback and remote control value.

**Acceptance Scenarios**:

1. **Given** the clock is powered and connected to WiFi, **When** I open the clock's web address in a browser, **Then** I see a brightness slider showing the current brightness level.
2. **Given** I am viewing the web interface, **When** I drag the brightness slider to a new position, **Then** the Nixie tubes visibly change brightness within 1 second.
3. **Given** I have adjusted brightness, **When** I close the browser and reopen it later, **Then** the slider shows the brightness value I previously set (persisted).

---

### User Story 2 - Configure Night Mode (Priority: P2)

As a clock owner, I want to set up automatic night dimming so that the clock doesn't disturb my sleep with bright tubes at night, but is still readable in the morning.

**Why this priority**: Night mode is a set-once feature that significantly improves daily livability. Once configured, it operates automatically without further user interaction.

**Independent Test**: Can be fully tested by setting night mode hours and dim level, then verifying the clock dims automatically when the current time enters the night window.

**Acceptance Scenarios**:

1. **Given** I am on the web interface, **When** I navigate to night mode settings, **Then** I see controls for start hour, end hour, and dim level.
2. **Given** I set night mode from 10 PM to 6 AM with 50% brightness, **When** the clock time reaches 10 PM, **Then** the display dims to 50% of the current brightness setting.
3. **Given** night mode is active, **When** the clock time reaches 6 AM, **Then** the display returns to full configured brightness.
4. **Given** night mode crosses midnight (e.g., 10 PM to 6 AM), **When** I save the settings, **Then** the system correctly interprets this as spanning two calendar days.

---

### User Story 3 - Select Animation Profile (Priority: P3)

As a clock owner, I want to choose between full animations and minimal animations so that I can enjoy the visual effects or have a calmer display based on my preference.

**Why this priority**: Animation preference is a personal choice set during initial setup and rarely changed. It enhances the ownership experience but isn't essential for core functionality.

**Independent Test**: Can be fully tested by selecting each animation profile and observing the top-of-hour transition behavior change.

**Acceptance Scenarios**:

1. **Given** I am on the web interface, **When** I view animation settings, **Then** I see options for "Full" and "Minimal" animation profiles.
2. **Given** I select "Full" profile, **When** the top of the hour arrives, **Then** the display performs the full transition animation (fade/slide effects).
3. **Given** I select "Minimal" profile, **When** the top of the hour arrives, **Then** the display updates with reduced or no transition animation.
4. **Given** I am on the web interface, **When** I trigger the "Demo" button, **Then** the startup slot-machine animation plays regardless of current profile.

---

### User Story 4 - Initial WiFi Setup (Priority: P4)

As a new clock owner, I want to configure my WiFi credentials without connecting a computer via USB so that setup is simple and doesn't require technical knowledge.

**Why this priority**: First-time setup is critical for onboarding but happens only once per device. A smooth setup experience establishes user confidence.

**Independent Test**: Can be fully tested by powering on a clock with no saved WiFi credentials, connecting to its setup network from a phone, and entering home WiFi details.

**Acceptance Scenarios**:

1. **Given** the clock has no saved WiFi credentials, **When** I power it on, **Then** it creates its own WiFi network named "RothkoClock-XXXX" (where XXXX is unique).
2. **Given** I connect my phone to the clock's WiFi network, **When** I open a browser, **Then** I am automatically or easily directed to a setup page.
3. **Given** I am on the setup page, **When** I enter my home WiFi name and password and submit, **Then** the clock connects to my home network and the setup network disappears.
4. **Given** the clock is connected to home WiFi, **When** I need to reconfigure WiFi later, **Then** there is a way to trigger setup mode again (physical reset or web option).

---

### User Story 5 - Firmware Updates (Priority: P5)

As a clock owner, I want to update the clock's firmware over WiFi so that I can receive improvements and fixes without disassembling anything.

**Why this priority**: OTA updates are a maintenance feature used infrequently. While valuable for long-term ownership, it's optional and doesn't affect daily use.

**Independent Test**: Can be fully tested by uploading a new firmware file through the web interface and verifying the clock restarts with the new version.

**Acceptance Scenarios**:

1. **Given** I am on the web interface, **When** I navigate to the firmware section, **Then** I see the current firmware version and an option to upload a new firmware file.
2. **Given** I select a valid firmware file, **When** I confirm the upload, **Then** the system shows upload progress and warns not to power off.
3. **Given** the upload completes successfully, **When** the clock restarts, **Then** it runs the new firmware and displays the updated version.
4. **Given** I upload an invalid or corrupt firmware file, **When** the upload is attempted, **Then** the system rejects it with an error message and the clock continues running the previous firmware.

---

### Edge Cases

- **WiFi disconnection during use**: Changes made before disconnection are already applied; interface shows connection error until reconnected.
- **Invalid night mode configuration**: System rejects settings where start hour equals end hour, with a helpful error message.
- **Brightness set to 0**: Display turns off completely; this is allowed behavior for users who want the clock off temporarily.
- **OTA update interrupted**: System boots into previous working firmware; device remains operational.
- **Concurrent web access**: Last write wins; both users see current state on next refresh.
- **WiFi credentials with special characters**: System accepts passwords containing spaces, symbols, and unicode characters.

## Requirements *(mandatory)*

### Functional Requirements

**Configuration Storage**

- **FR-001**: System MUST persist all user settings (brightness, night mode, animation profile, WiFi credentials) across power cycles.
- **FR-002**: System MUST load saved settings automatically on power-up and apply them within 5 seconds of boot.
- **FR-003**: System MUST provide a way to reset all settings to factory defaults.

**Web Interface**

- **FR-004**: System MUST serve a web interface accessible from any modern browser on the local network.
- **FR-005**: Web interface MUST display current clock status (time, brightness, night mode state, animation profile).
- **FR-006**: Web interface MUST provide a brightness control with range 0-100% that updates the display in real-time.
- **FR-007**: Web interface MUST provide night mode configuration with start hour, end hour, and dim percentage.
- **FR-008**: Web interface MUST provide animation profile selection (Full/Minimal) and a demo trigger.
- **FR-009**: Web interface MUST work on mobile devices with touch-friendly controls.

**WiFi Connectivity**

- **FR-010**: System MUST operate in Access Point mode when no WiFi credentials are saved, creating a setup network.
- **FR-011**: System MUST operate in Station mode when valid WiFi credentials are saved, connecting to the home network.
- **FR-012**: System MUST support simultaneous AP+STA mode to allow reconfiguration while connected to home WiFi.
- **FR-013**: System MUST automatically reconnect to WiFi after temporary network outages.

**Firmware Updates (Optional)**

- **FR-014**: System SHOULD provide over-the-air firmware update capability via the web interface.
- **FR-015**: System MUST validate firmware files before applying updates.
- **FR-016**: System MUST NOT leave the device in an unusable state if an update fails.

### Key Entities

- **Configuration**: User preferences including brightness level (0-100%), night mode settings (start hour 0-23, end hour 0-23, dim level 0-100%), animation profile (Full/Minimal), and WiFi credentials (SSID, password).
- **Clock Status**: Current operational state including displayed time, active mode (normal/startup/top-of-hour), effective brightness, night mode active flag, WiFi connection state.
- **Firmware**: Version identifier and binary image for over-the-air updates.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Users can adjust brightness and see the change reflected on the clock within 2 seconds of interaction.
- **SC-002**: Users can complete initial WiFi setup (from power-on to connected) in under 3 minutes without documentation.
- **SC-003**: Settings persist correctly across 100 consecutive power cycles with no data loss.
- **SC-004**: Web interface loads and becomes interactive within 3 seconds on a typical home network.
- **SC-005**: Night mode activates within 60 seconds of the configured start time.
- **SC-006**: 90% of users can successfully configure all settings on first attempt without assistance.
- **SC-007**: OTA firmware update completes successfully for files up to 1MB within 2 minutes.
- **SC-008**: System recovers to operational state within 30 seconds after WiFi reconnection following a network outage.

## Assumptions

- Users have a smartphone or computer with WiFi capability and a modern web browser.
- Home WiFi networks use WPA2 security (standard for consumer networks).
- Clock will be positioned within reasonable range of the home WiFi router.
- Firmware updates will be provided as downloadable files; no automatic update checking is required.
- Single-user operation is acceptable; no authentication required for local network access.
- The existing AVR serial command API (SET_BRIGHTNESS, SET_NIGHT_MODE, SET_ANIMATION, GET_STATUS) is stable and available.
