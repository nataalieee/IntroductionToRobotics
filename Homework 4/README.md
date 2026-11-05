# Homework 4 - Smart Lamp Control

**Student:** Pogar Denisa Natalia  
**Group:** 251  
**Course:** Embedded Systems  

---

### 📑 Homework description

This project implements a non-blocking **Smart Lamp Control System** using an **ESP32** microcontroller. It simulates a multi-mode lamp controlled by a single pushbutton, featuring different brightness levels and blinking patterns. The system is engineered using interrupt-assisted debouncing and non-blocking timing patterns (`millis()`).

The system allows concurrent execution of:
- A continuous, independent heartbeat indicator on the built-in LED.
- Four distinct operating modes for the external lamp: OFF, DIM (25%), FULL (100%), and BLINK.
- Advanced button interaction handling to distinguish between short presses (mode progression) and long presses (immediate shutoff).
- Hardware interrupt-driven event detection (`FALLING` edge) coupled with software validation for robust debouncing.

---

### 🛠️ Hardware Setup & Schematics

| Component | ESP32 GPIO | Mode / Signal Type | Description / Notes |
| :--- | :--- | :--- | :--- |
| **Built-in LED** | GPIO 2 | Digital Output | Asynchronous system heartbeat indicator |
| **External LED** | GPIO 18 | PWM Output | The Smart Lamp (OFF, DIM, FULL, BLINK) |
| **Pushbutton** | GPIO 21 | Digital Input / Interrupt | `INPUT_PULLUP` mode, attached to `FALLING` ISR |

> **Hardware Constraints & Precautions:**
> * A current-limiting resistor (**220 Ω**) is placed in series with the External LED.
> * The pushbutton is connected between **GPIO 21** and **GND** (utilizing the ESP32's internal pull-up resistor, meaning a pressed state reads `LOW`).

---

### ⚙️ Key Requirements & Functional Implementation

1. **Operating Modes (`GPIO 18`)**
   * The lamp cycles through 4 states on every confirmed short press: **OFF -> DIM (~25% PWM) -> FULL (100% PWM) -> BLINK -> OFF**.
   * Output is controlled via PWM to set brightness levels.
   * The short press effect comes immediately after the button is released.

2. **System Heartbeat (`GPIO 2`)**
   * Toggles continuously every 500 ms using `millis()`.
   * Serves as an independent asynchronous task checker, proving the main execution loop remains unblocked regardless of the current lamp mode.

3. **BLINK Mode Logic**
   * When in BLINK mode, the external LED toggles ON for 500 ms and OFF for 500 ms.
   * This timing operates entirely independently from the system heartbeat.

4. **Advanced Button Interactions (`GPIO 21`)**
   * **Short Press:** Evaluated upon a stable, debounced button release. Advances the lamp to the next operating mode.
   * **Long Press:** If the button is held for more than **1000ms**, the lamp immediately switches to the OFF mode. Releasing the button after a long press is safely ignored and does not advance the mode again.

5. **Interrupt-Assisted Debouncing**
   * A lightweight hardware ISR is attached to `GPIO 21` on a `FALLING` edge. 
   * The ISR is kept strictly minimal (no `delay()`, no `Serial.print()`, just flagging a possible event).
   * Once triggered, the main loop takes over via polling to confirm a stable `LOW` state (debouncing) and eventually a stable `HIGH` state (release), ensuring accurate interaction parsing.

6. **Non-Blocking Architecture**
   * Completely avoids `delay()` calls in the main application loop.
   * Utilizes periodic state-machine timing checks to allow continuous button monitoring alongside LED blinking patterns.
   * State changes are printed directly to the Serial Monitor.

---

### 📸 Prototype Circuit Photo & Schematic

Here is the physical breadboard setup:

| Real Circuit | Schematic |
| :---: | :---: |
| <img src="circuit_photo.png" width="70%" /> | <img src="circuit_schema.png" width="100%" /> |



### Serial Monitor Printscreen
|Printscreen from the serial monitor|
| :---: |
| <img src="serial_monitor.png" width="50%" /> |


---

### 🎥 Video Demonstration

Check out the full functional demonstration showing the independent heartbeat, PWM dimming, blink mode, short/long press detection, and live serial output: https://youtu.be/73bDT8O_3Gg


[![Project Video](https://img.youtube.com/vi/73bDT8O_3Gg/0.jpg)](https://www.youtube.com/watch?v=73bDT8O_3Gg)

---
### Credits & Acknowledgments

- **Development & AI Assistance:** LLMs were utilized during development for explanations, assisting with interrupt debugging, and structuring clear documentation.
- **Circuit schematic:** Credits to teacher Dumitriu for the Fritzing circuit's schematic. 

---
### 📁 Project Repository Files Summary

- [`homework4/`](./homework4) — Complete project root directory containing the PlatformIO source files and configurations.
- [`homework4/src/main.cpp`](./homework4/src/main.cpp) — Main C++ source code file executing the ESP32 hardware logic, ISR handling, state management, and control loops.
- [`homework4/platformio.ini`](./homework4/platformio.ini) — PlatformIO configuration file defining board parameters, framework settings, and serial monitor baud rates.
-  [`circuit_photo.png`](./circuit_photo.png) — Real picture of the assembled circuit.
-  [`circuit_schema.png`](./circuit_schema.png) — Fritzing schematic for circuit.
-  [`serial_monitor.png`](./serial_monitor.png) — Print screen from the serial monitor. 

