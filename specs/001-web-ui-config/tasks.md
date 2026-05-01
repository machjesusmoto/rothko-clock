# Tasks: Web UI + Configuration Layer

**Input**: Design documents from `/specs/001-web-ui-config/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/

**Tests**: Tests are NOT explicitly requested in this feature spec. Tasks focus on implementation with manual verification via curl scripts.

**Organization**: Tasks are grouped by user story to enable independent implementation and testing of each story.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no dependencies)
- **[Story]**: Which user story this task belongs to (e.g., US1, US2, US3)
- Include exact file paths in descriptions

## Path Conventions

- **Embedded firmware**: `esp8266/src/` for source, `esp8266/data/` for SPIFFS
- **Tests**: `tests/esp8266/curl/` for HTTP tests, `tests/integration/` for full stack
- Paths per plan.md project structure

---

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Project initialization, PlatformIO configuration, directory structure

- [ ] T001 Create ESP8266 project directory structure per plan.md in esp8266/
- [ ] T002 Create PlatformIO configuration with ESP8266 and ArduinoJson in esp8266/platformio.ini
- [ ] T003 [P] Create default config.json template in esp8266/data/config.json
- [ ] T004 [P] Create .gitignore for PlatformIO artifacts in esp8266/.gitignore

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Core infrastructure that MUST be complete before ANY user story can be implemented

**⚠️ CRITICAL**: No user story work can begin until this phase is complete

- [ ] T005 Implement ConfigManager header with load/save/defaults in esp8266/src/ConfigManager.h
- [ ] T006 Implement ConfigManager LittleFS operations in esp8266/src/ConfigManager.cpp
- [ ] T007 [P] Implement SerialBridge header with send/receive in esp8266/src/SerialBridge.h
- [ ] T008 [P] Implement SerialBridge non-blocking UART in esp8266/src/SerialBridge.cpp
- [ ] T009 Implement WebServer header with route registration in esp8266/src/WebServer.h
- [ ] T010 Implement WebServer core routing and CORS in esp8266/src/WebServer.cpp
- [ ] T011 Create main.cpp with setup/loop, WiFi init, component wiring in esp8266/src/main.cpp
- [ ] T012 Implement GET /status endpoint (proxies GET_STATUS) in esp8266/src/WebServer.cpp
- [ ] T013 Implement GET /config endpoint in esp8266/src/WebServer.cpp
- [ ] T014 [P] Create base CSS with mobile-first styles in esp8266/src/html/styles.css

**Checkpoint**: Foundation ready - ConfigManager loads config, SerialBridge talks to AVR, WebServer routes requests

---

## Phase 3: User Story 1 - Adjust Brightness (Priority: P1) 🎯 MVP

**Goal**: Users can adjust display brightness from web interface with real-time visual feedback

**Independent Test**: Open web UI → move brightness slider → observe Nixie tubes change brightness within 2 seconds

### Implementation for User Story 1

- [ ] T015 [US1] Add brightness field handling to ConfigManager in esp8266/src/ConfigManager.cpp
- [ ] T016 [US1] Implement SET_BRIGHTNESS command in SerialBridge in esp8266/src/SerialBridge.cpp
- [ ] T017 [US1] Implement POST /brightness endpoint with validation in esp8266/src/WebServer.cpp
- [ ] T018 [US1] Create brightness slider HTML component in esp8266/src/html/index.html
- [ ] T019 [US1] Add real-time brightness update JavaScript in esp8266/src/html/index.html
- [ ] T020 [US1] Add brightness persistence on slider release in esp8266/src/WebServer.cpp
- [ ] T021 [P] [US1] Create curl test script for brightness endpoint in tests/esp8266/curl/test_brightness.sh

**Checkpoint**: User Story 1 complete - brightness slider works end-to-end, persists across reboots

---

## Phase 4: User Story 2 - Configure Night Mode (Priority: P2)

**Goal**: Users can set automatic night dimming schedule with start/end hours and dim level

**Independent Test**: Set night mode 10PM-6AM at 50% → verify clock dims when time enters window

### Implementation for User Story 2

- [ ] T022 [US2] Add nightMode object handling to ConfigManager in esp8266/src/ConfigManager.cpp
- [ ] T023 [US2] Implement SET_NIGHT_MODE command in SerialBridge in esp8266/src/SerialBridge.cpp
- [ ] T024 [US2] Implement POST /nightmode endpoint with validation in esp8266/src/WebServer.cpp
- [ ] T025 [US2] Add night mode controls (start, end, dim) to index.html in esp8266/src/html/index.html
- [ ] T026 [US2] Add midnight-crossing validation logic in esp8266/src/WebServer.cpp
- [ ] T027 [US2] Sync night mode to AVR on config load in esp8266/src/main.cpp
- [ ] T028 [P] [US2] Create curl test script for nightmode endpoint in tests/esp8266/curl/test_nightmode.sh

**Checkpoint**: User Story 2 complete - night mode configurable, persists, syncs to AVR on boot

---

## Phase 5: User Story 3 - Select Animation Profile (Priority: P3)

**Goal**: Users can choose Full/Minimal animation profiles and trigger demo animation

**Independent Test**: Select "Minimal" → wait for top-of-hour → verify reduced animation; click Demo → see startup animation

### Implementation for User Story 3

- [ ] T029 [US3] Add animationProfile field to ConfigManager in esp8266/src/ConfigManager.cpp
- [ ] T030 [US3] Implement SET_ANIMATION command in SerialBridge in esp8266/src/SerialBridge.cpp
- [ ] T031 [US3] Implement POST /animation endpoint in esp8266/src/WebServer.cpp
- [ ] T032 [US3] Add animation radio buttons (Full/Minimal) to index.html in esp8266/src/html/index.html
- [ ] T033 [US3] Add Demo button with STARTUP_SLOT trigger in esp8266/src/html/index.html
- [ ] T034 [US3] Sync animation profile to AVR on config load in esp8266/src/main.cpp
- [ ] T035 [P] [US3] Create curl test script for animation endpoint in tests/esp8266/curl/test_animation.sh

**Checkpoint**: User Story 3 complete - animation profile selectable, demo works, persists across reboots

---

## Phase 6: User Story 4 - Initial WiFi Setup (Priority: P4)

**Goal**: New users can configure WiFi credentials via captive portal without USB connection

**Independent Test**: Power on with no credentials → connect phone to RothkoClock-XXXX → enter home WiFi → clock connects

### Implementation for User Story 4

- [ ] T036 [US4] Add wifi credentials handling to ConfigManager in esp8266/src/ConfigManager.cpp
- [ ] T037 [US4] Implement WiFi AP+STA mode initialization in esp8266/src/main.cpp
- [ ] T038 [US4] Generate unique AP name from MAC address in esp8266/src/main.cpp
- [ ] T039 [US4] Implement GET /wifi/scan endpoint in esp8266/src/WebServer.cpp
- [ ] T040 [US4] Implement GET /wifi status endpoint in esp8266/src/WebServer.cpp
- [ ] T041 [US4] Implement POST /wifi credentials endpoint in esp8266/src/WebServer.cpp
- [ ] T042 [US4] Create setup.html WiFi configuration page in esp8266/src/html/setup.html
- [ ] T043 [US4] Add network dropdown with scan results in esp8266/src/html/setup.html
- [ ] T044 [US4] Implement captive portal DNS redirect in esp8266/src/main.cpp
- [ ] T045 [US4] Add WiFi reconnection logic with event handlers in esp8266/src/main.cpp
- [ ] T046 [P] [US4] Create curl test script for wifi endpoints in tests/esp8266/curl/test_wifi.sh

**Checkpoint**: User Story 4 complete - first-time setup works via phone, credentials persist, auto-reconnects

---

## Phase 7: User Story 5 - Firmware Updates (Priority: P5)

**Goal**: Users can update firmware over WiFi without USB connection

**Independent Test**: Upload valid .bin file via web UI → see progress → clock reboots with new version

### Implementation for User Story 5

- [ ] T047 [US5] Create OTAManager header in esp8266/src/OTAManager.h
- [ ] T048 [US5] Implement OTAManager with ArduinoOTA in esp8266/src/OTAManager.cpp
- [ ] T049 [US5] Implement GET /update page endpoint in esp8266/src/WebServer.cpp
- [ ] T050 [US5] Implement POST /update firmware upload in esp8266/src/WebServer.cpp
- [ ] T051 [US5] Add firmware validation (magic bytes check) in esp8266/src/OTAManager.cpp
- [ ] T052 [US5] Create update.html with file upload and progress in esp8266/src/html/update.html
- [ ] T053 [US5] Add version display to web UI in esp8266/src/html/index.html
- [ ] T054 [US5] Wire OTAManager into main loop in esp8266/src/main.cpp
- [ ] T055 [P] [US5] Document OTA partition requirements in esp8266/README.md

**Checkpoint**: User Story 5 complete - OTA upload works, shows progress, validates files, survives bad uploads

---

## Phase 8: Polish & Cross-Cutting Concerns

**Purpose**: Improvements that affect multiple user stories

- [ ] T056 [P] Add factory reset POST /reset endpoint in esp8266/src/WebServer.cpp
- [ ] T057 [P] Add NTP time sync GET /sync endpoint in esp8266/src/WebServer.cpp
- [ ] T058 [P] Add heap monitoring and watchdog in esp8266/src/main.cpp
- [ ] T059 Compress HTML/CSS with gzip for PROGMEM in esp8266/src/html/
- [ ] T060 [P] Create ESP8266 component README in esp8266/README.md
- [ ] T061 Create integration test script in tests/integration/test_avr_esp.sh
- [ ] T062 Run quickstart.md validation checklist
- [ ] T063 Final memory usage audit (target >15KB free heap)

---

## Dependencies & Execution Order

### Phase Dependencies

- **Setup (Phase 1)**: No dependencies - can start immediately
- **Foundational (Phase 2)**: Depends on Setup completion - BLOCKS all user stories
- **User Stories (Phase 3-7)**: All depend on Foundational phase completion
  - User stories can proceed in priority order (P1 → P2 → P3 → P4 → P5)
  - Or in parallel if multiple developers available
- **Polish (Phase 8)**: Depends on all user stories being complete

### User Story Dependencies

| Story | Depends On | Independent Test |
|-------|------------|------------------|
| US1 (Brightness) | Phase 2 only | Slider → tubes change |
| US2 (Night Mode) | Phase 2 only | Config → auto-dim works |
| US3 (Animation) | Phase 2 only | Profile → behavior changes |
| US4 (WiFi Setup) | Phase 2 only | AP → configure → connects |
| US5 (OTA Update) | Phase 2 only | Upload → reboots with new FW |

**Note**: All user stories are independent after Phase 2. They share ConfigManager and SerialBridge but don't depend on each other's features.

### Within Each User Story

- ConfigManager fields before SerialBridge commands
- SerialBridge commands before WebServer endpoints
- WebServer endpoints before HTML/JS
- Core implementation before curl test scripts

### Parallel Opportunities

**Phase 1 (all parallel)**:
- T001, T002, T003, T004 can all run in parallel

**Phase 2 (partial parallel)**:
- T005-T006 (ConfigManager) sequential
- T007-T008 (SerialBridge) sequential, parallel with ConfigManager
- T009-T010 (WebServer) sequential, parallel with others
- T014 (CSS) parallel with all

**Within User Stories**:
- Curl test scripts [P] can be written in parallel with implementation
- Different user stories can be worked on by different developers simultaneously

---

## Parallel Example: User Story 1

```bash
# After Phase 2 complete, launch US1 implementation:

# Sequential chain (dependencies):
Task T015: ConfigManager brightness field
  ↓
Task T016: SerialBridge SET_BRIGHTNESS
  ↓
Task T017: WebServer POST /brightness
  ↓
Tasks T018-T020: HTML slider and persistence

# Parallel with implementation:
Task T021: curl test script (can write anytime)
```

---

## Implementation Strategy

### MVP First (User Story 1 Only)

1. Complete Phase 1: Setup (T001-T004)
2. Complete Phase 2: Foundational (T005-T014)
3. Complete Phase 3: User Story 1 - Brightness (T015-T021)
4. **STOP and VALIDATE**:
   - Flash firmware
   - Open web UI in browser
   - Move brightness slider
   - Verify tubes change brightness
   - Verify setting persists after reboot
5. **MVP READY** - Deploy/demo with basic brightness control

### Incremental Delivery

| Increment | Stories | Cumulative Value |
|-----------|---------|------------------|
| MVP | US1 | Remote brightness control |
| +Night Mode | US1+US2 | Automatic dimming |
| +Animation | US1+US2+US3 | Full display customization |
| +WiFi Setup | US1-US4 | Phone-based first-time setup |
| +OTA | US1-US5 | Complete wireless management |

### Estimated Task Distribution

| Phase | Tasks | Parallelizable |
|-------|-------|----------------|
| Setup | 4 | 4 (100%) |
| Foundational | 10 | 3 (30%) |
| US1 (P1) | 7 | 1 (14%) |
| US2 (P2) | 7 | 1 (14%) |
| US3 (P3) | 7 | 1 (14%) |
| US4 (P4) | 11 | 1 (9%) |
| US5 (P5) | 9 | 1 (11%) |
| Polish | 8 | 4 (50%) |
| **Total** | **63** | **16 (25%)** |

---

## Notes

- [P] tasks = different files, no dependencies on incomplete tasks
- [Story] label maps task to specific user story for traceability
- Each user story is independently completable and testable after Phase 2
- No explicit test tasks (tests not requested in spec)
- Curl scripts serve as manual verification tools
- Commit after each task or logical group
- Stop at any checkpoint to validate story independently
- Memory constraint: Monitor heap usage throughout (target >15KB free)
