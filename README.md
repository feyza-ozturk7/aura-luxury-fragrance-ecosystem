# ✨ AURA: Smart Fragrance & Ambient Lighting Console

> **Marmara University – Electrical & Electronics Engineering**
> *Developer:* **Feyza Öztürk**

[![Simulate on Wokwi](https://img.shields.io/badge/Simulate_on-Wokwi-00979D?style=for-the-badge&logo=arduino&logoColor=white)](https://wokwi.com/projects/482155879410634753)
[![Build & Sim Test](https://img.shields.io/github/actions/workflow/status/feyza-ozturk7/aura-luxury-fragrance-ecosystem/build.yml?branch=main&style=for-the-badge&label=Build_%26_Sim_Test)](https://github.com/feyza-ozturk7/aura-luxury-fragrance-ecosystem/actions/workflows/build.yml)

AURA is a beauty-tech project that combines fragrance with ambient lighting, inspired by the minimalist interiors of modern electric cars. A hand gesture changes the fragrance profile; the console sets the matching light color and fragrance intensity.

**Current status:** Phase 1 firmware compiles for Arduino Uno (`ATmega328P`) and runs interactively in Wokwi simulation. It has **not yet been tested on physical hardware**.

---

## 🌸 Fragrance Profiles

| Profile | Scent Notes | Light (R, G, B) | Mist Duty Cycle |
| :--- | :--- | :---: | :---: |
| **Solstice Gold** | Bergamot, White Tea, Mandarin | ![255, 195, 80](https://img.shields.io/badge/-255%2C_195%2C_80-FFC350?style=flat-square&logoColor=black) | 65% |
| **Velvet Amber** | Vanilla, Amber, Sandalwood | ![255, 110, 140](https://img.shields.io/badge/-255%2C_110%2C_140-FF6E8C?style=flat-square) | 80% |
| **Midnight Silk** | Lavender, Cashmere, Iris | ![150, 90, 240](https://img.shields.io/badge/-150%2C_90%2C_240-965AF0?style=flat-square) | 45% |
| **Viva La Vita** | Apple, Pink Grapefruit, Mandarin, Magnolia, Vanilla | ![255, 105, 75](https://img.shields.io/badge/-255%2C_105%2C_75-FF694B?style=flat-square) | 60% |
| **Red Temptation** | Saffron, Bitter Orange, Praline, Jasmine, Amber, Musk | ![255, 45, 20](https://img.shields.io/badge/-255%2C_45%2C_20-FF2D14?style=flat-square) | 75% |

## 👋 Gesture Controls

| Gesture | Wokwi / Breadboard Fallback | Action |
| :--- | :---: | :--- |
| Swipe right | `D4` button (`→`) | Next profile |
| Swipe left | `D2` button (`←`) | Previous profile |
| Swipe up | `D7` button (`↑`) | Fragrance on |
| Swipe down | `D8` button (`↓`) | Fragrance off (ambient breathing light stays on) |

## 💻 Serial Monitor Commands (`9600` baud)

You can also control and inspect the console by typing commands into the Serial Monitor (Wokwi or USB):

| Command | Action |
| :--- | :--- |
| `1` – `5` | Jump directly to a fragrance profile (`1`: Solstice Gold … `5`: Red Temptation) |
| `n` / `next` | Next profile |
| `p` / `prev` | Previous profile |
| `on` / `off` | Enable or disable mist output |
| `b 10`–`100` | Set ambient light brightness percentage (`dim` = 25%, `bright` = 100%) |
| `breathe` | Toggle soft 4 s breathing light effect when mist is off |
| `t 0`–`240` | Set mist auto-off sleep timer in minutes (`30` default, `0` = continuous) |
| `s` / `status` | Print active profile, RGB, brightness, mist status, breathing, and timer |
| `h` / `help` | List available commands and numbered profiles |

---

## 🧩 System Architecture

```mermaid
flowchart LR
    subgraph Inputs["Inputs"]
        G["APDS-9960 Gesture Sensor (I2C 3.3V + BSS138)"]
        B["Fallback Pushbuttons (D2, D4, D7, D8)"]
        S["Serial Monitor CLI (9600 baud)"]
    end

    subgraph MCU["Arduino Uno (ATmega328P)"]
        P["Profile & State Manager"]
        E[("EEPROM (5 Settings)")]
        L["RGB Fade & Smoothstep Breathing"]
        M["10 s Mist Duty & 30 min Sleep Timer"]
    end

    subgraph Outputs["Power Stage & Loads"]
        Q_RGB["3x IRLZ44N MOSFETs (D6, D5, D3 PWM)"] --> LED["12 V RGB LED Strip"]
        Q_MIST["IRLZ44N MOSFET (D9)"] --> MIST["5 V Ultrasonic Mist Module"]
    end

    G --> P
    B --> P
    S --> P
    P <--> E
    P --> L --> Q_RGB
    P --> M --> Q_MIST
```

---

## ⚡ Hardware & Circuit Schematic

| Component | Arduino Uno Pin | Notes |
| :--- | :---: | :--- |
| APDS-9960 gesture sensor | `A4` (SDA), `A5` (SCL) | 3.3 V device – powered from `3.3V` through a bidirectional I2C level shifter (`BSS138`) |
| Ultrasonic mist module (5 V) | `D9` → `Q1` gate | Logic-level N-MOSFET (`IRLZ44N`) switches the module's ground on/off |
| RGB LED strip (12 V) – Red | `D6` (PWM) → `Q2` gate | Logic-level N-MOSFET sinks the Red channel cathode |
| RGB LED strip (12 V) – Green | `D5` (PWM) → `Q3` gate | Logic-level N-MOSFET sinks the Green channel cathode |
| RGB LED strip (12 V) – Blue | `D3` (PWM) → `Q4` gate | Logic-level N-MOSFET sinks the Blue channel cathode |
| Optional test pushbuttons | `D2`, `D4`, `D7`, `D8` | Active-LOW (`INPUT_PULLUP`); safe to leave unconnected when using APDS-9960 |

An Arduino GPIO pin can safely supply only ~20 mA at 5 V, so both the 5 V mist driver and the 12 V common-anode RGB strip are switched on the low side through logic-level N-channel MOSFETs (`IRLZ44N`).
- **Gate resistors (`220 Ω`):** limit brief capacitive charging current into the MOSFET gate when switching.
- **Pull-down resistors (`10 kΩ`):** keep every MOSFET gate at `0 V` during power-up/reset while MCU pins are high-impedance.
- **Common ground:** the `12 V` adapter ground, `5 V` supply ground, and Arduino `GND` must be tied together so all MOSFETs share a valid gate-to-source reference ($V_{GS}$).

![AURA Phase 1 Circuit Schematic](docs/schematic.svg)

---

## 🔬 Engineering Notes

**Why the mist is switched on/off instead of "PWM-driven":**
An ultrasonic atomizer must vibrate at its resonant frequency (~110 kHz), which the ready-made mist module generates internally. Arduino's `analogWrite()` runs at only ~490 Hz, so it cannot drive the piezo disc directly. Instead, the firmware switches the whole module on and off over a slow 10 s window. The fraction of time it stays on is the duty cycle:

$$D = \frac{T_{on}}{T_{cycle}}$$

For example, **Solstice Gold** uses $D = 0.65$ (6.5 s on, 3.5 s off). Average fragrance output is roughly proportional to $D$.

**Smooth lighting transitions & idle breathing:**
When the profile changes, the RGB colour fades linearly from the colour currently shown to the new profile colour over `FADE_DURATION_MS` (800 ms). When fragrance output is turned off (ambient-only mode), the RGB channels gently pulse between 40% and 100% of the selected brightness over a 4 s cycle using integer cubic smoothstep ($3x^2 - 2x^3$), avoiding floating-point `sin()` overhead on the `ATmega328P`.

**Mist output logging:**
The mist MOSFET pin is written only when its state actually changes, and each change is printed to the Serial Monitor (`Mist output: ON/OFF`), which makes the 10 s duty cycle easy to verify in Wokwi.

**Sleep timer & dry-run protection:**
By default, mist output automatically turns off after 30 minutes (`t 0`–`240` in Serial Monitor) while keeping ambient lighting on. This prevents over-scenting a room and helps protect the ultrasonic piezo disc if the reservoir runs low. Auto-shutoff does not overwrite the saved mist preference in EEPROM, so mist resumes normally on the next session.

**Remembering settings across power cycles:**
The selected profile, mist on/off preference, brightness (`10`–`100%`), sleep timer (`0`–`240` min), and breathing toggle are stored in the Uno's EEPROM (`0xA7` marker + 5 bytes) and restored at boot. `EEPROM.update()` rewrites a byte only when it changes, limiting flash wear.

**Non-blocking timing & debouncing:**
Both the 10 s mist cycle and the 50 ms pushbutton debounce filter use `millis()` rather than `delay()`, so sensor polling and button inputs remain responsive while the mist cycle runs.

---

## 🧪 Wokwi Simulation

Wokwi does not include a built-in `APDS-9960` gesture sensor, discrete power MOSFETs, or an ultrasonic atomizer, so [`diagram.json`](diagram.json) models the console with electrically equivalent indicators:

1. **4 pushbuttons (`D2`, `D4`, `D7`, `D8` to `GND`):** simulate Left, Right, Up, and Down hand swipes (click the buttons or press keyboard arrow keys while the diagram has focus).
2. **Common-cathode RGB LED (`D6`, `D5`, `D3`):** matches the active-HIGH PWM polarity of the physical circuit (on real hardware, `HIGH` turns the low-side N-MOSFET on, sinking current through the 12 V common-anode strip; in Wokwi, `HIGH` drives the common-cathode RGB LED anode directly).
3. **Cyan indicator LED (`D9`):** lights up whenever the mist module is energized during its 10 s duty cycle.

### Option A – Run in Browser ([Live Wokwi Project](https://wokwi.com/projects/482155879410634753))
1. Open the **[live AURA simulation on Wokwi](https://wokwi.com/projects/482155879410634753)** and press the green **Start (▶)** button.
2. Watch the Serial Monitor (`9600` baud) and click the directional buttons (or focus the circuit and press `←` `→` `↑` `↓` arrow keys) to switch fragrance profiles and toggle mist output.
3. *(To recreate manually from scratch: open a [new Arduino Uno project](https://wokwi.com/projects/new/arduino-uno), paste [`main.cpp`](main.cpp) into `sketch.ino` and [`diagram.json`](diagram.json) into `diagram.json`, and add **`SparkFun APDS9960 RGB and Gesture Sensor`** in Library Manager.)*

### Option B – Run Locally in VS Code
1. Install the **PlatformIO IDE** and **Wokwi Simulator** extensions in VS Code.
2. Build the firmware (`platformio.ini` compiles `main.cpp` into `.pio/build/uno/firmware.hex`):
   ```bash
   pio run
   ```
3. Press `F1` → **Wokwi: Start Simulator** (configured via [`wokwi.toml`](wokwi.toml)).

---

## ✅ Automated MCU Simulation Tests (CI)

Every push and pull request compiles `.pio/build/uno/firmware.elf` and executes it on a cycle-accurate 16 MHz `ATmega328P` emulator (`simavr`) via [`tests/sim_test.c`](tests/sim_test.c), verifying 10 hardware-level assertions:
- Boot banner, initial RGB PWM registers (`OCR0A`/`OCR0B`), and mist MOSFET gate (`PB1` / `D9`)
- Serial CLI profile jump, 800 ms RGB fade interpolation, and `dim` / `bright` scaling
- 10 s mist duty-cycle cutoff (75% window) and 4 s cubic-smoothstep idle breathing wave
- 50 ms active-LOW pushbutton debouncing on `PD4` (`D4`)

---

## 🛠️ Build (Physical Hardware)

- **Hardware test checklist:** see [`docs/hardware-test.md`](docs/hardware-test.md) for the parts list and step-by-step tests.
- **PlatformIO:** connect the Arduino Uno over USB and run `pio run -t upload`, then `pio device monitor` (`9600` baud).
- **Arduino IDE:** install **`SparkFun APDS9960 RGB and Gesture Sensor`** from Library Manager, rename `main.cpp` to `aura.ino`, select **Arduino Uno**, and upload.

**Known limitation:** the SparkFun library's `readGesture()` blocks briefly while a hand remains over the sensor, pausing the mist cycle timer update until the swipe finishes.

---

## 🗺️ Roadmap

**Phase 1 – Base console**
- [x] Fragrance profile configuration
- [x] Gesture handling code (APDS-9960, polling mode)
- [x] Non-blocking mist duty-cycle control & auto-off sleep timer
- [x] Smooth non-blocking RGB fade, idle breathing & brightness control (`dim` / `10`–`100%`)
- [x] Serial Monitor CLI (`help`, `status`, profile jump, brightness, breathing, sleep timer)
- [x] Persistent settings saved to EEPROM
- [x] Automated `ATmega328P` MCU simulation test suite in GitHub Actions (`simavr`)
- [x] Circuit schematic (`docs/schematic.svg`)
- [x] Interactive [Wokwi simulation](https://wokwi.com/projects/482155879410634753) (`diagram.json` + pushbutton fallback)
- [ ] Build and test on real hardware (photos / video)

**Phase 2 – Wearable**
- [ ] Wearable accessory synced with the console over Bluetooth Low Energy

---

## 👩‍💻 Developer
**Feyza Öztürk** – Marmara University, Electrical & Electronics Engineering
