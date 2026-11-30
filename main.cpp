/**
 * @file main.cpp
 * @project AURA - Luxury Smart Fragrance & Ambient Ecosystem
 * @author Feyza Öztürk - Marmara Üniversitesi Elektrik-Elektronik Mühendisliği
 * 
 * @brief Tesla minimalistliğinden ilham alan temassız jest algılayıcı,
 * PWM kontrollü mikro-difüzör ve dinamik ambiyans aydınlatması yönetim sistemi.
 */

// --- Donanım Pin Tanımlamaları ---
const int PIN_DIFFUSER_PWM = 9;   // Mikro-Difüzör Piezo Sürücü (PWM Pini)
const int PIN_RGB_RED      = 6;   // Ambiyans Aydınlatması Kırmızı Kanal (PWM)
const int PIN_RGB_GREEN    = 5;   // Ambiyans Aydınlatması Yeşil Kanal (PWM)
const int PIN_RGB_BLUE     = 3;   // Ambiyans Aydınlatması Mavi Kanal (PWM)

// --- Lüks Koku ve Ambiyans Profilleri ---
enum class ScentProfile {
    SOLSTICE_GOLD,  // Gündüz / Enerji: Bergamot, Beyaz Çay, Mandalina
    VELVET_AMBER,   // Akşam / Lüks: Madagaskar Vanilyası, Amber, Sandal Ağacı
    MIDNIGHT_SILK   // Gece / Rahatlama: Fransız Lavantası, Kaşmir, İris
};

// Aktif profil durumu
ScentProfile currentProfile = ScentProfile::SOLSTICE_GOLD;

// --- Ambiyans Işığı Renk Fonksiyonu (PWM 0-255) ---
void setAmbientLight(int red, int green, int blue) {
    analogWrite(PIN_RGB_RED, red);
    analogWrite(PIN_RGB_GREEN, green);
    analogWrite(PIN_RGB_BLUE, blue);
}

// --- Mikro-Difüzör Güç Fonksiyonu (PWM ile Buhar Yoğunluğu) ---
void setDiffuserPower(int powerPercent) {
    // 0-100 arası yüzdeyi 0-255 arası PWM sinyaline dönüştürür (Mapping)
    int pwmValue = (powerPercent * 255) / 100;
    analogWrite(PIN_DIFFUSER_PWM, pwmValue);
}

// --- Profil Değiştirme Motoru ---
void applyProfile(ScentProfile profile) {
    currentProfile = profile;

    switch (currentProfile) {
        case ScentProfile::SOLSTICE_GOLD:
            // Sıcak Şampanya Işığı & %65 Difüzyon
            setAmbientLight(255, 195, 80);
            setDiffuserPower(65);
            break;

        case ScentProfile::VELVET_AMBER:
            // Sıcak Gül Kurusu & %80 Difüzyon
            setAmbientLight(255, 110, 140);
            setDiffuserPower(80);
            break;

        case ScentProfile::MIDNIGHT_SILK:
            // Loş Ametist Moru & %45 Difüzyon
            setAmbientLight(150, 90, 240);
            setDiffuserPower(45);
            break;
    }
}

void setup() {
    // Pin çıkış modlarının atanması
    pinMode(PIN_DIFFUSER_PWM, OUTPUT);
    pinMode(PIN_RGB_RED, OUTPUT);
    pinMode(PIN_RGB_GREEN, OUTPUT);
    pinMode(PIN_RGB_BLUE, OUTPUT);

    // Başlangıç profili: Solstice Gold
    applyProfile(ScentProfile::SOLSTICE_GOLD);
}

void loop() {
    // Gerçek donanımda el hareketi (I2C APDS-9960) jestini burada dinler.
    // Simülasyon döngüsü: Profiller arası geçiş testi
    applyProfile(ScentProfile::SOLSTICE_GOLD);
    delay(4000);

    applyProfile(ScentProfile::VELVET_AMBER);
    delay(4000);

    applyProfile(ScentProfile::MIDNIGHT_SILK);
    delay(4000);
}
