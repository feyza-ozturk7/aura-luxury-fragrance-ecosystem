/**
 * @file main.cpp
 * @project AURA - Smart Fragrance & Ambient Lighting Console
 * @author Feyza Öztürk - Marmara University, Electrical & Electronics Engineering
 *
 * @brief Phase 1 firmware for the AURA base console (Arduino Uno).
 *        - Reads left/right/up/down hand gestures from an APDS-9960 sensor (I2C)
 *        - Sets ambient RGB lighting through MOSFET-driven PWM channels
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
const unsigned long MIST_CYCLE_MS = 10000;
const unsigned long DEBOUNCE_MS   = 50;

// --- Fragrance profiles ------------------------------------------------------
struct ScentProfile {
    const char* name;
    uint8_t red;
    uint8_t green;
    uint8_t blue;
    uint8_t mistDutyPercent;  // 0-100
};

const ScentProfile PROFILES[] = {
    {"Solstice Gold", 255, 195,  80, 65},  // Day: bergamot, white tea, mandarin
    {"Velvet Amber",  255, 110, 140, 80},  // Evening: vanilla, amber, sandalwood
    {"Midnight Silk", 150,  90, 240, 45},  // Night: lavender, cashmere, iris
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
unsigned long mistCycleStart = 0;

// --- Outputs & actions -------------------------------------------------------
void applyLighting(const ScentProfile& profile) {
    analogWrite(PIN_LED_RED, profile.red);
    analogWrite(PIN_LED_GREEN, profile.green);
    analogWrite(PIN_LED_BLUE, profile.blue);
}

void selectProfile(uint8_t index) {
    currentProfile = index;
    const ScentProfile& p = PROFILES[currentProfile];
    applyLighting(p);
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

void nextProfile() {
    selectProfile((currentProfile + 1) % PROFILE_COUNT);
}

void prevProfile() {
    selectProfile((currentProfile + PROFILE_COUNT - 1) % PROFILE_COUNT);
}

void setMistEnabled(bool enabled) {
    mistEnabled = enabled;
    if (mistEnabled) {
        mistCycleStart = millis();
        Serial.println(F("Mist: ON"));
    } else {
        digitalWrite(PIN_MIST_MOSFET, LOW);
        Serial.println(F("Mist: OFF (ambient light stays on)"));
    }
}

// Non-blocking: called every loop, decides whether the mist should be on now.
void updateMist() {
    if (!mistEnabled) {
        digitalWrite(PIN_MIST_MOSFET, LOW);
        return;
    }
    unsigned long elapsed = (millis() - mistCycleStart) % MIST_CYCLE_MS;
    unsigned long onTime  = MIST_CYCLE_MS * PROFILES[currentProfile].mistDutyPercent / 100;
    digitalWrite(PIN_MIST_MOSFET, elapsed < onTime ? HIGH : LOW);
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

    selectProfile(0);
}

void loop() {
    handleGesture();
    handleButtons();
    updateMist();
}
