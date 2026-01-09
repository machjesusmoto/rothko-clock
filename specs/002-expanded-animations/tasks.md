# Tasks: Expanded Animation System

**Input**: Design documents from `/specs/002-expanded-animations/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/

**Tests**: Not explicitly requested - implementation tasks only.

**Organization**: Tasks grouped by user story for independent implementation and testing.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no dependencies)
- **[Story]**: Which user story this task belongs to (US1-US5)
- Exact file paths included in descriptions

## Path Conventions

- **AVR Firmware**: `rothko-clock/src/` (existing PlatformIO project)
- **ESP8266 Firmware**: `esp8266/src/` (existing PlatformIO project)
- **Tests**: `tests/esp8266/curl/`, `tests/integration/`
- **Spec Updates**: `nixie-clock.spec.yaml`

---

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Protocol updates and shared data structures

- [ ] T001 Update `nixie-clock.spec.yaml` with new animation commands per `contracts/serial-protocol.md`
- [ ] T002 [P] Create `rothko-clock/src/AnimationTypes.h` with AnimProfile enum and ProfileTiming struct per `data-model.md`
- [ ] T003 [P] Extend `esp8266/src/ConfigManager.h` ClockConfig struct with animation fields per `data-model.md`

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Core animation infrastructure that all user stories depend on

**⚠️ CRITICAL**: No user story work can begin until this phase is complete

- [ ] T004 Create `rothko-clock/src/AnimationManager.h` with class declaration, profile array, speed variable per `research.md` Decision 1
- [ ] T005 Create `rothko-clock/src/AnimationManager.cpp` with constructor, profile lookup, applyProfile() method
- [ ] T006 Integrate AnimationManager into `rothko-clock/src/main.cpp` loop and initialization
- [ ] T007 [P] Implement SET_ANIM_PROFILE command handler in `rothko-clock/src/main.cpp` per `contracts/serial-protocol.md`
- [ ] T008 [P] Implement GET_ANIM_STATUS command handler in `rothko-clock/src/main.cpp` per `contracts/serial-protocol.md`
- [ ] T009 Extend `esp8266/src/ConfigManager.cpp` to load/save animation config fields per `data-model.md`
- [ ] T010 [P] Add setAnimationProfile() wrapper to `esp8266/src/SerialBridge.h` and `.cpp`
- [ ] T011 [P] Add getAnimationStatus() wrapper to `esp8266/src/SerialBridge.h` and `.cpp`
- [ ] T012 Implement GET `/animation/profile` endpoint in `esp8266/src/WebServer.cpp` per `contracts/http-api.yaml`
- [ ] T013 Implement POST `/animation/profile` endpoint in `esp8266/src/WebServer.cpp` per `contracts/http-api.yaml`
- [ ] T014 Implement GET `/animation/status` endpoint in `esp8266/src/WebServer.cpp` per `contracts/http-api.yaml`

**Checkpoint**: Foundation ready - verify AVR responds to GET_ANIM_STATUS and ESP serves /animation/status

---

## Phase 3: User Story 1 - Anti-Cathode Poisoning Protection (Priority: P1) 🎯 MVP

**Goal**: Protect tubes from cathode poisoning by periodically cycling all digits

**Independent Test**: Enable anti-poisoning → observe all digits cycling → verify completes in <10 seconds

### Implementation for User Story 1

- [ ] T015 [US1] Add AntiPoisonState struct and config to `rothko-clock/src/AnimationManager.h` per `data-model.md`
- [ ] T016 [US1] Implement anti-poison state machine in `rothko-clock/src/AnimationManager.cpp` per `research.md` Decision 2
- [ ] T017 [US1] Add checkAntiPoisonTrigger() method to `rothko-clock/src/AnimationManager.cpp` (called from main loop)
- [ ] T018 [US1] Add runAntiPoisonCycle() method with per-tube digit cycling per `spec.md` acceptance scenarios
- [ ] T019 [P] [US1] Implement SET_ANTI_POISON command handler in `rothko-clock/src/main.cpp` per `contracts/serial-protocol.md`
- [ ] T020 [P] [US1] Implement TRIGGER_ANTI_POISON command handler in `rothko-clock/src/main.cpp` per `contracts/serial-protocol.md`
- [ ] T021 [US1] Add antiPoison config fields to `esp8266/src/ConfigManager.h` and `.cpp` (enabled, intervalMinutes)
- [ ] T022 [P] [US1] Add setAntiPoison() wrapper to `esp8266/src/SerialBridge.h` and `.cpp`
- [ ] T023 [P] [US1] Add triggerAntiPoison() wrapper to `esp8266/src/SerialBridge.h` and `.cpp`
- [ ] T024 [US1] Implement GET `/antipoison` endpoint in `esp8266/src/WebServer.cpp` per `contracts/http-api.yaml`
- [ ] T025 [US1] Implement POST `/antipoison` endpoint in `esp8266/src/WebServer.cpp` per `contracts/http-api.yaml`
- [ ] T026 [US1] Implement POST `/antipoison/trigger` endpoint in `esp8266/src/WebServer.cpp` per `contracts/http-api.yaml`
- [ ] T027 [US1] Add anti-poison to GET_STATUS response extension in `rothko-clock/src/main.cpp` (POISON= field)

**Checkpoint**: Anti-poisoning routine functional - curl /antipoison/trigger and observe digit cycling

---

## Phase 4: User Story 2 - Configure Animation Timing (Priority: P2)

**Goal**: Allow users to adjust animation speed from 0.5x to 2x via web UI

**Independent Test**: Adjust speed slider → trigger transition → verify animation speed matches setting

### Implementation for User Story 2

- [ ] T028 [US2] Add animationSpeed variable (50-200) to `rothko-clock/src/AnimationManager.h`
- [ ] T029 [US2] Implement adjustedDuration() method using fixed-point math per `research.md` Decision 5
- [ ] T030 [US2] Apply speed multiplier to all animation timing in `rothko-clock/src/AnimationManager.cpp`
- [ ] T031 [P] [US2] Implement SET_ANIM_SPEED command handler in `rothko-clock/src/main.cpp` per `contracts/serial-protocol.md`
- [ ] T032 [US2] Add speed field to GET_ANIM_STATUS response in `rothko-clock/src/main.cpp`
- [ ] T033 [P] [US2] Add setAnimationSpeed() wrapper to `esp8266/src/SerialBridge.h` and `.cpp`
- [ ] T034 [US2] Implement POST `/animation/speed` endpoint in `esp8266/src/WebServer.cpp` per `contracts/http-api.yaml`
- [ ] T035 [US2] Add speed to /animation/profile GET response and config persistence

**Checkpoint**: Speed control functional - set speed to 200, verify animations complete in half time

---

## Phase 5: User Story 3 - Expanded Animation Profiles (Priority: P3)

**Goal**: Add SUBTLE, DRAMATIC, SILENT profiles beyond FULL/MINIMAL

**Independent Test**: Select new profile from web UI → observe behavior matches profile description

### Implementation for User Story 3

- [ ] T036 [US3] Add SUBTLE, DRAMATIC, SILENT to AnimProfile enum in `rothko-clock/src/AnimationTypes.h`
- [ ] T037 [US3] Define ProfileTiming defaults for new profiles per `data-model.md` profile table
- [ ] T038 [US3] Implement profile-specific behavior in startup animation per spec acceptance scenarios
- [ ] T039 [US3] Implement profile-specific behavior in hourly animation per spec acceptance scenarios
- [ ] T040 [US3] Implement profile-specific behavior in digit transitions per spec acceptance scenarios
- [ ] T041 [US3] Update SET_ANIMATION command to accept new profile names in `rothko-clock/src/main.cpp`
- [ ] T042 [US3] Verify profile persistence in ESP config.json and restore on startup

**Checkpoint**: All 5 profiles functional - cycle through each, verify distinct behaviors

---

## Phase 6: User Story 4 - Crossfade Digit Transitions (Priority: P4)

**Goal**: Smooth fading between digits during transitions

**Independent Test**: Enable crossfade → observe digit change → verify smooth fade without flicker

### Implementation for User Story 4

- [ ] T043 [US4] Add CrossfadeState struct per tube to `rothko-clock/src/AnimationManager.h` per `data-model.md`
- [ ] T044 [US4] Add crossfadeEnabled flag to AnimationManager class
- [ ] T045 [US4] Implement startCrossfade() method in `rothko-clock/src/AnimationManager.cpp` per `research.md` Decision 3
- [ ] T046 [US4] Implement updateCrossfade() method with linear brightness interpolation
- [ ] T047 [US4] Integrate crossfade updates into multiplex ISR blanking period in `rothko-clock/src/main.cpp`
- [ ] T048 [US4] Handle synchronized multi-digit crossfade (e.g., 9:59→10:00) per spec acceptance scenarios
- [ ] T049 [P] [US4] Implement SET_CROSSFADE command handler in `rothko-clock/src/main.cpp` per `contracts/serial-protocol.md`
- [ ] T050 [US4] Add XFADE field to GET_STATUS and GET_ANIM_STATUS responses
- [ ] T051 [P] [US4] Add setCrossfade() wrapper to `esp8266/src/SerialBridge.h` and `.cpp`
- [ ] T052 [US4] Implement POST `/animation/crossfade` endpoint in `esp8266/src/WebServer.cpp` per `contracts/http-api.yaml`
- [ ] T053 [US4] Verify crossfade respects profile enableCrossfade flag (SILENT/MINIMAL ignore)

**Checkpoint**: Crossfade functional - enable via curl, observe smooth transitions at minute change

---

## Phase 7: User Story 5 - Per-Tube Animation Control (Priority: P5)

**Goal**: Allow different animation profiles for individual tube positions

**Independent Test**: Set hours to DRAMATIC, minutes to SUBTLE → observe different behaviors during transitions

### Implementation for User Story 5

- [ ] T054 [US5] Add tubeProfiles[6] array to `rothko-clock/src/AnimationManager.h` per `data-model.md`
- [ ] T055 [US5] Implement getEffectiveProfile(tubeIndex) method with GLOBAL fallback per `research.md` Decision 4
- [ ] T056 [US5] Update animation logic to use per-tube profile in `rothko-clock/src/AnimationManager.cpp`
- [ ] T057 [P] [US5] Implement SET_TUBE_PROFILE command handler in `rothko-clock/src/main.cpp` per `contracts/serial-protocol.md`
- [ ] T058 [US5] Add TUBES= field to GET_ANIM_STATUS response with comma-separated profile indices
- [ ] T059 [US5] Add tubeProfiles array to `esp8266/src/ConfigManager.h` and `.cpp`
- [ ] T060 [P] [US5] Add setTubeProfile() wrapper to `esp8266/src/SerialBridge.h` and `.cpp`
- [ ] T061 [US5] Implement POST `/animation/tube/{tubeIndex}` endpoint in `esp8266/src/WebServer.cpp` per `contracts/http-api.yaml`
- [ ] T062 [US5] Add tubeProfiles array to /animation/profile GET response

**Checkpoint**: Per-tube control functional - set individual tubes, verify different behaviors

---

## Phase 8: Polish & Cross-Cutting Concerns

**Purpose**: Documentation, validation, and integration

- [ ] T063 [P] Update `tests/integration/test_avr_esp.sh` with animation endpoint tests per `quickstart.md`
- [ ] T064 [P] Create `tests/esp8266/curl/test_animation_profiles.sh` per `quickstart.md`
- [ ] T065 [P] Create `tests/esp8266/curl/test_anti_poisoning.sh` per `quickstart.md`
- [ ] T066 [P] Create `tests/esp8266/curl/test_crossfade.sh` per `quickstart.md`
- [ ] T067 Update `docs/api-reference.md` with new endpoints
- [ ] T068 Build and verify AVR firmware fits in flash (<256KB)
- [ ] T069 Build and verify ESP firmware maintains >15KB free heap
- [ ] T070 Run full integration test suite and verify all tests pass
- [ ] T071 Update project README with new animation features

---

## Dependencies & Execution Order

### Phase Dependencies

- **Setup (Phase 1)**: No dependencies - can start immediately
- **Foundational (Phase 2)**: Depends on Setup completion - BLOCKS all user stories
- **User Stories (Phase 3-7)**: All depend on Foundational phase completion
  - US1 (Anti-poisoning) can proceed independently
  - US2 (Speed) can proceed independently
  - US3 (Profiles) can proceed independently
  - US4 (Crossfade) can proceed independently
  - US5 (Per-tube) depends on US3 completion (needs profile enum)
- **Polish (Phase 8)**: Depends on all user stories being complete

### User Story Dependencies

```
Phase 2 (Foundational) ─┬─► US1 (Anti-poison) ──────────────────────┐
                        ├─► US2 (Speed) ────────────────────────────┤
                        ├─► US3 (Profiles) ──► US5 (Per-tube) ──────┼─► Phase 8 (Polish)
                        └─► US4 (Crossfade) ────────────────────────┘
```

### Parallel Opportunities

**Within Setup (Phase 1)**:
- T002 and T003 can run in parallel (different files)

**Within Foundational (Phase 2)**:
- T007 and T008 can run in parallel (different command handlers)
- T010 and T011 can run in parallel (different SerialBridge methods)

**Within User Stories**:
- T019 and T020 can run in parallel (different commands)
- T022 and T023 can run in parallel (different SerialBridge methods)
- T031 and T033 can run in parallel (AVR and ESP)
- T049 and T051 can run in parallel (AVR and ESP)
- T057 and T060 can run in parallel (AVR and ESP)

**Across User Stories** (after Phase 2):
- US1, US2, US3, US4 can all run in parallel (independent features)
- US5 should start after US3 completes

---

## Parallel Example: User Story 1

```bash
# Launch AVR commands in parallel:
Task: "Implement SET_ANTI_POISON command handler in rothko-clock/src/main.cpp"
Task: "Implement TRIGGER_ANTI_POISON command handler in rothko-clock/src/main.cpp"

# Launch ESP wrappers in parallel:
Task: "Add setAntiPoison() wrapper to esp8266/src/SerialBridge.h and .cpp"
Task: "Add triggerAntiPoison() wrapper to esp8266/src/SerialBridge.h and .cpp"
```

---

## Implementation Strategy

### MVP First (User Story 1 Only)

1. Complete Phase 1: Setup (T001-T003)
2. Complete Phase 2: Foundational (T004-T014)
3. Complete Phase 3: User Story 1 Anti-Poisoning (T015-T027)
4. **STOP and VALIDATE**: Test anti-poisoning independently
5. Deploy/demo if ready - tubes are now protected

### Incremental Delivery

1. Setup + Foundational → Foundation ready
2. Add US1 Anti-Poisoning → Test → **MVP complete** (tube protection)
3. Add US2 Speed Control → Test → Speed customization live
4. Add US3 New Profiles → Test → 5 profiles available
5. Add US4 Crossfade → Test → Smooth transitions live
6. Add US5 Per-Tube → Test → Full customization complete
7. Polish → Final release

### Suggested MVP Scope

**MVP = Phase 1 + Phase 2 + Phase 3 (User Story 1)**
- Delivers highest-value feature (tube protection)
- 27 tasks total
- Independently testable and deployable

---

## Notes

- [P] tasks = different files, no dependencies
- [Story] label maps task to specific user story
- All user stories independently testable after foundation
- Commit after each task or logical group
- Verify AVR commands via serial before ESP integration
- Stop at checkpoints to validate each story independently
- Constitution Principle III: Verify crossfade (T045-T047) doesn't block multiplex ISR
