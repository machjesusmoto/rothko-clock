// ============================================================
// Rothko Clock - Main AVR Firmware (Expanded Animation System)
// ============================================================
//
// This file extends the existing AVR clock firmware with:
// - AnimationManager integration (T006)
// - New animation commands (T007, T008)
//
// This can be used as a PlatformIO main.cpp or the command
// handlers can be integrated into the existing .ino file.
//
// ============================================================

#include <Arduino.h>
#include <Wire.h>
#include <RTClib.h>
#include "AnimationTypes.h"
#include "AnimationManager.h"

// ============================================================
// Global Animation Manager Instance
// ============================================================
AnimationManager animationManager;

// ============================================================
// External declarations (from existing firmware)
// These would be defined in the .ino or shared header
// ============================================================
extern RTC_DS3231 rtc;
extern volatile uint8_t HOUR, MINUTE, SECOND;
extern uint8_t userBrightness, baseBrightness;
extern bool nightMode;
extern int nightModeStart, nightModeEnd;
extern uint8_t nightModeDim;

// Animation profile from existing firmware
// extern AnimationProfile currentAnimationProfile;  // Will be replaced by AnimationManager

// Mode enum from existing firmware
enum ClockMode {
  MODE_STARTUP = 0,
  MODE_NORMAL = 1,
  MODE_TOP_OF_HOUR = 2
};
extern ClockMode mode;

// ============================================================
// Animation Command Handlers (T007, T008)
// ============================================================

// T007: SET_ANIM_PROFILE command handler
// Sets the global animation profile
// Syntax: SET_ANIM_PROFILE <profile>
// Profiles: FULL, MINIMAL, SUBTLE, DRAMATIC, SILENT
bool handleSetAnimProfile(const String& args) {
  String profile = args;
  profile.trim();
  profile.toUpperCase();

  AnimProfile newProfile = stringToProfile(profile.c_str());

  // Check if it's a valid profile (not GLOBAL for global setting)
  if (profile == "GLOBAL" || !isValidProfile(newProfile, false)) {
    Serial.println(F("ERR UnknownProfile"));
    return false;
  }

  animationManager.setGlobalProfile(newProfile);
  Serial.println(F("OK"));
  return true;
}

// T008: GET_ANIM_STATUS command handler
// Returns complete animation system status
// Syntax: GET_ANIM_STATUS
void handleGetAnimStatus() {
  char buffer[128];
  animationManager.formatStatus(buffer, sizeof(buffer));
  Serial.println(buffer);
}

// ============================================================
// Additional Animation Commands (for user stories)
// ============================================================

// SET_ANIM_SPEED command handler
// Sets animation speed as percentage (50-200)
// Syntax: SET_ANIM_SPEED <percent>
bool handleSetAnimSpeed(const String& args) {
  int speed = args.toInt();

  if (speed < 50 || speed > 200) {
    Serial.println(F("ERR OutOfRange"));
    return false;
  }

  animationManager.setSpeed((uint8_t)speed);
  Serial.println(F("OK"));
  return true;
}

// SET_CROSSFADE command handler
// Enable/disable crossfade transitions
// Syntax: SET_CROSSFADE <0|1>
bool handleSetCrossfade(const String& args) {
  int enable = args.toInt();

  animationManager.setCrossfadeEnabled(enable != 0);
  Serial.println(F("OK"));
  return true;
}

// SET_ANTI_POISON command handler
// Configure anti-poisoning routine
// Syntax: SET_ANTI_POISON <enable> <intervalMinutes>
bool handleSetAntiPoison(const String& args) {
  int enable, interval;
  int parsed = sscanf(args.c_str(), "%d %d", &enable, &interval);

  if (parsed != 2) {
    Serial.println(F("ERR BadArgs"));
    return false;
  }

  if (interval < 15 || interval > 1440) {
    Serial.println(F("ERR OutOfRange"));
    return false;
  }

  animationManager.setAntiPoisonConfig(enable != 0, (uint16_t)interval);
  Serial.println(F("OK"));
  return true;
}

// TRIGGER_ANTI_POISON command handler
// Manually trigger anti-poisoning routine
// Syntax: TRIGGER_ANTI_POISON
bool handleTriggerAntiPoison() {
  if (!animationManager.triggerAntiPoison()) {
    Serial.println(F("ERR AlreadyRunning"));
    return false;
  }

  Serial.println(F("OK"));
  return true;
}

// SET_TUBE_PROFILE command handler
// Set animation profile for specific tube
// Syntax: SET_TUBE_PROFILE <tubeIndex> <profile>
bool handleSetTubeProfile(const String& args) {
  char profileStr[16];
  int tubeIndex;

  int parsed = sscanf(args.c_str(), "%d %15s", &tubeIndex, profileStr);

  if (parsed != 2) {
    Serial.println(F("ERR BadArgs"));
    return false;
  }

  if (tubeIndex < 0 || tubeIndex > 5) {
    Serial.println(F("ERR BadTube"));
    return false;
  }

  // Convert to uppercase
  for (char* p = profileStr; *p; ++p) *p = toupper(*p);

  AnimProfile profile = stringToProfile(profileStr);

  // For per-tube, GLOBAL is allowed
  if (!isValidProfile(profile, true)) {
    Serial.println(F("ERR UnknownProfile"));
    return false;
  }

  animationManager.setTubeProfile((uint8_t)tubeIndex, profile);
  Serial.println(F("OK"));
  return true;
}

// ============================================================
// Extended GET_STATUS (adds SPEED, XFADE, POISON fields)
// ============================================================
void handleGetStatusExtended() {
  Serial.print(F("STATUS "));
  Serial.print(F("TIME=")); Serial.print(HOUR); Serial.print(':');
  Serial.print(MINUTE); Serial.print(':'); Serial.print(SECOND);
  Serial.print(F(" MODE=")); Serial.print((int)mode);
  Serial.print(F(" BR=")); Serial.print(baseBrightness);
  Serial.print(F(" NIGHT=")); Serial.print(nightMode ? 1 : 0);
  Serial.print(F(" NSTART=")); Serial.print(nightModeStart);
  Serial.print(F(" NEND=")); Serial.print(nightModeEnd);
  Serial.print(F(" NDIM=")); Serial.print(nightModeDim);
  Serial.print(F(" PROFILE=")); Serial.print((int)animationManager.getGlobalProfile());
  Serial.print(F(" SPEED=")); Serial.print(animationManager.getSpeed());
  Serial.print(F(" XFADE=")); Serial.print(animationManager.isCrossfadeEnabled() ? 1 : 0);
  Serial.print(F(" POISON=")); Serial.println(animationManager.getAntiPoisonState().enabled ? 1 : 0);
}

// ============================================================
// Extended SET_ANIMATION (supports new profiles)
// ============================================================
bool handleSetAnimationExtended(const String& args) {
  String arg = args;
  arg.trim();
  arg.toUpperCase();

  // Handle STARTUP_SLOT specially (triggers animation, not a profile)
  if (arg == "STARTUP_SLOT") {
    // This would trigger the startup animation in the existing code
    // mode = MODE_STARTUP;
    // startupAnimationDone = false;
    // etc...
    Serial.println(F("OK"));
    return true;
  }

  // Try to parse as profile
  AnimProfile profile = stringToProfile(arg.c_str());

  if (arg != "GLOBAL" && isValidProfile(profile, false)) {
    animationManager.setGlobalProfile(profile);
    Serial.println(F("OK"));
    return true;
  }

  Serial.println(F("ERR UnknownAnim"));
  return false;
}

// ============================================================
// Command Router for Animation Commands
// Call this from the main processCommand() function
// Returns true if command was handled, false otherwise
// ============================================================
bool processAnimationCommand(const String& verb, const String& args) {
  if (verb == "SET_ANIM_PROFILE") {
    return handleSetAnimProfile(args), true;
  }

  if (verb == "GET_ANIM_STATUS") {
    handleGetAnimStatus();
    return true;
  }

  if (verb == "SET_ANIM_SPEED") {
    return handleSetAnimSpeed(args), true;
  }

  if (verb == "SET_CROSSFADE") {
    return handleSetCrossfade(args), true;
  }

  if (verb == "SET_ANTI_POISON") {
    return handleSetAntiPoison(args), true;
  }

  if (verb == "TRIGGER_ANTI_POISON") {
    return handleTriggerAntiPoison(), true;
  }

  if (verb == "SET_TUBE_PROFILE") {
    return handleSetTubeProfile(args), true;
  }

  // Extended versions of existing commands
  if (verb == "GET_STATUS") {
    handleGetStatusExtended();
    return true;
  }

  if (verb == "SET_ANIMATION") {
    return handleSetAnimationExtended(args), true;
  }

  return false;  // Command not handled
}

// ============================================================
// Animation Update (call from main loop)
// ============================================================
void updateAnimationSystem() {
  // Update animation manager state
  animationManager.update();

  // Handle anti-poisoning routine if running
  const AntiPoisonState& apState = animationManager.getAntiPoisonState();
  if (apState.phase == AP_RUNNING) {
    // Run the anti-poison step
    // This would need to integrate with the display code
    // to show the cycling digits
    animationManager.runAntiPoisonStep();
  }
}

// ============================================================
// Initialization (call from setup())
// ============================================================
void initAnimationSystem() {
  animationManager.begin();

  // Log initialization
  Serial.println(F("[AnimationManager] Initialized"));
  Serial.print(F("[AnimationManager] Profile: "));
  Serial.println(profileToString(animationManager.getGlobalProfile()));
  Serial.print(F("[AnimationManager] Speed: "));
  Serial.println(animationManager.getSpeed());
}

// ============================================================
// Integration Notes:
//
// To integrate with the existing .ino file:
//
// 1. Add #include "AnimationManager.h" at the top
//
// 2. In setup(), add:
//    initAnimationSystem();
//
// 3. In loop(), add:
//    updateAnimationSystem();
//
// 4. In processCommand(), add at the top:
//    if (processAnimationCommand(verb, args)) return;
//
// 5. The existing SET_ANIMATION and GET_STATUS handlers will be
//    replaced by the extended versions above.
//
// ============================================================

// ============================================================
// Standalone Build Support (for compilation verification)
// ============================================================
#ifdef STANDALONE_BUILD

// Stub external variables for standalone compilation
RTC_DS3231 rtc;
volatile uint8_t HOUR = 12, MINUTE = 0, SECOND = 0;
uint8_t userBrightness = 255, baseBrightness = 255;
bool nightMode = false;
int nightModeStart = 22, nightModeEnd = 6;
uint8_t nightModeDim = 128;
ClockMode mode = MODE_NORMAL;

// Stub handleGetStatus for standalone build
void handleGetStatus() {
  Serial.print(F("STATUS TIME="));
  Serial.print(HOUR); Serial.print(':');
  Serial.print(MINUTE); Serial.print(':');
  Serial.print(SECOND);
  Serial.print(F(" MODE=")); Serial.print(mode);
  Serial.print(F(" BR=")); Serial.print(userBrightness);
  Serial.print(F(" NIGHT=")); Serial.print(nightMode ? 1 : 0);
  // Add animation status
  char animBuf[64];
  animationManager.formatStatus(animBuf, sizeof(animBuf));
  Serial.print(' '); Serial.println(animBuf);
}

void setup() {
  Serial.begin(115200);
  while (!Serial) { ; }

  Wire.begin();
  rtc.begin();

  initAnimationSystem();
  Serial.println(F("Rothko Clock - Animation System Ready"));
}

void loop() {
  updateAnimationSystem();

  // Simple serial command processing for testing
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();

    int spaceIdx = line.indexOf(' ');
    String verb = spaceIdx > 0 ? line.substring(0, spaceIdx) : line;
    String args = spaceIdx > 0 ? line.substring(spaceIdx + 1) : "";
    verb.toUpperCase();

    if (processAnimationCommand(verb, args)) {
      // Command handled
    } else if (verb == "PING") {
      Serial.println(F("PONG"));
    } else if (verb == "GET_STATUS") {
      handleGetStatus();
    } else {
      Serial.println(F("ERR UnknownCommand"));
    }
  }
}

#endif // STANDALONE_BUILD
