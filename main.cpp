/**
 * @file main.cpp
 * @project AURA - Luxury Smart Fragrance & Ambient Ecosystem
 * @author Feyza Öztürk - Marmara University Electrical & Electronics Engineering
 * 
 * @brief Tesla-inspired touchless gesture-controlled smart console,
 * PWM-driven micro-diffuser, and dynamic ambient lighting control system.
 */

// --- Hardware Pin Definitions ---
const int PIN_DIFFUSER_PWM = 9;   // Piezoelectric Micro-Diffuser Driver (PWM Pin)
const int PIN_RGB_RED      = 6;   // Ambient Glass Light Red Channel (PWM)
const int PIN_RGB_GREEN    = 5;   // Ambient Glass Light Green Channel (PWM)
const int PIN_RGB_BLUE     = 3;   // Ambient Glass Light Blue Channel (PWM)

// --- Luxury Fragrance & Ambience Profiles ---
enum class ScentProfile {
    SOLSTICE_GOLD,  // Day / Energize: Bergamot, White Tea, Mandarin
    VELVET_AMBER,   // Evening / Luxury: Madagascar Vanilla, Amber, Sandalwood
    MIDNIGHT_SILK   // Night / Relaxation: French Lavender, Cashmere Woods, Iris
};

// Current active system profile
ScentProfile currentProfile = ScentProfile::SOLSTICE_GOLD;

// --- Ambient Light Color Modulation (PWM 0-255) ---
void setAmbientLight(int red, int green, int blue) {
    analogWrite(PIN_RGB_RED, red);
    analogWrite(PIN_RGB_GREEN, green);
    analogWrite(PIN_RGB_BLUE, blue);
}

// --- Micro-Diffuser Power Modulation (Aerosol Mist Density via PWM) ---
void setDiffuserPower(int powerPercent) {
    // Maps 0-100% duty cycle to 8-bit PWM value (0-255)
    int pwmValue = (powerPercent * 255) / 100;
    analogWrite(PIN_DIFFUSER_PWM, pwmValue);
}

// --- State Machine Transition Engine ---
void applyProfile(ScentProfile profile) {
    currentProfile = profile;

    switch (currentProfile) {
        case ScentProfile::SOLSTICE_GOLD:
            // Warm Champagne Gold Glow & 65% Diffusion Power
            setAmbientLight(255, 195, 80);
            setDiffuserPower(65);
            break;

        case ScentProfile::VELVET_AMBER:
            // Warm Rose Amber Glow & 80% Diffusion Power
            setAmbientLight(255, 110, 140);
            setDiffuserPower(80);
            break;

        case ScentProfile::MIDNIGHT_SILK:
            // Deep Amethyst Violet Glow & 45% Diffusion Power
            setAmbientLight(150, 90, 240);
            setDiffuserPower(45);
            break;
    }
}

void setup() {
    // Initialize GPIO pin modes
    pinMode(PIN_DIFFUSER_PWM, OUTPUT);
    pinMode(PIN_RGB_RED, OUTPUT);
    pinMode(PIN_RGB_GREEN, OUTPUT);
    pinMode(PIN_RGB_BLUE, OUTPUT);

    // Initial boot state: Solstice Gold
    applyProfile(ScentProfile::SOLSTICE_GOLD);
}

void loop() {
    // In hardware deployment, APDS-9960 gesture events are handled here via I2C.
    // Demonstration loop: transitions between ambient profiles
    applyProfile(ScentProfile::SOLSTICE_GOLD);
    delay(4000);

    applyProfile(ScentProfile::VELVET_AMBER);
    delay(4000);

    applyProfile(ScentProfile::MIDNIGHT_SILK);
    delay(4000);
}
