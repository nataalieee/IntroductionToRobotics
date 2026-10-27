# Homework 3 - Fan Control and Status Panel

**Student:** Pogar Denisa Natalia  
**Group:** 251  
**Course:** Embedded Systems  

---

### 📑 Homework description

This project implements a simplified, non-blocking **Fan Control and Status Panel** using an **ESP32** microcontroller. It simulates an industrial ventilation control system where an operator adjusts requested fan speed using an analog potentiometer knob, receiving real-time visual feedback (PWM fan indicator & tri-color RGB status) and auditory notifications via a passive buzzer.

The system is engineered using non-blocking timing patterns (`millis()`), allowing concurrent execution of:
* A continuous heart-beat LED status check on the built-in controller indicator.
* Smooth ADC sampling, filtering, and conversion to PWM duty cycle for fan speed simulation.
* State transition monitoring for multi-range RGB visual indicators and single-trigger auditory threshold alerts.

---

### 🛠️ Hardware Setup & Schematics

All components are integrated on a single breadboard prototype driven by an ESP32 powered via USB (3.3V rail utilized for analog sensing to maintain ADC linearity).


| Component | ESP32 GPIO | Mode / Signal Type | Description / Notes |
| :--- | :--- | :--- | :--- |
| **Built-in LED** | GPIO 2 | Digital Output | Asynchronous system heartbeat indicator |
| **External LED** | GPIO 18 | PWM (LEDC Output) | Simulates fan speed/power via duty cycle |
| **Potentiometer** | GPIO 34 | Analog Input (ADC1) | Speed adjustment knob (**Powered from 3.3V**) |
| **RGB LED (Red)** | GPIO 25 | PWM Output | High-speed range indicator |
| **RGB LED (Green)** | GPIO 26 | PWM Output | Medium-speed range indicator |
| **RGB LED (Blue)** | GPIO 27 | PWM Output | Low-speed range indicator |
| **Passive Buzzer** | GPIO 23 | PWM / Tone | Acoustic warning trigger upon entering High state |

> **Hardware Constraints & Precautions:**
> * Current-limiting resistors (**100 Ω**) are placed in series with all individual LED channels (External LED + G, B pins), except the red channel, which has a **220Ω** resistor.
> * The potentiometer outer terminals are tied to **GND** and **3.3V** (never 5V, to prevent damaging the ESP32 ADC pin).
---

### ⚙️ Key Requirements & Functional Implementation

1. **System Heartbeat (`GPIO 2`)**
   * Toggles continuously at a set interval using `millis()`.
   * Serves as an asynchronous task checker, proving the execution loop remains unblocked.

2. **Fan Speed Control (`GPIO 18`)**
   * Samples raw 12-bit ADC values (0–4095) from the potentiometer (`GPIO 34`).
   * Maps ADC values to an 8-bit range (0–255) to drive external LED brightness via `analogWrite()`.

3. **RGB Operating Level Indicator (`GPIO 25, 26, 27`)** 
   * Dynamically fades RGB colors across the 8-bit mapped potentiometer range (0–255) using custom PWM output via `ledcAttach()`:
     * **Lower Range (0–127):** Smooth linear transition from **Blue** `(0, 0, 255)` to **Yellow** `(255, 50, 0)`.
     * **Upper Range (128–255):** Smooth linear transition from **Yellow** `(255, 50, 0)` to **Red** `(255, 0, 0)`.
   * As a bonus I implemented the fade from blue -> yellow -> red, instead of a sudden change. 

4. **Sound Notifications (`GPIO 23`)** 
   * Plays a non-blocking 10-note short melody (`NOTE_D4` through `NOTE_G4`) when entering the high-speed threshold (`mapped_value >= 170`).
   * State flags (`should_play` and `song_played`) ensure the melody plays exactly once per high-speed entry without interrupting execution.
   * Dropping below the high-speed threshold resets the playback index and immediately silences the buzzer using `noTone()`.
   * As a bonus, I played a short song instead of a single sound notification.
5. **Non-Blocking Architecture**
   * Completely avoids `delay()` calls in the main application loop.
   * Utilizes periodic state-machine timing checks via `millis()` to allow high-frequency sampling without thread stall.

6. **Serial Monitoring & Telemetry**
   * Outputs structured debug logs over Serial (`115200 baud`) at regular time intervals, reporting ADC values, mapped PWM values, and current speed status.

---

### 📸 Prototype Circuit Photo & Schematic

Here is the physical breadboard setup alongside the circuit schematic:

| Real Circuit ON | Real Circuit OFF |
| :---: | :---: |
| ![Circuit ON](img/circuit_on.png) | ![Circuit off](img/circuit_off.png) |

| Circuit Schematic | Hand-drawn Sketch / Wiring Layout |
| :---: | :---: |
| ![Circuit Schematic](img/homework3_schemă.png) | ![Wiring Sketch](img/homework3_schita.png) |
---

### 🎥 Video Demonstration

Check out the full functional demonstration showing the independent heartbeat, smooth PWM fan dimming, RGB state transitions, sound notification, and live serial output: https://youtu.be/stSny4vLlvQ

[![Proiectul meu](https://img.youtube.com/vi/stSny4vLlvQ/0.jpg)](https://www.youtube.com/watch?v=stSny4vLlvQ)

---
### Credits & Acknowledgments

* **Audio Notification Inspiration:** The 10-note high-speed alert melody is inspired by the opening sequence of *"We Wish You a Merry Christmas"*, adapted and simplified into a short notification chime.
* **Development & AI Assistance:** LLMs were utilized during development for explanations, assisting with code and hardware debugging, and structuring clear documentation.
---
### 📁 Project Repository Files Summary

- [`homework3/`](./homework3) — Complete project root directory containing the PlatformIO source files, configurations, and header files.
- [`homework3/src/main.cpp`](./homework3/src/main.cpp) — Main C++ source code file executing the ESP32 hardware logic, state management, and control loops.
- [`homework3/include/pitches.h`](./homework3/include/pitches.h) — Header file defining note frequency constants used for buzzer sound synthesis.
- [`homework3/platformio.ini`](./homework3/platformio.ini) — PlatformIO configuration file defining board parameters, framework settings, and serial monitor baud rates.
-  [`cirucit_on.png`](./img/circuit_on.png) — Real picture of the circuit being on.
-  [`circuit_off.png`](./img/circuit_off.png) — Real picture of the circuit being off.
-  [`homework3_schemă.png`](./img/homework3_schemă.png) — Circuit schematic diagram showing component connections to the ESP32 GPIO pins.
-  [`homework3_schita.png`](./img/homework3_schita.png) — Visual breadboard layout diagram illustrating physical component placement and wiring.
-  [`homework3_schita.fzz`](./img/homework3_schita.fzz) — Fritzing project file for editing or viewing the schematic and breadboard designs.

---

