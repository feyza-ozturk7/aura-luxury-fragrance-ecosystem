# ✨ AURA: Luxury Smart Fragrance & Ambient Ecosystem

> **Department of Electrical & Electronics Engineering, Marmara University**  
> *Developer:* **Feyza Öztürk**

---

## 💎 Project Vision
**AURA** is a next-generation **Beauty-Tech & IoT ecosystem** that merges Tesla-inspired minimalist cockpit aesthetics with the luxury art of perfumery and wearable hardware engineering.

The ecosystem consists of two synchronized hardware layers:
1. **Aura Base Station (Smart Vanity Console):** A minimalist ambient glass console that manages fragrance profiles and dynamic lighting through touchless gesture recognition.
2. **Aura Smart Jewel (Wearable Fragrance Device):** An elegant smart accessory that pairs wirelessly (BLE) with the base console, dispersing micro-fragrance based on the wearer's biometric pulse and body temperature.

---

## 🌸 Luxury Fragrance & Ambient Profiles

| Profile | Scent Notes | Ambient Glow | PWM Dispersion | Target Mood |
| :--- | :--- | :---: | :---: | :--- |
| **Solstice Gold** | Bergamot, White Tea, Mandarin | Champagne Amber | `65%` | Day & High Energy |
| **Velvet Amber** | Madagascar Vanilla, Amber, Sandalwood | Warm Rose | `80%` | Evening & Sophisticated Luxury |
| **Midnight Silk** | French Lavender, Cashmere Woods, Iris | Amethyst Violet | `45%` | Night & Deep Relaxation |

---

## ⚡ Hardware & Circuit Pinout

| Module / Component | Microcontroller Pin | Interface Type | Function |
| :--- | :---: | :---: | :--- |
| **Piezo Micro-Diffuser** | `Pin 9` | PWM (Timer1) | High-frequency aerosol mist control |
| **Ambient RGB (Red)** | `Pin 6` | PWM Output | Color chromaticity modulation |
| **Ambient RGB (Green)** | `Pin 5` | PWM Output | Color chromaticity modulation |
| **Ambient RGB (Blue)** | `Pin 3` | PWM Output | Color chromaticity modulation |
| **Gesture Sensor (APDS-9960)** | `SDA / SCL` | I2C Bus | Touchless direction & proximity sensing |

### 🔬 Engineering Note: PWM Diffusion Power Analysis
The average electrical power delivered to the piezoelectric atomizer is governed by the duty cycle ($D$) of the pulse-width modulation signal:

$$D = \frac{T_{on}}{T_{total}} \times 100$$
$$V_{rms} = V_{source} \cdot \sqrt{D} \implies P_{avg} = \frac{V_{rms}^2}{R_{piezo}}$$

---

## 🗺️ Engineering Roadmap
- [x] **Phase 1:** Smart Console C++ state machine, gesture I2C interface, and PWM ambient control.
- [ ] **Phase 2:** Wearable smart jewel hardware module & BLE synchronization protocol.
- [ ] **Phase 3:** Biometric-adaptive bespoke fragrance formulation engine.

---

## 👩‍💻 Designer & Engineer
* **Feyza Öztürk**
* Marmara University - Electrical & Electronics Engineering
