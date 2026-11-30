# ✨ AURA: Smart Fragrance & Ambient Lighting Console

> **Marmara University – Electrical & Electronics Engineering**
> *Developer:* **Feyza Öztürk**

AURA is a beauty-tech project that combines fragrance with ambient lighting, inspired by the minimalist interiors of modern electric cars. A hand gesture changes the fragrance profile; the console sets the matching light color and fragrance intensity.

**Current status:** Phase 1 firmware compiles for Arduino Uno. It has **not yet been tested on physical hardware**.

---

## 🌸 Fragrance Profiles

| Profile | Scent Notes | Light (R, G, B) | Mist Duty Cycle |
| :--- | :--- | :---: | :---: |
| **Solstice Gold** | Bergamot, White Tea, Mandarin | 255, 195, 80 | 65% |
| **Velvet Amber** | Vanilla, Amber, Sandalwood | 255, 110, 140 | 80% |
| **Midnight Silk** | Lavender, Cashmere, Iris | 150, 90, 240 | 45% |

## 👋 Gesture Controls

| Gesture | Action |
| :--- | :--- |
| Swipe right | Next profile |
| Swipe left | Previous profile |
| Swipe up | Fragrance on |
| Swipe down | Fragrance off (light stays on) |

---

## ⚡ Hardware

| Component | Arduino Uno Pin | Notes |
| :--- | :---: | :--- |
| APDS-9960 gesture sensor | A4 (SDA), A5 (SCL) | 3.3 V device – use a 3.3 V supply and an I2C level shifter |
| Ultrasonic mist module (5 V) | D9 → MOSFET gate | Logic-level N-MOSFET (e.g. IRLZ44N) switches the module's ground |
| RGB LED strip (12 V) – Red | D6 → MOSFET gate | One logic-level MOSFET per color channel |
| RGB LED strip (12 V) – Green | D5 → MOSFET gate | |
| RGB LED strip (12 V) – Blue | D3 → MOSFET gate | |

An Arduino pin can only supply about 20 mA, so the mist module and LED strip are driven through MOSFETs instead of directly from the pins. Each MOSFET gate gets a 220 Ω series resistor and a 10 kΩ pull-down resistor.

---

## 🔬 Engineering Notes

**Why the mist is switched on/off instead of "PWM-driven":**
An ultrasonic atomizer must vibrate at its resonant frequency (~110 kHz), which the ready-made mist module generates itself. Arduino's `analogWrite()` runs at only ~490 Hz, so it cannot drive the piezo directly. Instead, the firmware switches the whole module on and off over a slow 10 s cycle. The fraction of time it is on is the duty cycle:

$$D = \frac{T_{on}}{T_{cycle}}$$

For example, Solstice Gold uses D = 0.65 → 6.5 s on, 3.5 s off. Average fragrance output is roughly proportional to D.

**Non-blocking timing:** The firmware uses `millis()` instead of `delay()`, so the gesture sensor keeps being read while the mist cycle runs.

---

## 🛠️ Build

1. Install the **"SparkFun APDS9960 RGB and Gesture Sensor"** library from the Arduino Library Manager.
2. Open `main.cpp` with PlatformIO, or rename it to `aura.ino` for Arduino IDE.
3. Select **Arduino Uno** and upload. Open Serial Monitor at 9600 baud to see profile changes.

**Known limitation:** The SparkFun library's `readGesture()` waits until the hand leaves the sensor, so the mist timing pauses briefly during a gesture.

---

## 🗺️ Roadmap

**Phase 1 – Base console**
- [x] Fragrance profile configuration
- [x] Gesture handling code (APDS-9960, polling mode)
- [x] Non-blocking mist duty-cycle control
- [ ] Circuit schematic
- [ ] Build and test on real hardware (photos / video)

**Phase 2 – Wearable**
- [ ] Wearable accessory synced with the console over Bluetooth Low Energy

---

## 👩‍💻 Developer
**Feyza Öztürk** – Marmara University, Electrical & Electronics Engineering
