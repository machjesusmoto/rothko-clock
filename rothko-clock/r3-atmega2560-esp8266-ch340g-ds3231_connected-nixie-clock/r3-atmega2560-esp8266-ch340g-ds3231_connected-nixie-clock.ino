#include <Wire.h>
#include <RTClib.h>

bool rtcSyncArmed = false;

// -------------------- Pin mapping --------------------

// Nixie tube anodes (6 digits): H tens, H ones, M tens, M ones, S tens, S ones
const uint8_t ANODE_PINS[6] = {2, 3, 4, 5, 6, 7};

// BCD output lines (to 74141/K155ID1): bit0..bit3
const uint8_t BCD_PINS[4]   = {8, 9, 10, 11};

// Hour tens LED (same behavior as original: on if HOUR >= 10 or top of minute)
const uint8_t HOUR_TENS_LED_PIN = 12;

// -------------------- Timekeeping --------------------

RTC_DS3231 rtc;

volatile uint8_t INDEX  = 0;   // 0..5: which tube is currently active
volatile uint8_t HOUR   = 7;   // display hour (0..23 or 1..12)
volatile uint8_t MINUTE = 45;
volatile uint8_t SECOND = 23;

bool is12HMode = false;        // set true if you want 12-hour display

// -------------------- Multiplex timing --------------------

// Target digit refresh interval in microseconds.
// 200 µs → each tube refreshed every 1.2 ms → ~833 Hz per tube.
const uint32_t DIGIT_PERIOD_US = 200;

uint32_t lastDigitUpdateUs = 0;

// How often to poll the RTC (ms)
const uint32_t RTC_UPDATE_INTERVAL_MS = 1000;
uint32_t lastRTCUpdateMs = 0;

// -------------------- Brightness / night mode --------------------

// User-set global brightness (0..255), controlled by SET_BRIGHTNESS
uint8_t userBrightness = 255;

// Base brightness after night-mode scaling (0..255)
uint8_t baseBrightness = 255;

// per-tube brightness modulation (for ripple, animations)
uint8_t tubeBrightness[6] = {255, 255, 255, 255, 255, 255};

// software PWM counter (0..31) for high-frequency PWM
uint8_t pwmCounter = 0;

bool nightMode = false;  // true when in night window

// configurable night-mode window and dim factor
int nightModeStart = 21;   // hour (0..23)
int nightModeEnd   = 6;    // hour (0..23)
uint8_t nightModeDim = 128; // brightness (0..255) multiplier during night

// -------------------- Modes --------------------

enum ClockMode {
  MODE_STARTUP,
  MODE_NORMAL,
  MODE_TOP_OF_HOUR
};

ClockMode mode = MODE_STARTUP;

// animation profile placeholder (for future SET_ANIMATION use)
enum AnimationProfile {
  ANIM_FULL = 0,
  ANIM_MINIMAL = 1
};
AnimationProfile currentAnimationProfile = ANIM_FULL;

// -------------------- Startup animation state --------------------

bool startupAnimationDone = false;

// we spin tubes in a randomized order
uint8_t startupOrder[6] = {0, 1, 2, 3, 4, 5};

uint8_t animTubeIndex = 0;         // index into startupOrder[]
uint8_t animDigit     = 0;         // current spinning digit
uint32_t animLastUpdateUs = 0;     // timing for animation
uint32_t animSpeedUs      = 20000; // current speed (20 ms per digit)
uint32_t animTargetSpeedUs = 60000;// slowdown target
uint8_t animCycles        = 0;     // full 0–9 cycles completed
bool animBounce           = false; // whether we are in the bounce phase

// after startup reels, we do a ripple settle
bool rippleActive = false;
uint32_t rippleStartMs = 0;
const uint32_t RIPPLE_DURATION_MS = 3000;  // total ripple time

// -------------------- Top-of-hour animation state --------------------

bool topOfHourActive = false;
uint32_t tohStartMs = 0;

enum TopOfHourPhase {
  TOH_PHASE_FADE_OUT,
  TOH_PHASE_SLIDE_IN,
  TOH_PHASE_DONE
};

TopOfHourPhase tohPhase = TOH_PHASE_FADE_OUT;

// per-tube fade parameters
float tohFadeLevel[6] = {1,1,1,1,1,1};      // 1.0..0.0
uint32_t tohFadeDurationMs[6];              // random per tube
uint32_t tohFadeStartMs[6];

// per-tube slide parameters
int8_t tohSlideOffset[6];      // how far above the final digit we start
bool tohSlideDone[6] = {false,false,false,false,false,false};
uint32_t tohSlideLastStepMs[6];
uint16_t tohSlideStepMs[6];    // random speed per tube

// -------------------- Helper: random seed --------------------

void initRandom() {
  // crude but effective: use floating analog pin as noise
  randomSeed(analogRead(A0));
}

// -------------------- Helper: set BCD lines --------------------

void setBCD(uint8_t value) {
  value %= 10;
  for (uint8_t i = 0; i < 4; i++) {
    bool bitVal = (value >> i) & 0x01;
    digitalWrite(BCD_PINS[i], bitVal ? HIGH : LOW);
  }
}

// -------------------- Helper: turn all anodes off --------------------

void allAnodesOff() {
  for (uint8_t i = 0; i < 6; i++) {
    digitalWrite(ANODE_PINS[i], LOW);
  }
}

// -------------------- Helper: get final digit for a tube --------------------

uint8_t getTubeFinalDigit(uint8_t tubeIndex) {
  switch (tubeIndex) {
    case 0: return HOUR / 10;
    case 1: return HOUR % 10;
    case 2: return MINUTE / 10;
    case 3: return MINUTE % 10;
    case 4: return SECOND / 10;
    case 5: return SECOND % 10;
  }
  return 0;
}

// -------------------- Brightness helpers --------------------

// effective brightness for tube (0..31), including night-mode scaling and per-tube modulation
uint8_t getEffectiveBrightness(uint8_t tubeIndex) {
  uint16_t b = baseBrightness;
  b = (b * tubeBrightness[tubeIndex]) / 255;  // apply per-tube modulation
  if (b > 255) b = 255;
  // Map 0..255 -> 0..31 for 5-bit PWM
  return (uint8_t)(b >> 3);
}

// -------------------- Multiplexing update (normal mode) --------------------

void updateDisplay() {
  uint32_t nowUs = micros();
  if (nowUs - lastDigitUpdateUs < DIGIT_PERIOD_US) {
    return;
  }
  lastDigitUpdateUs = nowUs;

  // Advance PWM counter (0..31)
  pwmCounter = (pwmCounter + 1) & 0x1F;

  // -------------------------------
  // 1. FULL BLANKING BEFORE ANYTHING
  // -------------------------------
  allAnodesOff();
  delayMicroseconds(25);   // allow HV rail + cathodes to settle

  // Hour tens LED behavior (same as original)
  bool showHourTensLED = ((HOUR / 10) != 0) || (SECOND == 0);
  digitalWrite(HOUR_TENS_LED_PIN, showHourTensLED ? HIGH : LOW);

  // Determine which digit to show
  uint8_t digitValue = 0;
  uint8_t tubeIndex  = INDEX;
  uint8_t anodePin   = ANODE_PINS[tubeIndex];

  switch (tubeIndex) {
    case 0:
      digitValue = HOUR / 10;
      if (digitValue == 0) {
        INDEX = (INDEX + 1) % 6;
        return;
      }
      break;
    case 1: digitValue = HOUR   % 10; break;
    case 2: digitValue = MINUTE / 10; break;
    case 3: digitValue = MINUTE % 10; break;
    case 4: digitValue = SECOND / 10; break;
    case 5: digitValue = SECOND % 10; break;
  }

  // -------------------------------
  // 2. PRE‑BCD BLANKING
  // -------------------------------
  // Tube is already blanked above, but this ensures
  // the BCD driver never changes while a tube is lit.
  delayMicroseconds(20);

  // -------------------------------
  // 3. SET BCD LINES
  // -------------------------------
  setBCD(digitValue);

  // Allow BCD + 74141 to settle
  delayMicroseconds(10);

  // -------------------------------
  // 4. ENABLE ANODE WITH PWM
  // -------------------------------
  uint8_t eff = getEffectiveBrightness(tubeIndex);  // 0..31

  if (eff >= 31 || pwmCounter < eff) {
    digitalWrite(anodePin, HIGH);
  } else {
    digitalWrite(anodePin, LOW);
  }

  // -------------------------------
  // 5. POST‑ANODE BLANKING (for next cycle)
  // -------------------------------
  // This ensures the tube is fully off before the next BCD change.
  // We don't blank here directly — the next cycle's step 1 will.
  // But we DO give the tube a moment to extinguish.
  delayMicroseconds(15);

  // Advance to next tube
  INDEX = (INDEX + 1) % 6;
}

// -------------------- Time handling --------------------

void readTimeFromRTC() {
  DateTime now = rtc.now();

  uint8_t hour = now.hour();
  if (is12HMode) {
    if (hour == 0)      hour = 12;
    else if (hour > 12) hour -= 12;
  }

  HOUR   = hour;
  MINUTE = now.minute();
  SECOND = now.second();

  // Night mode: use configurable window on raw 0..23 hour
  uint8_t rawHour = now.hour();

  // Handle windows that cross midnight (e.g., 21–6)
  if (nightModeStart <= nightModeEnd) {
    nightMode = (rawHour >= nightModeStart && rawHour < nightModeEnd);
  } else {
    nightMode = (rawHour >= nightModeStart || rawHour < nightModeEnd);
  }

  // Compute baseBrightness from userBrightness and night mode dim factor
  if (nightMode) {
    baseBrightness = (uint16_t)userBrightness * nightModeDim / 255;
  } else {
    baseBrightness = userBrightness;
  }
}

// Optional: set the RTC time once, then comment this out after upload
void setInitialRTC() {
  rtc.adjust(DateTime(2026, 1, 5, 7, 30, 0));
}

// -------------------- Startup animation helpers --------------------

// Fisher–Yates shuffle for startup order
void shuffleStartupOrder() {
  for (int i = 5; i > 0; i--) {
    int j = random(0, i + 1);
    uint8_t tmp = startupOrder[i];
    startupOrder[i] = startupOrder[j];
    startupOrder[j] = tmp;
  }
}

// Startup animation: slot machine with random order, bounce, and later ripple
void updateStartupAnimation() {
  uint32_t nowUs = micros();
  if (nowUs - animLastUpdateUs < animSpeedUs) return;
  animLastUpdateUs = nowUs;

  allAnodesOff();

  // Show final digits for all tubes already completed in the startupOrder
  for (uint8_t i = 0; i < animTubeIndex; i++) {
    uint8_t tube = startupOrder[i];
    uint8_t finalDigit = getTubeFinalDigit(tube);
    setBCD(finalDigit);
    digitalWrite(ANODE_PINS[tube], HIGH);
  }

  // All tubes done -> start ripple settle
  if (animTubeIndex >= 6) {
    startupAnimationDone = true;
    rippleActive = true;
    rippleStartMs = millis();
    mode = MODE_NORMAL;  // display real time, but with ripple brightness
    return;
  }

  uint8_t currentTube = startupOrder[animTubeIndex];
  uint8_t finalDigit = getTubeFinalDigit(currentTube);

  if (animBounce) {
    // bounce: snap to final
    setBCD(finalDigit);
    digitalWrite(ANODE_PINS[currentTube], HIGH);

    animTubeIndex++;
    animDigit = 0;
    animCycles = 0;
    animBounce = false;

    animSpeedUs = 20000;
    animTargetSpeedUs = 50000 + random(0, 30000); // 50–80 ms
    return;
  }

  // normal spinning
  setBCD(animDigit);
  digitalWrite(ANODE_PINS[currentTube], HIGH);

  animDigit++;
  if (animDigit > 9) {
    animDigit = 0;
    animCycles++;
    animSpeedUs += 3000 + random(0, 2000);
  }

  if (animSpeedUs >= animTargetSpeedUs) {
    animBounce = true;
    animDigit = (finalDigit + 1) % 10; // overshoot
    animSpeedUs = 80000;
  }
}

// Brightness ripple after startup: left-to-right settling wave
void updateRippleBrightness() {
  if (!rippleActive) return;

  uint32_t nowMs = millis();
  uint32_t elapsed = nowMs - rippleStartMs;
  if (elapsed >= RIPPLE_DURATION_MS) {
    rippleActive = false;
    for (int i = 0; i < 6; i++) tubeBrightness[i] = 255;
    return;
  }

  for (uint8_t i = 0; i < 6; i++) {
    float tubeDelay = i * (RIPPLE_DURATION_MS / 8.0f);
    float localT = (float)(elapsed) - tubeDelay;
    if (localT < 0) localT = 0;
    if (localT > RIPPLE_DURATION_MS) localT = RIPPLE_DURATION_MS;

    float norm = localT / RIPPLE_DURATION_MS; // 0..1
    float decay = 1.0f - norm;
    if (decay < 0) decay = 0;

    float wave = 1.0f + 0.3f * sinf(localT / 120.0f);
    float brightness = 255.0f * (0.7f + 0.3f * wave * decay);
    if (brightness > 255.0f) brightness = 255.0f;
    if (brightness < 80.0f)  brightness = 80.0f;

    tubeBrightness[i] = (uint8_t)brightness;
  }
}

// -------------------- Top-of-hour animation --------------------

void startTopOfHourAnimation() {
  topOfHourActive = true;
  tohPhase = TOH_PHASE_FADE_OUT;
  tohStartMs = millis();

  // init fades: random durations per tube
  uint32_t baseNow = tohStartMs;
  for (int i = 0; i < 6; i++) {
    tohFadeLevel[i] = 1.0f;
    tohFadeDurationMs[i] = 200 + random(0, 400); // 200–600 ms
    tohFadeStartMs[i] = baseNow + i * 80;
  }

  // init slides
  for (int i = 0; i < 6; i++) {
    tohSlideOffset[i] = random(3, 10);              // 3–9 steps above
    tohSlideDone[i]   = false;
    tohSlideLastStepMs[i] = tohStartMs;
    tohSlideStepMs[i] = 60 + random(0, 120);        // 60–180 ms per slide step
  }

  for (int i = 0; i < 6; i++) tubeBrightness[i] = 255;
}

void updateTopOfHourFadeOut() {
  uint32_t nowMs = millis();

  bool allDone = true;
  for (int i = 5; i >= 0; i--) {
    uint8_t tube = i;  // fade order: 5,4,3,2,1,0
    uint32_t start = tohFadeStartMs[tube];
    uint32_t dur   = tohFadeDurationMs[tube];

    if (nowMs <= start) {
      tohFadeLevel[tube] = 1.0f;
      allDone = false;
      continue;
    }
    uint32_t elapsed = nowMs - start;
    if (elapsed >= dur) {
      tohFadeLevel[tube] = 0.0f;
      continue;
    }

    float norm = 1.0f - (float)elapsed / (float)dur; // 1..0
    if (norm < 0) norm = 0;
    tohFadeLevel[tube] = norm;
    allDone = false;
  }

  allAnodesOff();

  for (uint8_t tube = 0; tube < 6; tube++) {
    if (tohFadeLevel[tube] <= 0.0f) continue;
    uint8_t finalDigit = getTubeFinalDigit(tube);
    setBCD(finalDigit);
    uint8_t eff = (uint8_t)(255.0f * tohFadeLevel[tube]);
    uint8_t old = tubeBrightness[tube];
    tubeBrightness[tube] = eff;
    digitalWrite(ANODE_PINS[tube], HIGH);
    tubeBrightness[tube] = old;
  }

  if (allDone) {
    tohPhase = TOH_PHASE_SLIDE_IN;
  }
}

void updateTopOfHourSlideIn() {
  uint32_t nowMs = millis();
  bool allDone = true;

  allAnodesOff();

  for (uint8_t tube = 0; tube < 6; tube++) {
    if (!tohSlideDone[tube]) allDone = false;

    if (!tohSlideDone[tube]) {
      if (nowMs - tohSlideLastStepMs[tube] >= tohSlideStepMs[tube]) {
        tohSlideLastStepMs[tube] = nowMs;
        if (tohSlideOffset[tube] > 0) {
          tohSlideOffset[tube]--;
        } else {
          tohSlideDone[tube] = true;
        }
      }
    }

    uint8_t finalDigit = getTubeFinalDigit(tube);
    int8_t offset = tohSlideOffset[tube];
    uint8_t displayDigit = finalDigit;
    if (offset > 0) {
      displayDigit = (finalDigit + offset) % 10;
    }

    setBCD(displayDigit);
    digitalWrite(ANODE_PINS[tube], HIGH);
  }

  if (allDone) {
    tohPhase = TOH_PHASE_DONE;
    topOfHourActive = false;
    mode = MODE_NORMAL;
  }
}

void updateTopOfHourAnimation() {
  switch (tohPhase) {
    case TOH_PHASE_FADE_OUT:
      updateTopOfHourFadeOut();
      break;
    case TOH_PHASE_SLIDE_IN:
      updateTopOfHourSlideIn();
      break;
    case TOH_PHASE_DONE:
      topOfHourActive = false;
      mode = MODE_NORMAL;
      break;
  }
}

// -------------------- Command API --------------------

void processCommand(String cmd) {
  cmd.trim();
  if (cmd.length() == 0) return;

  int firstSpace = cmd.indexOf(' ');
  String verb = (firstSpace == -1) ? cmd : cmd.substring(0, firstSpace);
  String args = (firstSpace == -1) ? ""  : cmd.substring(firstSpace + 1);

  verb.toUpperCase();

  // -------- ARM / FIRE legacy commands --------
  if (verb == "ARM") {
    rtcSyncArmed = true;
    Serial.println("OK ARM");
    return;
  }

  if (verb == "FIRE") {
    if (rtcSyncArmed) {
      Serial.flush();
      Serial.println("OK FIRE Setting RTC to compile time...");
      rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
      rtcSyncArmed = false;
      Serial.println("OK FIRE DONE");
    } else {
      Serial.println("ERR NotArmed");
    }
    return;
  }

  // -------------------- SET_TIME --------------------
  if (verb == "SET_TIME") {
    int y, mo, d, h, mi, s;
    int parsed = sscanf(args.c_str(), "%d %d %d %d %d %d", &y, &mo, &d, &h, &mi, &s);
    if (parsed == 6) {
      rtc.adjust(DateTime(y, mo, d, h, mi, s));
      readTimeFromRTC();
      Serial.println("OK");
    } else {
      Serial.println("ERR BadArgs");
    }
    return;
  }

  // -------------------- GET_TIME --------------------
  if (verb == "GET_TIME") {
    Serial.print("TIME ");
    Serial.print(HOUR); Serial.print(':');
    Serial.print(MINUTE); Serial.print(':');
    Serial.println(SECOND);
    return;
  }

  // -------------------- SET_BRIGHTNESS --------------------
  if (verb == "SET_BRIGHTNESS") {
    int b = args.toInt();
    if (b < 0) b = 0;
    if (b > 255) b = 255;
    userBrightness = (uint8_t)b;
    // Recalculate baseBrightness immediately based on current nightMode
    if (nightMode) {
      baseBrightness = (uint16_t)userBrightness * nightModeDim / 255;
    } else {
      baseBrightness = userBrightness;
    }
    Serial.println("OK");
    return;
  }

  // -------------------- SET_NIGHT_MODE --------------------
  if (verb == "SET_NIGHT_MODE") {
    int sH, eH, dim;
    int parsed = sscanf(args.c_str(), "%d %d %d", &sH, &eH, &dim);
    if (parsed == 3) {
      nightModeStart = sH;
      nightModeEnd   = eH;
      if (dim < 0) dim = 0;
      if (dim > 255) dim = 255;
      nightModeDim   = (uint8_t)dim;

      // Recompute baseBrightness given possible new dim factor
      if (nightMode) {
        baseBrightness = (uint16_t)userBrightness * nightModeDim / 255;
      } else {
        baseBrightness = userBrightness;
      }

      Serial.println("OK");
    } else {
      Serial.println("ERR BadArgs");
    }
    return;
  }

  // -------------------- SET_ANIMATION --------------------
  if (verb == "SET_ANIMATION") {
    args.trim();
    args.toUpperCase();
    if (args == "STARTUP_SLOT") {
      mode = MODE_STARTUP;
      startupAnimationDone = false;
      animTubeIndex = 0;
      animDigit = 0;
      animBounce = false;
      shuffleStartupOrder();
      Serial.println("OK");
    } else if (args == "MINIMAL") {
      currentAnimationProfile = ANIM_MINIMAL;
      Serial.println("OK");
    } else if (args == "FULL") {
      currentAnimationProfile = ANIM_FULL;
      Serial.println("OK");
    } else {
      Serial.println("ERR UnknownAnim");
    }
    return;
  }

  // -------------------- GET_STATUS --------------------
  if (verb == "GET_STATUS") {
    Serial.print("STATUS ");
    Serial.print("TIME=");
    Serial.print(HOUR); Serial.print(':');
    Serial.print(MINUTE); Serial.print(':');
    Serial.print(SECOND);
    Serial.print(" MODE=");
    Serial.print((int)mode);
    Serial.print(" BR=");
    Serial.print(baseBrightness);
    Serial.print(" NIGHT=");
    Serial.print(nightMode ? 1 : 0);
    Serial.print(" NSTART=");
    Serial.print(nightModeStart);
    Serial.print(" NEND=");
    Serial.print(nightModeEnd);
    Serial.print(" NDIM=");
    Serial.print(nightModeDim);
    Serial.print(" PROFILE=");
    Serial.println((int)currentAnimationProfile);
    return;
  }

  // -------------------- PING --------------------
  if (verb == "PING") {
    Serial.println("PONG");
    return;
  }

  // -------------------- Unknown --------------------
  Serial.println("ERR UnknownCommand");
}

// -------------------- Setup --------------------

void setup() {
  for (uint8_t i = 0; i < 6; i++) {
    pinMode(ANODE_PINS[i], OUTPUT);
    digitalWrite(ANODE_PINS[i], LOW);
  }
  for (uint8_t i = 0; i < 4; i++) {
    pinMode(BCD_PINS[i], OUTPUT);
    digitalWrite(BCD_PINS[i], LOW);
  }
  pinMode(HOUR_TENS_LED_PIN, OUTPUT);
  digitalWrite(HOUR_TENS_LED_PIN, LOW);

  Serial.begin(115200);
  if (Serial) {
    delay(50);
  }

  Serial.println("Nixie clock ready. Commands: SET_TIME, GET_TIME, SET_BRIGHTNESS, SET_NIGHT_MODE, SET_ANIMATION, GET_STATUS, ARM/FIRE, PING");

  Wire.begin();
  if (!rtc.begin()) {
    Serial.println("Couldn't find DS3231 RTC");
  }

  if (rtc.lostPower()) {
    Serial.println("RTC lost power, setting to compile time.");
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }

  initRandom();
  shuffleStartupOrder();

  readTimeFromRTC();

  lastDigitUpdateUs = micros();
  lastRTCUpdateMs   = millis();

  mode = MODE_STARTUP;
}

// -------------------- Main loop --------------------

void loop() {

  // Mode-based behavior
  switch (mode) {
    case MODE_STARTUP:
      updateStartupAnimation();
      break;

    case MODE_TOP_OF_HOUR:
      updateTopOfHourAnimation();
      break;

    case MODE_NORMAL:
      updateDisplay();
      break;
  }

  // Post-startup ripple brightness (affects MODE_NORMAL display)
  if (mode == MODE_NORMAL) {
    updateRippleBrightness();
  }

  // Serial command handler (host or ESP can use this)
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    processCommand(cmd);
  }

  // Periodically refresh time from RTC
  uint32_t nowMs = millis();
  if (nowMs - lastRTCUpdateMs >= RTC_UPDATE_INTERVAL_MS) {
    lastRTCUpdateMs = nowMs;
    readTimeFromRTC();

    // trigger top-of-hour animation at HH:00:00
    if (mode == MODE_NORMAL && MINUTE == 0 && SECOND == 0 && !topOfHourActive) {
      startTopOfHourAnimation();
      mode = MODE_TOP_OF_HOUR;
    }

    // Optional debug
    Serial.print("TIME ");
    Serial.print(HOUR);
    Serial.print(':');
    Serial.print(MINUTE);
    Serial.print(':');
    Serial.println(SECOND);
  }
}
