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
 * Status: compiles for Arduino Uno; not yet tested on physical hardware.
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

// --- Mist timing ---------------------------------------------------------------
// The mist module runs at its own ~110 kHz resonance internally.
// We only switch it on/off slowly: e.g. 65% duty = 6.5 s on, 3.5 s off.
const unsigned long MIST_CYCLE_MS = 10000;

// --- Fragrance profiles --------------------------------------------------------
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

// --- State ---------------------------------------------------------------------
SparkFun_APDS9960 gestureSensor;
bool gestureSensorReady = false;
uint8_t currentProfile = 0;
bool mistEnabled = true;
unsigned long mistCycleStart = 0;

// --- Outputs -------------------------------------------------------------------
void applyLighting(const ScentProfile& profile) {
    analogWrite(PIN_LED_RED, profile.red);
    analogWrite(PIN_LED_GREEN, profile.green);
    analogWrite(PIN_LED_BLUE, profile.blue);
}

void selectProfile(uint8_t index) {
    currentProfile = index;
    applyLighting(PROFILES[currentProfile]);
    mistCycleStart = millis();  // restart the mist cycle for the new profile

    Serial.print(F("Profile: "));
    Serial.println(PROFILES[currentProfile].name);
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

// --- Input ---------------------------------------------------------------------
void handleGesture() {
    if (!gestureSensorReady || !gestureSensor.isGestureAvailable()) {
        return;
    }
    switch (gestureSensor.readGesture()) {
        case DIR_RIGHT:  // next profile
            selectProfile((currentProfile + 1) % PROFILE_COUNT);
            break;
        case DIR_LEFT:   // previous profile
            selectProfile((currentProfile + PROFILE_COUNT - 1) % PROFILE_COUNT);
            break;
        case DIR_UP:     // fragrance on
            mistEnabled = true;
            mistCycleStart = millis();
            Serial.println(F("Mist: ON"));
            break;
        case DIR_DOWN:   // fragrance off (lighting stays on)
            mistEnabled = false;
            Serial.println(F("Mist: OFF"));
            break;
        default:
            break;
    }
}

// --- Arduino entry points ------------------------------------------------------
void setup() {
    Serial.begin(9600);

    pinMode(PIN_MIST_MOSFET, OUTPUT);
    pinMode(PIN_LED_RED, OUTPUT);
    pinMode(PIN_LED_GREEN, OUTPUT);
    pinMode(PIN_LED_BLUE, OUTPUT);
    digitalWrite(PIN_MIST_MOSFET, LOW);

    // Polling mode (no interrupt pin) keeps the wiring simple.
    gestureSensorReady = gestureSensor.init() && gestureSensor.enableGestureSensor(false);
    if (!gestureSensorReady) {
        Serial.println(F("APDS-9960 not found - running fixed profile."));
    }

    selectProfile(0);
}

void loop() {
    handleGesture();
    updateMist();
}
