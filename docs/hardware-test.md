# 🔧 Phase 1 Hardware Test Guide

Checklist for building and testing the AURA base console on real hardware. Pin numbers match [`main.cpp`](../main.cpp) and the [schematic](schematic.svg). **None of this has been tested on hardware yet** – tick the boxes as you go and note any differences.

## 🧾 Parts list

| Qty | Part | Notes |
| :---: | :--- | :--- |
| 1 | Arduino Uno + USB cable | `ATmega328P` |
| 1 | APDS-9960 gesture sensor module | 3.3 V device |
| 1 | Bidirectional I2C level shifter (`BSS138`) | between Uno `A4`/`A5` and the sensor |
| 4 | Logic-level N-MOSFET `IRLZ44N` | mist (`Q1`), red (`Q2`), green (`Q3`), blue (`Q4`) |
| 4 | `220 Ω` resistor | gate resistors |
| 4 | `10 kΩ` resistor | gate pull-downs |
| 1 | 5 V ultrasonic mist module | with its own 5 V supply |
| 1 | 12 V common-anode RGB LED strip | draws its own current from 12 V |
| 1 | 12 V adapter + 5 V supply | grounds must be shared |
| 1 | Breadboard + jumper wires | |
| 4 | Pushbuttons *(optional)* | `D2`, `D4`, `D7`, `D8` to `GND` |

## ⚠️ Before powering on

- [ ] All grounds are tied together: 12 V adapter, 5 V supply, Arduino `GND`.
- [ ] Every MOSFET gate has a `10 kΩ` pull-down to `GND` and a `220 Ω` resistor from its Arduino pin.
- [ ] The APDS-9960 is powered from `3.3V`, **not** `5V`, and I2C goes through the level shifter.
- [ ] The 12 V strip is connected on the low side (MOSFET drain), common anode to `+12 V`.
- [ ] Double-check wiring against the [schematic](schematic.svg) with the power **off**.

## ✅ Step-by-step test

Open the Serial Monitor at `9600` baud. Test with USB power only first, then connect 5 V and 12 V one at a time.

1. **Boot (USB only, no loads)**
   - [ ] Serial prints `Profile: Solstice Gold | RGB(255, 195, 80) | Mist duty: 65%` (or the profile saved last time).
   - [ ] Without the sensor connected it also prints `APDS-9960 not found - using pushbutton controls (D2/D4/D7/D8).`
2. **Buttons (if fitted)**
   - [ ] `D4` → next profile, `D2` → previous profile (5 profiles, wraps around).
   - [ ] `D8` prints `Mist: DISABLED ...`, `D7` prints `Mist: ENABLED`.
3. **RGB strip (connect 12 V)**
   - [ ] Strip shows the profile colour; switching profiles fades smoothly (~0.8 s).
   - [ ] Colours look right (red/green/blue channels not swapped).
4. **Mist module (connect 5 V)**
   - [ ] Serial prints `Mist output: ON` / `Mist output: OFF` about every 10 s cycle.
   - [ ] On-time matches the duty cycle (e.g. 6.5 s on, 3.5 s off for 65%).
   - [ ] MOSFETs stay cool; nothing smells hot.
5. **Gesture sensor (connect APDS-9960 via level shifter)**
   - [ ] No "not found" message at boot.
   - [ ] Swipe right/left changes profile; swipe up/down turns mist on/off.
6. **Memory**
   - [ ] Select a profile, unplug power, plug in again → same profile and mist state return.

## 📝 Notes to record

- Photos or a short video of each step (good for the portfolio).
- Any wiring changes, wrong values, or unexpected behaviour.
- Measured mist on/off times and whether gesture detection needs a different distance or speed.

If something fails, check power and grounds first, then wiring against the schematic, then the Serial output.
