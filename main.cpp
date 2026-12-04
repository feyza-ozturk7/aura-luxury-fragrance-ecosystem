/**
 * @file main.cpp
 * @project AURA - Smart Fragrance & Ambient Lighting Console
 * @author Feyza Öztürk - Marmara University, Electrical & Electronics Engineering
 *
 * @brief Phase 1 firmware for the AURA base console (Arduino Uno).
 *        - Reads left/right/up/down hand gestures from an APDS-9960 sensor (I2C)
 *        - Sets ambient RGB lighting through MOSFET-driven PWM channels,
 *          fading smoothly (non-blocking) between fragrance profiles
 *        - Switches a ready-made ultrasonic mist module on/off through a MOSFET,
 *          using a slow, non-blocking duty cycle to control fragrance intensity
 *
 *        - Optional active-LOW pushbuttons (D2/D4/D7/D8) simulate the four
 *          gestures in Wokwi or on a breadboard when APDS-9960 is absent
 *
 * Status: compiles for Arduino Uno and runs in Wokwi simulation;
 *         not yet tested on physical hardware.
 * Library: "SparkFun APDS9960 RGB and Gesture Sensor" (Arduino Library Manager)
 */

#include <Arduino.h>
#include <Wire.h>
#include <EEPROM.h>
#include <SparkFun_APDS9960.h>

// --- Pin definitions ---------------------------------------------------------
const uint8_t PIN_MIST_MOSFET = 9;  // Gate of MOSFET that powers the mist module
const uint8_t PIN_LED_RED     = 6;  // PWM -> MOSFET -> LED strip red channel
const uint8_t PIN_LED_GREEN   = 5;  // PWM -> MOSFET -> LED strip green channel
const uint8_t PIN_LED_BLUE    = 3;  // PWM -> MOSFET -> LED strip blue channel

// Optional pushbuttons (INPUT_PULLUP, active-LOW) for Wokwi / breadboard testing
const uint8_t PIN_BTN_LEFT    = 2;  // Swipe left  -> previous profile
const uint8_t PIN_BTN_RIGHT   = 4;  // Swipe right -> next profile
const uint8_t PIN_BTN_UP      = 7;  // Swipe up    -> fragrance on
const uint8_t PIN_BTN_DOWN    = 8;  // Swipe down  -> fragrance off

// --- Timing constants --------------------------------------------------------
// The mist module runs at its own ~110 kHz resonance internally.
// We only switch it on/off slowly: e.g. 65% duty = 6.5 s on, 3.5 s off.
const unsigned long MIST_CYCLE_MS    = 10000;
const unsigned long DEBOUNCE_MS      = 50;
const unsigned long FADE_DURATION_MS = 800;   // smooth colour transition between profiles
const unsigned long BREATHE_PERIOD_MS = 4000; // ambient breathing cycle when mist is off
const uint8_t BREATHE_MIN_PCT        = 40;    // minimum relative brightness during breathing
const uint8_t DEFAULT_SLEEP_MIN      = 30;    // auto-disable mist after 30 min (0 = disabled)
const uint8_t MAX_SLEEP_MIN          = 240;

// --- Persistent settings (EEPROM) --------------------------------------------
// Layout: [0] magic marker, [1] profile index, [2] mist enabled (0/1),
//         [3] brightness (10-100%), [4] sleep timer in minutes (0-240),
//         [5] idle breathing enabled (0/1).
const int     EEPROM_ADDR_MAGIC   = 0;
const int     EEPROM_ADDR_PROFILE = 1;
const int     EEPROM_ADDR_MIST    = 2;
const int     EEPROM_ADDR_BRIGHT  = 3;
const int     EEPROM_ADDR_TIMER   = 4;
const int     EEPROM_ADDR_BREATHE = 5;
const uint8_t EEPROM_MAGIC        = 0xA7;

// --- Fragrance profiles ------------------------------------------------------
struct ScentProfile {
    const char* name;
    uint8_t red;
    uint8_t green;
    uint8_t blue;
    uint8_t mistDutyPercent;  // 0-100
};

const ScentProfile PROFILES[] = {
    {"Solstice Gold",   255, 195,  80, 65},  // Day: bergamot, white tea, mandarin
    {"Velvet Amber",    255, 110, 140, 80},  // Evening: vanilla, amber, sandalwood
    {"Midnight Silk",   150,  90, 240, 45},  // Night: lavender, cashmere, iris
    {"Viva La Vita",    255, 105,  75, 60},  // Day/Fruity: apple, pink grapefruit, mandarin, magnolia, vanilla
    {"Red Temptation",  255,  45,  20, 75},  // Evening/Gourmand: saffron, bitter orange, praline, jasmine, amber, musk
};
const uint8_t PROFILE_COUNT = sizeof(PROFILES) / sizeof(PROFILES[0]);

// --- Button debounce state ---------------------------------------------------
struct ButtonState {
    uint8_t pin;
    bool lastReading;
    bool stableState;
    unsigned long lastChangeMs;
};

ButtonState buttons[] = {
    {PIN_BTN_LEFT,  HIGH, HIGH, 0},
    {PIN_BTN_RIGHT, HIGH, HIGH, 0},
    {PIN_BTN_UP,    HIGH, HIGH, 0},
    {PIN_BTN_DOWN,  HIGH, HIGH, 0},
};
const uint8_t BUTTON_COUNT = sizeof(buttons) / sizeof(buttons[0]);

// --- System state ------------------------------------------------------------
SparkFun_APDS9960 gestureSensor;
bool gestureSensorReady = false;
uint8_t currentProfile = 0;
bool mistEnabled = true;
bool mistOutputOn = false;  // last level written to the mist MOSFET
unsigned long mistCycleStart = 0;
unsigned long mistSessionStart = 0;  // when mist was last enabled (for sleep timer)
uint8_t sleepTimerMin = DEFAULT_SLEEP_MIN;
uint8_t brightnessPercent = 100;     // 10-100%

// Idle breathing state (active when mist is disabled and breatheEnabled is true)
bool breatheEnabled = true;
uint8_t breatheScale = 100;          // 40-100% envelope applied on top of brightnessPercent
unsigned long breatheStartMs = 0;

// Smooth colour transition state (stores unscaled profile RGB values)
uint8_t currentRgb[3] = {0, 0, 0};
uint8_t fadeFrom[3]   = {0, 0, 0};
unsigned long fadeStartMs = 0;
bool fading = false;

// --- Outputs & actions -------------------------------------------------------
void applyPwmOutputs() {
    uint16_t scale = (uint16_t)brightnessPercent * breatheScale;  // 0..10000
    analogWrite(PIN_LED_RED,   (uint8_t)((uint32_t)currentRgb[0] * scale / 10000UL));
    analogWrite(PIN_LED_GREEN, (uint8_t)((uint32_t)currentRgb[1] * scale / 10000UL));
    analogWrite(PIN_LED_BLUE,  (uint8_t)((uint32_t)currentRgb[2] * scale / 10000UL));
}

void writeRgb(uint8_t r, uint8_t g, uint8_t b) {
    currentRgb[0] = r;
    currentRgb[1] = g;
    currentRgb[2] = b;
    applyPwmOutputs();
}

// Begins a non-blocking fade from the colour currently shown to the profile colour.
// If instant is true the colour is applied immediately (used at boot).
void startFade(const ScentProfile& profile, bool instant) {
    if (instant) {
        fading = false;
        writeRgb(profile.red, profile.green, profile.blue);
        return;
    }
    fadeFrom[0] = currentRgb[0];
    fadeFrom[1] = currentRgb[1];
    fadeFrom[2] = currentRgb[2];
    fadeStartMs = millis();
    fading = true;
}

// Non-blocking: called every loop, moves the LED colour one step along the fade.
void updateFade() {
    if (!fading) {
        return;
    }
    const ScentProfile& p = PROFILES[currentProfile];
    const uint8_t target[3] = {p.red, p.green, p.blue};
    unsigned long elapsed = millis() - fadeStartMs;

    if (elapsed >= FADE_DURATION_MS) {
        fading = false;
        writeRgb(target[0], target[1], target[2]);
        return;
    }

    uint8_t rgb[3];
    for (uint8_t i = 0; i < 3; i++) {
        long delta = (long)target[i] - (long)fadeFrom[i];
        rgb[i] = (uint8_t)((long)fadeFrom[i] + delta * (long)elapsed / (long)FADE_DURATION_MS);
    }
    writeRgb(rgb[0], rgb[1], rgb[2]);
}

// Non-blocking integer smoothstep breathing wave when mist is off (ambient-only mode).
void updateBreathing() {
    if (mistEnabled || !breatheEnabled) {
        if (breatheScale != 100) {
            breatheScale = 100;
            applyPwmOutputs();
        }
        return;
    }
    const unsigned long half = BREATHE_PERIOD_MS / 2;
    unsigned long phase = (millis() - breatheStartMs) % BREATHE_PERIOD_MS;
    unsigned long x = (phase < half)
        ? (half - phase) * 255UL / half
        : (phase - half) * 255UL / half;
    // Cubic smoothstep: 3x^2 - 2x^3 normalized to 0..255 (zero slope at peaks/valleys)
    unsigned long s = x * x * (765UL - 2UL * x) / 65025UL;
    uint8_t newScale = BREATHE_MIN_PCT + (uint8_t)(s * (100UL - BREATHE_MIN_PCT) / 255UL);
    if (newScale != breatheScale) {
        breatheScale = newScale;
        applyPwmOutputs();
    }
}

void selectProfile(uint8_t index, bool instant = false) {
    currentProfile = index;
    const ScentProfile& p = PROFILES[currentProfile];
    startFade(p, instant);
    mistCycleStart = millis();  // restart the mist cycle for the new profile

    Serial.print(F("Profile: "));
    Serial.print(p.name);
    Serial.print(F(" | RGB("));
    Serial.print(p.red);
    Serial.print(F(", "));
    Serial.print(p.green);
    Serial.print(F(", "));
    Serial.print(p.blue);
    Serial.print(F(") | Mist duty: "));
    Serial.print(p.mistDutyPercent);
    Serial.println(F("%"));
}

// EEPROM.update() only writes when the value differs, which limits flash wear.
void saveSettings() {
    EEPROM.update(EEPROM_ADDR_MAGIC, EEPROM_MAGIC);
    EEPROM.update(EEPROM_ADDR_PROFILE, currentProfile);
    EEPROM.update(EEPROM_ADDR_MIST, mistEnabled ? 1 : 0);
    EEPROM.update(EEPROM_ADDR_BRIGHT, brightnessPercent);
    EEPROM.update(EEPROM_ADDR_TIMER, sleepTimerMin);
    EEPROM.update(EEPROM_ADDR_BREATHE, breatheEnabled ? 1 : 0);
}

// Restores the last settings; falls back to defaults if invalid.
void loadSettings() {
    if (EEPROM.read(EEPROM_ADDR_MAGIC) != EEPROM_MAGIC) {
        return;
    }
    uint8_t profile = EEPROM.read(EEPROM_ADDR_PROFILE);
    uint8_t mist    = EEPROM.read(EEPROM_ADDR_MIST);
    uint8_t bright  = EEPROM.read(EEPROM_ADDR_BRIGHT);
    uint8_t timer   = EEPROM.read(EEPROM_ADDR_TIMER);
    uint8_t breathe = EEPROM.read(EEPROM_ADDR_BREATHE);
    if (profile < PROFILE_COUNT) {
        currentProfile = profile;
    }
    mistEnabled = (mist != 0);
    if (bright >= 10 && bright <= 100) {
        brightnessPercent = bright;
    }
    if (timer <= MAX_SLEEP_MIN) {
        sleepTimerMin = timer;
    }
    breatheEnabled = (breathe != 0);
}

void nextProfile() {
    selectProfile((currentProfile + 1) % PROFILE_COUNT);
    saveSettings();
}

void prevProfile() {
    selectProfile((currentProfile + PROFILE_COUNT - 1) % PROFILE_COUNT);
    saveSettings();
}

void setBrightness(uint8_t percent) {
    if (percent < 10)  percent = 10;
    if (percent > 100) percent = 100;
    brightnessPercent = percent;
    applyPwmOutputs();
    saveSettings();
    Serial.print(F("Brightness: "));
    Serial.print(brightnessPercent);
    Serial.println(F("%"));
}

void setSleepTimer(uint8_t minutes) {
    sleepTimerMin = minutes;
    if (mistEnabled) {
        mistSessionStart = millis();
    }
    saveSettings();
    if (sleepTimerMin == 0) {
        Serial.println(F("Sleep timer: OFF (continuous)"));
    } else {
        Serial.print(F("Sleep timer: "));
        Serial.print(sleepTimerMin);
        Serial.println(F(" min"));
    }
}

void setBreatheEnabled(bool enabled) {
    breatheEnabled = enabled;
    breatheStartMs = millis();
    saveSettings();
    Serial.println(breatheEnabled ? F("Idle breathing: ON") : F("Idle breathing: OFF"));
}

// Writes the mist MOSFET only when the output actually changes, and logs the change.
void setMistOutput(bool on) {
    if (on == mistOutputOn) {
        return;
    }
    mistOutputOn = on;
    digitalWrite(PIN_MIST_MOSFET, on ? HIGH : LOW);
    Serial.println(on ? F("Mist output: ON") : F("Mist output: OFF"));
}

void setMistEnabled(bool enabled, bool persist = true) {
    mistEnabled = enabled;
    unsigned long now = millis();
    if (mistEnabled) {
        mistCycleStart = now;
        mistSessionStart = now;
        Serial.println(F("Mist: ENABLED"));
    } else {
        setMistOutput(false);
        breatheStartMs = now;  // start breathing smoothly from 100% envelope
        Serial.println(F("Mist: DISABLED (ambient breathing light stays on)"));
    }
    if (persist) {
        saveSettings();
    }
}

// Non-blocking: called every loop, decides whether the mist should be on now.
void updateMist() {
    if (!mistEnabled) {
        setMistOutput(false);
        return;
    }
    unsigned long now = millis();
    if (sleepTimerMin > 0 && (now - mistSessionStart) >= (unsigned long)sleepTimerMin * 60000UL) {
        Serial.println(F("Sleep timer expired - auto-disabling mist"));
        setMistEnabled(false, false);  // keep user's saved preference for next boot
        return;
    }
    unsigned long elapsed = (now - mistCycleStart) % MIST_CYCLE_MS;
    unsigned long onTime  = MIST_CYCLE_MS * PROFILES[currentProfile].mistDutyPercent / 100;
    setMistOutput(elapsed < onTime);
}

// --- Inputs ------------------------------------------------------------------
void handleGesture() {
    if (!gestureSensorReady || !gestureSensor.isGestureAvailable()) {
        return;
    }
    switch (gestureSensor.readGesture()) {
        case DIR_RIGHT:
            nextProfile();
            break;
        case DIR_LEFT:
            prevProfile();
            break;
        case DIR_UP:
            setMistEnabled(true);
            break;
        case DIR_DOWN:
            setMistEnabled(false);
            break;
        default:
            break;
    }
}

bool wasButtonPressed(ButtonState& btn) {
    bool reading = digitalRead(btn.pin);
    unsigned long now = millis();

    if (reading != btn.lastReading) {
        btn.lastChangeMs = now;
        btn.lastReading = reading;
    }

    if ((now - btn.lastChangeMs) >= DEBOUNCE_MS && reading != btn.stableState) {
        btn.stableState = reading;
        if (btn.stableState == LOW) {
            return true;
        }
    }
    return false;
}

void handleButtons() {
    if (wasButtonPressed(buttons[0])) prevProfile();
    if (wasButtonPressed(buttons[1])) nextProfile();
    if (wasButtonPressed(buttons[2])) setMistEnabled(true);
    if (wasButtonPressed(buttons[3])) setMistEnabled(false);
}

// Parses a non-negative integer after a prefix (e.g. "b 40" -> 40), or returns -1.
int parseUintAfterSpace(const char* s) {
    while (*s == ' ') {
        s++;
    }
    if (*s == '\0') {
        return -1;
    }
    int val = 0;
    while (*s != '\0') {
        if (*s < '0' || *s > '9') {
            return -1;
        }
        val = val * 10 + (*s - '0');
        if (val > 1000) {
            return -1;
        }
        s++;
    }
    return val;
}

void printStatus() {
    const ScentProfile& p = PROFILES[currentProfile];
    Serial.print(F("Active ["));
    Serial.print(currentProfile + 1);
    Serial.print(F("/"));
    Serial.print(PROFILE_COUNT);
    Serial.print(F("]: "));
    Serial.print(p.name);
    Serial.print(F(" | RGB("));
    Serial.print(currentRgb[0]);
    Serial.print(F(", "));
    Serial.print(currentRgb[1]);
    Serial.print(F(", "));
    Serial.print(currentRgb[2]);
    Serial.print(F(") @ "));
    Serial.print(brightnessPercent);
    Serial.print(F("% | Mist: "));
    Serial.print(mistEnabled ? F("ENABLED") : F("DISABLED"));
    Serial.print(F(" (output "));
    Serial.print(mistOutputOn ? F("ON") : F("OFF"));
    Serial.print(F(", "));
    Serial.print(p.mistDutyPercent);
    Serial.print(F("% duty) | Breathe: "));
    Serial.print(breatheEnabled ? F("ON") : F("OFF"));
    Serial.print(F(" | Timer: "));
    if (sleepTimerMin == 0) {
        Serial.println(F("OFF"));
    } else {
        Serial.print(sleepTimerMin);
        Serial.println(F(" min"));
    }
}

void printHelp() {
    Serial.println(F("Commands: 1-5 profile | n/p next/prev | on/off mist | b 10-100 / dim / bright | breathe | t 0-240 timer | s status | h help"));
    for (uint8_t i = 0; i < PROFILE_COUNT; i++) {
        Serial.print(F("  "));
        Serial.print(i + 1);
        Serial.print(F(": "));
        Serial.println(PROFILES[i].name);
    }
}

void processSerialCommand(const char* cmd) {
    if (cmd[0] == '\0') {
        return;
    }
    if (cmd[1] == '\0' && cmd[0] >= '1' && cmd[0] < ('1' + PROFILE_COUNT)) {
        selectProfile((uint8_t)(cmd[0] - '1'));
        saveSettings();
    } else if (strcmp(cmd, "n") == 0 || strcmp(cmd, "next") == 0) {
        nextProfile();
    } else if (strcmp(cmd, "p") == 0 || strcmp(cmd, "prev") == 0) {
        prevProfile();
    } else if (strcmp(cmd, "on") == 0) {
        setMistEnabled(true);
    } else if (strcmp(cmd, "off") == 0) {
        setMistEnabled(false);
    } else if (strcmp(cmd, "dim") == 0) {
        setBrightness(25);
    } else if (strcmp(cmd, "bright") == 0) {
        setBrightness(100);
    } else if (strcmp(cmd, "breathe") == 0) {
        setBreatheEnabled(!breatheEnabled);
    } else if (cmd[0] == 'b' && cmd[1] == ' ') {
        int val = parseUintAfterSpace(cmd + 2);
        if (val >= 10 && val <= 100) {
            setBrightness((uint8_t)val);
        } else {
            Serial.println(F("Usage: b <10-100> (or 'dim' / 'bright')"));
        }
    } else if (cmd[0] == 't' && cmd[1] == ' ') {
        int val = parseUintAfterSpace(cmd + 2);
        if (val >= 0 && val <= MAX_SLEEP_MIN) {
            setSleepTimer((uint8_t)val);
        } else {
            Serial.println(F("Usage: t <0-240> minutes (0 disables sleep timer)"));
        }
    } else if (strcmp(cmd, "s") == 0 || strcmp(cmd, "status") == 0) {
        printStatus();
    } else if (strcmp(cmd, "h") == 0 || strcmp(cmd, "help") == 0 || strcmp(cmd, "?") == 0) {
        printHelp();
    } else {
        Serial.print(F("Unknown command: "));
        Serial.println(cmd);
        Serial.println(F("Type 'help' for available commands."));
    }
}

// Non-blocking line reader for Serial Monitor commands.
void handleSerial() {
    static char buf[20];
    static uint8_t len = 0;

    while (Serial.available() > 0) {
        char c = (char)Serial.read();
        if (c == '\r' || c == '\n') {
            while (len > 0 && buf[len - 1] == ' ') {
                len--;
            }
            if (len > 0) {
                buf[len] = '\0';
                processSerialCommand(buf);
                len = 0;
            }
        } else if (c == ' ' && len == 0) {
            // skip leading spaces
        } else if (len < sizeof(buf) - 1) {
            if (c >= 'A' && c <= 'Z') {
                c = (char)(c - 'A' + 'a');
            }
            buf[len++] = c;
        }
    }
}

// --- Arduino entry points ----------------------------------------------------
void setup() {
    Serial.begin(9600);

    pinMode(PIN_MIST_MOSFET, OUTPUT);
    pinMode(PIN_LED_RED, OUTPUT);
    pinMode(PIN_LED_GREEN, OUTPUT);
    pinMode(PIN_LED_BLUE, OUTPUT);
    digitalWrite(PIN_MIST_MOSFET, LOW);

    for (uint8_t i = 0; i < BUTTON_COUNT; i++) {
        pinMode(buttons[i].pin, INPUT_PULLUP);
    }

    // Polling mode (no interrupt pin) keeps the wiring simple.
    gestureSensorReady = gestureSensor.init() && gestureSensor.enableGestureSensor(false);
    if (!gestureSensorReady) {
        Serial.println(F("APDS-9960 not found - using pushbutton controls (D2/D4/D7/D8)."));
    }

    loadSettings();  // restore saved settings before applying outputs
    unsigned long now = millis();
    mistSessionStart = now;
    breatheStartMs = now;
    selectProfile(currentProfile, true);  // boot colour is applied instantly (no fade from black)
    Serial.println(F("Type 'help' in Serial Monitor for commands."));
}

void loop() {
    handleGesture();
    handleButtons();
    handleSerial();
    updateFade();
    updateBreathing();
    updateMist();
}
