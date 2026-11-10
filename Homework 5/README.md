# Homework 5 - Stop the Counter!

**Student:** Pogar Denisa Natalia  
**Group:** 251  
**Course:** Embedded Systems  

---

### 📑 Homework description
This project implements a simple reaction game using an ESP32 microcontroller, a 74HC595 shift register, a four-digit seven-segment display, and a joystick. 

The core gameplay revolves around reflexes: at startup, a target number is displayed. The player starts a countdown from a higher number (5000) and must attempt to stop it as close to the target as possible. The absolute difference between the stopped value and the target represents the player's error score; a perfect stop yields an error of 0!

---

### 🛠️ Hardware Setup & Schematics
The project utilizes the following components:
- **ESP32** microcontroller
- **74HC595** Shift Register
- **4-Digit 7-Segment Display** (Common Cathode/Anode logic handled via code)
- **Analog Joystick** 
- **Passive Buzzer** (for sound effects)
- **Push Button** (for resetting the high score)
- **Non-polarized capacitor** 
- **Resistors & Jumper Wires**


> **Hardware Constraints & Precautions:**
> * Current-limiting resistors (**1 kΩ**) are placed in series with each of the 4-digit 7-segment display segment lines, and a **220 Ω** resistor is placed in series with the buzzer.
> * The joystick push button (**GPIO 32**) and the high score reset button (**GPIO 19**) are connected to **GND** utilizing the ESP32's internal pull-up resistors (meaning a pressed state reads `LOW`).
> * The 74HC595 shift register and analog joystick are powered strictly from **3.3V**.
> * A yellow wire was used to connect the joystick to the 3.3V power supply instead of the standard red wire due to wire availability.

### Pin Mapping
| Component | Signal | ESP32 GPIO |
| :--- | :--- | :--- |
| **74HC595** | Data (DS) | GPIO23 |
| **74HC595** | Shift Clock (SHCP)| GPIO18 |
| **74HC595** | Latch (STCP) | GPIO22 |
| **Display** | Digit Select (D1–D4)| GPIO25, 26, 27, 33 |
| **Joystick** | X-axis (VRx) | GPIO34 |
| **Joystick** | Y-axis (VRy) | GPIO35 |
| **Joystick** | Button (SW) | GPIO32 |
| **Buzzer** | Signal | GPIO14 |
| **Button** | Record Reset | GPIO19 |

---

### ⚙️ Key Requirements & Functional Implementation

**1. Target Number & Initial State**
- At startup or reset, a randomly generated target number (a multiple of 5, up to 4500) is shown on the display.
- The player has time to see this fixed target before initiating the round.

**2. Starting the Countdown (`Joystick Y-axis`)**
- Pushing the joystick **UP** starts the countdown.
- The timer runs from a fixed starting value of 5000 downwards toward 0 at a playable, continuous speed.

**3. Stopping and Scoring (`Joystick Button / GPIO 32`)**
- Pressing the joystick button immediately stops the countdown and freezes the display.
- The system calculates the error (`Error = |stopped_number - target_number|`).
- The target, stopped value, and calculated error are printed to the Serial Monitor.

**4. Game Reset (`Joystick Y-axis`)**
- Pushing the joystick **DOWN** resets the game state.
- This readies a new round and generates a new target number.

**5. Display Formatting & Leading Zeros**
- Leading zeros are dynamically suppressed using digit masking.
- For example, `0042` is displayed as `42`, and `0000` is displayed as `0`.

**6. Bitwise Display Control**
- The 7-segment character encoding and shift register data transmission are built completely from scratch using bitwise operations (`>>`, `&`, `~`).
- No external display libraries are used. The data is manually shifted bit-by-bit to the 74HC595.

**7. Non-Blocking Architecture**
- Completely avoids `delay()` calls in the main application loop.
- Utilizes periodic state-machine timing (`millis()`) to allow continuous button monitoring alongside display multiplexing (1ms refresh interval).
- Ensures the display never flickers and inputs are never missed.

 ### Bonus Features
 
**8. Random Targets**
- A new target number (between 0 and 4500) is randomly generated for every single round, making the game endlessly replayable.

**9. Sound Effects**
- Immersive audio feedback is provided using a custom non-blocking buzzer library (`buzzer.h`/`buzzer.cpp`).
- Different melodies are dynamically triggered based on game events and the player's accuracy (Game Start, Stop Action, Perfect Hit, Winning, and Losing melodies).

**10. High Scores**
- The game tracks the player's all-time best score (lowest error) using the ESP32's non-volatile storage (`Preferences.h`).
- Beating the current high score saves the new record automatically, preserving it between power cycles.

**11. Hardware Record Reset**
- A dedicated physical button utilizes hardware interrupts (`FALLING` edge).
- When pressed, it globally resets the saved high score back to the default `5001`.

**12. Display Effects**
- After a round ends, the calculated error score actively blinks on the 7-segment display (toggling on and off every 500ms).
- This provides the player with immediate visual feedback regarding their performance error.

---

### 📸 Prototype Circuit Photo & Schematic

| Circuit Photo 1 | Circuit Photo 2 |
| :---: | :---: |
| ![Circuit Photo 1](circuit_photo.png) | ![Circuit Photo 2](circuit_photo2.png) |

### Circuit Schematic

<img src="circuit_schema.png" width="60%" alt="Circuit's schematics">

### Serial Monitor Output

<img src="serial_monitor_hm5.png" width="60%" alt="Serial Monitor Logs">

---

### 🎥 Video Demonstration

Check out the full functional demonstration showing target selection, countdown execution, stopping reaction precision, leading-zero suppression, high score persistent saving/reset, sound effects, and live serial output: https://www.youtube.com/watch?v=wVDkKlTKn3w

[![Project Video](https://img.youtube.com/vi/wVDkKlTKn3w/0.jpg)](https://www.youtube.com/watch?v=wVDkKlTKn3w)

---

### Credits & Acknowledgments

- **AI Assistance:** LLM was utilized for code debugging, structuring this documentation, and providing the musical note frequencies and durations for the sound effects (melodies).

---

### 📁 Project Repository Files Summary
- [`Homework5/`](./Homework5) — Main PlatformIO project folder containing the workspace.
- [`Homework5/src/main.cpp`](./Homework5/src/main.cpp) — Core game logic, state machine, and display multiplexing.
- [`Homework5/src/buzzer.cpp`](./Homework5/src/buzzer.cpp) & [`buzzer.h`](./Homework5/include/buzzer.h) — Non-blocking audio playback and melody definitions.
- [`Homework5/platformio.ini`](./Homework5/platformio.ini) — PlatformIO configuration file.
- [`img/`](./img) — Directory containing additional zoomed-in and side-angle photos of the assembled circuit and components.
- [`circuit_photo.png`](./circuit_photo.png) & [`circuit_photo2.png`](./circuit_photo2.png) — Standard prototype circuit photos.
- [`circuit_schema.png`](./circuit_schema.png) — Complete wiring schematic.
