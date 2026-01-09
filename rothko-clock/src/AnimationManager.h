#ifndef ANIMATION_MANAGER_H
#define ANIMATION_MANAGER_H

#include <Arduino.h>
#include "AnimationTypes.h"

// ============================================================
// Animation Manager Class
// Manages all animation state for the Nixie clock display
// Per research.md Decision 1: Central animation management
// ============================================================
class AnimationManager {
public:
  AnimationManager();

  // ---- Initialization ----
  void begin();

  // ---- Profile Management ----
  // Get current global profile
  AnimProfile getGlobalProfile() const { return _globalProfile; }

  // Set global profile
  void setGlobalProfile(AnimProfile profile);

  // Get per-tube profile (returns effective profile considering GLOBAL fallback)
  AnimProfile getEffectiveProfile(uint8_t tubeIndex) const;

  // Set per-tube profile
  void setTubeProfile(uint8_t tubeIndex, AnimProfile profile);

  // Get raw per-tube profile (may be ANIM_GLOBAL)
  AnimProfile getTubeProfile(uint8_t tubeIndex) const;

  // Get timing for a profile
  const ProfileTiming& getProfileTiming(AnimProfile profile) const;

  // ---- Speed Control ----
  // Get speed (50-200 percentage)
  uint8_t getSpeed() const { return _speed; }

  // Set speed (clamped to 50-200)
  void setSpeed(uint8_t speed);

  // Apply speed multiplier to a duration (returns adjusted duration)
  uint16_t adjustedDuration(uint16_t baseDurationMs) const;

  // ---- Crossfade Control ----
  bool isCrossfadeEnabled() const { return _crossfadeEnabled; }
  void setCrossfadeEnabled(bool enabled) { _crossfadeEnabled = enabled; }

  // Get crossfade state for a tube
  CrossfadeState& getCrossfadeState(uint8_t tubeIndex);
  const CrossfadeState& getCrossfadeState(uint8_t tubeIndex) const;

  // Start a crossfade transition for a tube
  void startCrossfade(uint8_t tubeIndex, uint8_t fromDigit, uint8_t toDigit);

  // Update crossfade state (call from main loop)
  void updateCrossfade(uint8_t tubeIndex, uint16_t elapsedMs);

  // Check if any crossfade is active
  bool isAnyCrossfadeActive() const;

  // ---- Anti-Poisoning ----
  AntiPoisonState& getAntiPoisonState() { return _antiPoisonState; }
  const AntiPoisonState& getAntiPoisonState() const { return _antiPoisonState; }

  // Configure anti-poisoning
  void setAntiPoisonConfig(bool enabled, uint16_t intervalMinutes);

  // Check if anti-poisoning should trigger (call from main loop)
  bool checkAntiPoisonTrigger();

  // Manually trigger anti-poisoning routine
  bool triggerAntiPoison();

  // Run anti-poisoning routine step (call from main loop when running)
  // Returns true when complete
  bool runAntiPoisonStep();

  // ---- Main Loop Update ----
  // Call this from the main loop to update all animation states
  void update();

  // ---- Status Reporting ----
  // Format status string for GET_ANIM_STATUS response
  void formatStatus(char* buffer, size_t bufferSize) const;

private:
  // Global animation profile
  AnimProfile _globalProfile;

  // Per-tube profiles (ANIM_GLOBAL means use _globalProfile)
  AnimProfile _tubeProfiles[TUBE_COUNT];

  // Animation speed as percentage (50-200, 100 = normal)
  uint8_t _speed;

  // Crossfade enabled globally
  bool _crossfadeEnabled;

  // Per-tube crossfade states
  CrossfadeState _crossfadeStates[TUBE_COUNT];

  // Anti-poisoning state
  AntiPoisonState _antiPoisonState;

  // Timing cache (for speed-adjusted calculations)
  uint32_t _lastUpdateMs;

  // Internal helpers
  void resetCrossfadeStates();
};

#endif // ANIMATION_MANAGER_H
