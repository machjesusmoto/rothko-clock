#include "AnimationManager.h"

// ============================================================
// Constructor
// ============================================================
AnimationManager::AnimationManager()
  : _globalProfile(ANIM_FULL),
    _speed(100),
    _crossfadeEnabled(false),
    _lastUpdateMs(0) {
  // Initialize per-tube profiles to GLOBAL
  for (uint8_t i = 0; i < TUBE_COUNT; i++) {
    _tubeProfiles[i] = ANIM_GLOBAL;
  }

  // Reset all crossfade states
  resetCrossfadeStates();

  // Reset anti-poison state
  _antiPoisonState.reset();
}

// ============================================================
// Initialization
// ============================================================
void AnimationManager::begin() {
  _lastUpdateMs = millis();
}

// ============================================================
// Profile Management
// ============================================================
void AnimationManager::setGlobalProfile(AnimProfile profile) {
  if (isValidProfile(profile, false)) {
    _globalProfile = profile;
  }
}

AnimProfile AnimationManager::getEffectiveProfile(uint8_t tubeIndex) const {
  if (tubeIndex >= TUBE_COUNT) {
    return _globalProfile;
  }

  AnimProfile tubeProfile = _tubeProfiles[tubeIndex];
  if (tubeProfile == ANIM_GLOBAL) {
    return _globalProfile;
  }
  return tubeProfile;
}

void AnimationManager::setTubeProfile(uint8_t tubeIndex, AnimProfile profile) {
  if (tubeIndex >= TUBE_COUNT) return;
  if (isValidProfile(profile, true)) {  // Allow GLOBAL
    _tubeProfiles[tubeIndex] = profile;
  }
}

AnimProfile AnimationManager::getTubeProfile(uint8_t tubeIndex) const {
  if (tubeIndex >= TUBE_COUNT) {
    return ANIM_GLOBAL;
  }
  return _tubeProfiles[tubeIndex];
}

const ProfileTiming& AnimationManager::getProfileTiming(AnimProfile profile) const {
  if (profile >= ANIM_PROFILE_COUNT) {
    // Return FULL timing as fallback for GLOBAL or invalid
    return PROFILE_DEFAULTS[ANIM_FULL];
  }
  return PROFILE_DEFAULTS[profile];
}

// ============================================================
// Speed Control (per research.md Decision 5)
// ============================================================
void AnimationManager::setSpeed(uint8_t speed) {
  // Clamp to valid range
  if (speed < 50) speed = 50;
  if (speed > 200) speed = 200;
  _speed = speed;
}

uint16_t AnimationManager::adjustedDuration(uint16_t baseDurationMs) const {
  // Speed as percentage: 100 = normal, 50 = 2x slower, 200 = 2x faster
  // duration_adjusted = base * 100 / speed
  // Using fixed-point to avoid float on AVR

  if (_speed == 0) return baseDurationMs;  // Safety
  if (_speed == 100) return baseDurationMs;  // Fast path

  // Calculate: baseDurationMs * 100 / speed
  // Use 32-bit to avoid overflow for durations up to 655 seconds
  uint32_t result = ((uint32_t)baseDurationMs * 100UL) / _speed;

  // Clamp to uint16_t max
  if (result > 65535UL) result = 65535UL;

  return (uint16_t)result;
}

// ============================================================
// Crossfade Control (per research.md Decision 3)
// ============================================================
CrossfadeState& AnimationManager::getCrossfadeState(uint8_t tubeIndex) {
  static CrossfadeState dummy;
  if (tubeIndex >= TUBE_COUNT) {
    dummy.reset();
    return dummy;
  }
  return _crossfadeStates[tubeIndex];
}

const CrossfadeState& AnimationManager::getCrossfadeState(uint8_t tubeIndex) const {
  static CrossfadeState dummy;
  if (tubeIndex >= TUBE_COUNT) {
    dummy.reset();
    return dummy;
  }
  return _crossfadeStates[tubeIndex];
}

void AnimationManager::startCrossfade(uint8_t tubeIndex, uint8_t fromDigit, uint8_t toDigit) {
  if (tubeIndex >= TUBE_COUNT) return;
  if (!_crossfadeEnabled) return;

  // Check if profile supports crossfade
  AnimProfile profile = getEffectiveProfile(tubeIndex);
  const ProfileTiming& timing = getProfileTiming(profile);
  if (!timing.enableCrossfade) return;

  CrossfadeState& state = _crossfadeStates[tubeIndex];
  state.fromDigit = fromDigit;
  state.toDigit = toDigit;
  state.fromBrightness = 255;
  state.toBrightness = 0;
  state.elapsedMs = 0;
  state.durationMs = adjustedDuration(timing.transitionMs);
}

void AnimationManager::updateCrossfade(uint8_t tubeIndex, uint16_t elapsedMs) {
  if (tubeIndex >= TUBE_COUNT) return;

  CrossfadeState& state = _crossfadeStates[tubeIndex];
  if (!state.isActive()) return;

  state.elapsedMs += elapsedMs;

  if (state.elapsedMs >= state.durationMs) {
    // Transition complete
    state.fromDigit = 0xFF;
    state.toBrightness = 255;
    state.fromBrightness = 0;
  } else {
    // Linear interpolation
    // Progress = elapsedMs / durationMs (0.0 to 1.0)
    // fromBrightness = 255 * (1 - progress) = 255 - 255*progress
    // toBrightness = 255 * progress

    uint32_t progress256 = ((uint32_t)state.elapsedMs * 256UL) / state.durationMs;
    if (progress256 > 255) progress256 = 255;

    state.toBrightness = (uint8_t)progress256;
    state.fromBrightness = 255 - state.toBrightness;
  }
}

bool AnimationManager::isAnyCrossfadeActive() const {
  for (uint8_t i = 0; i < TUBE_COUNT; i++) {
    if (_crossfadeStates[i].isActive()) {
      return true;
    }
  }
  return false;
}

void AnimationManager::resetCrossfadeStates() {
  for (uint8_t i = 0; i < TUBE_COUNT; i++) {
    _crossfadeStates[i].reset();
  }
}

// ============================================================
// Anti-Poisoning (per research.md Decision 2)
// ============================================================
void AnimationManager::setAntiPoisonConfig(bool enabled, uint16_t intervalMinutes) {
  // Clamp interval to valid range
  if (intervalMinutes < 15) intervalMinutes = 15;
  if (intervalMinutes > 1440) intervalMinutes = 1440;

  _antiPoisonState.enabled = enabled;
  _antiPoisonState.intervalMs = (uint32_t)intervalMinutes * 60000UL;
}

bool AnimationManager::checkAntiPoisonTrigger() {
  return _antiPoisonState.shouldTrigger(millis());
}

bool AnimationManager::triggerAntiPoison() {
  if (_antiPoisonState.phase == AP_RUNNING) {
    return false;  // Already running
  }

  _antiPoisonState.start(millis());
  return true;
}

bool AnimationManager::runAntiPoisonStep() {
  if (_antiPoisonState.phase != AP_RUNNING) {
    return true;  // Not running, nothing to do
  }

  uint32_t currentMs = millis();
  uint32_t elapsed = currentMs - _antiPoisonState.digitStartMs;

  if (elapsed >= AntiPoisonState::DIGIT_DWELL_MS) {
    // Time to advance to next digit or tube
    _antiPoisonState.currentDigit++;
    _antiPoisonState.digitStartMs = currentMs;

    if (_antiPoisonState.currentDigit >= AntiPoisonState::NUM_DIGITS) {
      // Finished this tube, move to next
      _antiPoisonState.currentDigit = 0;
      _antiPoisonState.currentTube++;

      if (_antiPoisonState.currentTube >= AntiPoisonState::NUM_TUBES) {
        // All tubes complete
        _antiPoisonState.complete(currentMs);
        return true;
      }
    }
  }

  return false;  // Still running
}

// ============================================================
// Main Loop Update
// ============================================================
void AnimationManager::update() {
  uint32_t currentMs = millis();
  uint16_t deltaMs = (uint16_t)(currentMs - _lastUpdateMs);
  _lastUpdateMs = currentMs;

  // Update all crossfade states
  for (uint8_t i = 0; i < TUBE_COUNT; i++) {
    updateCrossfade(i, deltaMs);
  }

  // Check anti-poisoning trigger
  if (checkAntiPoisonTrigger()) {
    triggerAntiPoison();
  }
}

// ============================================================
// Status Reporting
// ============================================================
void AnimationManager::formatStatus(char* buffer, size_t bufferSize) const {
  // Format: ANIM PROFILE=<p> SPEED=<s> CROSSFADE=<c> POISON=<e> PINTERVAL=<i> PRUNNING=<r> TUBES=<t0>,<t1>,<t2>,<t3>,<t4>,<t5>

  // Build tube profiles string
  char tubeStr[32];
  snprintf(tubeStr, sizeof(tubeStr), "%d,%d,%d,%d,%d,%d",
    (int)_tubeProfiles[0], (int)_tubeProfiles[1], (int)_tubeProfiles[2],
    (int)_tubeProfiles[3], (int)_tubeProfiles[4], (int)_tubeProfiles[5]);

  // Calculate interval in minutes from milliseconds
  uint16_t intervalMin = (uint16_t)(_antiPoisonState.intervalMs / 60000UL);

  snprintf(buffer, bufferSize,
    "ANIM PROFILE=%d SPEED=%d CROSSFADE=%d POISON=%d PINTERVAL=%d PRUNNING=%d TUBES=%s",
    (int)_globalProfile,
    (int)_speed,
    _crossfadeEnabled ? 1 : 0,
    _antiPoisonState.enabled ? 1 : 0,
    (int)intervalMin,
    _antiPoisonState.phase == AP_RUNNING ? 1 : 0,
    tubeStr);
}
