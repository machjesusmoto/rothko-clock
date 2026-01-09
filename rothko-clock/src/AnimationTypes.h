#ifndef ANIMATION_TYPES_H
#define ANIMATION_TYPES_H

#include <Arduino.h>

// ============================================================
// Animation Profile Enumeration
// Maps to serial protocol profile indices (0-4)
// ============================================================
enum AnimProfile : uint8_t {
  ANIM_FULL = 0,      // Full slot-machine animations
  ANIM_MINIMAL = 1,   // Brief transitions only
  ANIM_SUBTLE = 2,    // Fade transitions, no slot-machine
  ANIM_DRAMATIC = 3,  // Extended animations with stagger
  ANIM_SILENT = 4,    // Instant digit changes, no animation
  ANIM_GLOBAL = 5     // Per-tube: use global profile (not a real profile)
};

// Number of actual animation profiles (excludes GLOBAL)
#define ANIM_PROFILE_COUNT 5

// ============================================================
// Profile Timing Parameters
// Defines timing for each animation profile
// ============================================================
struct ProfileTiming {
  uint16_t startupDurationMs;   // Total startup animation time (0=skip)
  uint16_t hourlyDurationMs;    // Top-of-hour animation time (0=skip)
  uint16_t transitionMs;        // Per-digit transition duration
  uint8_t slotMachineSpins;     // Number of digit cycles
  bool enableCrossfade;         // Use crossfade if available
};

// Profile timing defaults per data-model.md
// Index corresponds to AnimProfile enum value
const ProfileTiming PROFILE_DEFAULTS[ANIM_PROFILE_COUNT] = {
  // ANIM_FULL: Full slot-machine animations
  { 3000, 2000, 300, 10, true },
  // ANIM_MINIMAL: Brief transitions only
  { 1000, 500, 150, 3, false },
  // ANIM_SUBTLE: Fade transitions, no slot-machine
  { 0, 0, 400, 0, true },
  // ANIM_DRAMATIC: Extended animations with stagger
  { 5000, 3000, 500, 15, true },
  // ANIM_SILENT: Instant digit changes, no animation
  { 0, 0, 0, 0, false }
};

// ============================================================
// Crossfade State (per-tube)
// Manages smooth digit transitions with PWM
// ============================================================
struct CrossfadeState {
  uint8_t fromDigit;      // Outgoing digit (0-9, 0xFF=none/idle)
  uint8_t toDigit;        // Incoming digit (0-9)
  uint8_t fromBrightness; // Current brightness of outgoing (fading down)
  uint8_t toBrightness;   // Current brightness of incoming (fading up)
  uint16_t elapsedMs;     // Time since transition started
  uint16_t durationMs;    // Total transition duration

  // Initialize to idle state
  void reset() {
    fromDigit = 0xFF;
    toDigit = 0;
    fromBrightness = 0;
    toBrightness = 255;
    elapsedMs = 0;
    durationMs = 0;
  }

  // Check if crossfade is currently active
  bool isActive() const {
    return fromDigit != 0xFF && elapsedMs < durationMs;
  }

  // Check if crossfade is complete
  bool isComplete() const {
    return fromDigit != 0xFF && elapsedMs >= durationMs;
  }
};

// ============================================================
// Anti-Poison State Machine
// Manages cathode anti-poisoning routine
// ============================================================
enum AntiPoisonPhase : uint8_t {
  AP_IDLE = 0,      // Not running, waiting for trigger
  AP_RUNNING = 1,   // Currently cycling digits
  AP_COMPLETE = 2   // Just finished, will reset to IDLE
};

struct AntiPoisonState {
  AntiPoisonPhase phase;    // Current state machine phase
  bool enabled;             // Configuration: enable/disable routine
  uint32_t intervalMs;      // Milliseconds between runs (from config)
  uint32_t lastRunMs;       // millis() of last completed run
  uint8_t currentTube;      // Which tube is currently cycling (0-5)
  uint8_t currentDigit;     // Which digit is currently displayed (0-9)
  uint32_t digitStartMs;    // millis() when current digit started

  // Timing constants
  static const uint16_t DIGIT_DWELL_MS = 100;   // Time per digit display
  static const uint8_t NUM_TUBES = 6;           // Number of tubes
  static const uint8_t NUM_DIGITS = 10;         // Digits 0-9

  // Initialize to default state
  void reset() {
    phase = AP_IDLE;
    enabled = true;           // Enabled by default
    intervalMs = 60UL * 60000UL; // 60 minutes default
    lastRunMs = 0;
    currentTube = 0;
    currentDigit = 0;
    digitStartMs = 0;
  }

  // Check if routine should trigger based on elapsed time
  bool shouldTrigger(uint32_t currentMs) const {
    if (!enabled || phase != AP_IDLE) return false;
    return (currentMs - lastRunMs) >= intervalMs;
  }

  // Start the anti-poisoning routine
  void start(uint32_t currentMs) {
    phase = AP_RUNNING;
    currentTube = 0;
    currentDigit = 0;
    digitStartMs = currentMs;
  }

  // Complete the routine and reset timer
  void complete(uint32_t currentMs) {
    phase = AP_IDLE;
    lastRunMs = currentMs;
    currentTube = 0;
    currentDigit = 0;
  }
};

// ============================================================
// Tube Position Mapping
// ============================================================
#define TUBE_H10  0   // Hours tens (left-most)
#define TUBE_H1   1   // Hours units
#define TUBE_M10  2   // Minutes tens
#define TUBE_M1   3   // Minutes units
#define TUBE_S10  4   // Seconds tens
#define TUBE_S1   5   // Seconds units (right-most)
#define TUBE_COUNT 6

// ============================================================
// Utility Functions
// ============================================================

// Convert profile enum to string for serial output
inline const char* profileToString(AnimProfile profile) {
  switch (profile) {
    case ANIM_FULL:     return "FULL";
    case ANIM_MINIMAL:  return "MINIMAL";
    case ANIM_SUBTLE:   return "SUBTLE";
    case ANIM_DRAMATIC: return "DRAMATIC";
    case ANIM_SILENT:   return "SILENT";
    case ANIM_GLOBAL:   return "GLOBAL";
    default:            return "UNKNOWN";
  }
}

// Parse profile string to enum (returns ANIM_FULL on invalid input)
inline AnimProfile stringToProfile(const char* str) {
  if (strcmp(str, "FULL") == 0)     return ANIM_FULL;
  if (strcmp(str, "MINIMAL") == 0)  return ANIM_MINIMAL;
  if (strcmp(str, "SUBTLE") == 0)   return ANIM_SUBTLE;
  if (strcmp(str, "DRAMATIC") == 0) return ANIM_DRAMATIC;
  if (strcmp(str, "SILENT") == 0)   return ANIM_SILENT;
  if (strcmp(str, "GLOBAL") == 0)   return ANIM_GLOBAL;
  return ANIM_FULL; // Default fallback
}

// Validate profile enum value (excludes GLOBAL for global profile setting)
inline bool isValidProfile(AnimProfile profile, bool allowGlobal = false) {
  if (allowGlobal) {
    return profile <= ANIM_GLOBAL;
  }
  return profile < ANIM_PROFILE_COUNT;
}

#endif // ANIMATION_TYPES_H
