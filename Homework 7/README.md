
# Homework 7 - Sensor Arcade: Virtual Cat Pet

**Student:** Pogar Denisa Natalia  
**Group:** 251  
**Course:** Embedded Systems / Introduction to Robotics  

---

### 📑 Homework Description
This project implements **Sensor Arcade: Virtual Cat Pet**, an interactive, Tamagotchi-inspired virtual pet game built on an **ESP32** microcontroller using the native **ESP-IDF** framework and **FreeRTOS**.

The player cares for an animated virtual cat rendered on a **16×2 character LCD** using dynamically loaded 5×8 CGRAM pixel-art sprites. By interacting with three physical sensors—an **HC-SR04 ultrasonic distance sensor**, an **MPU6050 6-axis IMU**, and a **photoresistor (LDR)**—the player responds to real-time emotional and physical needs, plays a tilt-controlled food-catching mini-game, manages three survival stats (**Fed**, **Love**, **Health**), and competes against a persistent NVS high score accompanied by 14 custom PWM melodies and sound effects.

---

### 🎮 Game Design

- **Concept:** Inspired by classic handheld *Tamagotchi* virtual pets and *WarioWare*-style micro-games, the player must keep a virtual cat alive and happy by reacting to its changing physical and emotional prompts before time runs out.
- **Gameplay:** The cat starts with **Fed (3/3)**, **Love (4/4)**, and **Health (4/4)** stats. Between brief idle roaming intervals (`3–5 s`), the cat triggers one of six random care tasks. Completing a task awards base points plus a speed bonus and restores stats; failing or timing out penalizes score and reduces stats. As more tasks are completed, available reaction timers progressively tighten. If any stat drops to `0`, the game ends (`GAME OVER`), displaying the final score, NVS best score, and the specific cause of loss.
- **Controls:**
  - **Photoresistor (LDR):** Cover the sensor to darken the room when the cat is tired (`I'm tired!`), or shine light on it when it wants light (`I want light!`) or wakes from a nightmare.
  - **HC-SR04 Ultrasonic Sensor:** Hover a hand at the exact requested distance (`5–24 cm ± 2 cm`) and hold steady to pet (`Pet me!`) or comfort (`Nightmare!`) the cat.
  - **MPU6050 IMU:** Shake the breadboard to entertain a bored cat (`I'm bored!`), or tilt left/right (`accelY`) to steer the cat across the LCD during the `"I'm hungry!"` food-catching mini-game.
  - **Pushbuttons:** `GPIO 33` resets the NVS Best Score (with a two-press confirmation prompt); `GPIO 16` restarts the game from the `GAME OVER` screen.
- **Feedback:** Custom 2×2 animated cat expressions (blinking, walking, sleeping with rising `Z`s, purring with hearts, sparkling, crying, eating, and a floating halo on `GAME OVER`), a smooth 80-pixel countdown bar, and 14 distinct LEDC PWM melodies/SFX (including an urgent low-time pulse under `3.5 s`).

---

### 🛠️ Hardware Setup & Schematics
The entire system operates on a breadboard circuit integrating the following components:
- **ESP32** Microcontroller
- **16×2 HD44780 Character LCD** (driven in 4-bit parallel mode)
- **HC-SR04 Ultrasonic Distance Sensor**
- **MPU6050 6-Axis Accelerometer & Gyroscope** (I2C)
- **Photoresistor (LDR)** + **10 kΩ** pull-down resistor (voltage divider)
- **Potentiometer (10 kΩ)** (LCD contrast adjustment & analog diagnostic channel)
- **Passive Piezo Buzzer** (PWM audio output)
- **2 × Tactile Pushbuttons** (Best Score Reset & Game Restart)
- **Current-Limiting Resistors (`220 Ω` / `330 Ω`) & Jumper Wires**

> **Hardware Constraints & Precautions:**
> * A **10 kΩ potentiometer** controls the LCD contrast pin (`V0`), while a current-limiting resistor (**220 Ω** / **330 Ω**) protects the LCD backlight LED.
> * The photoresistor (LDR) is wired in a voltage divider configuration feeding `GPIO 34` (`ADC1_CH6`) within the ESP32's safe **0–3.3V** analog input range.
> * Both pushbuttons (**GPIO 33** and **GPIO 16**) are wired to **GND** using the ESP32's internal pull-up resistors (`active LOW`).
> * The I2C bus (**GPIO 25 SDA**, **GPIO 26 SCL**) operates with internal pull-ups enabled and verifies the MPU6050 `WHO_AM_I` register (`0x68`) on boot.

### Pin Mapping
| Component | Signal | ESP32 GPIO | Mode / Peripheral |
| :--- | :--- | :--- | :--- |
| **16×2 LCD** | Register Select (`RS`) | GPIO 23 | Digital Output |
| **16×2 LCD** | Enable (`E`) | GPIO 22 | Digital Output |
| **16×2 LCD** | Data Bit 4 (`D4`) | GPIO 21 | Digital Output (4-bit Bus) |
| **16×2 LCD** | Data Bit 5 (`D5`) | GPIO 19 | Digital Output (4-bit Bus) |
| **16×2 LCD** | Data Bit 6 (`D6`) | GPIO 18 | Digital Output (4-bit Bus) |
| **16×2 LCD** | Data Bit 7 (`D7`) | GPIO 17 | Digital Output (4-bit Bus) |
| **HC-SR04** | Trigger (`TRIG`) | GPIO 14 | Digital Output (`10 µs` pulse) |
| **HC-SR04** | Echo (`ECHO`) | GPIO 27 | Digital Input (`8000 µs` timeout) |
| **MPU6050 IMU** | I2C Data (`SDA`) | GPIO 25 | `I2C_NUM_0` Master (`100 kHz`) |
| **MPU6050 IMU** | I2C Clock (`SCL`) | GPIO 26 | `I2C_NUM_0` Master (`100 kHz`) |
| **Photoresistor (LDR)** | Light Level Analog Out | GPIO 34 | `ADC1_CHANNEL_6` (12-bit, `DB_12`) |
| **Potentiometer** | Analog / Contrast | GPIO 35 | `ADC1_CHANNEL_7` (12-bit, `DB_12`) |
| **Passive Buzzer** | PWM Audio Signal | GPIO 32 | LEDC PWM (`CH 0`, `TIMER 0`, 10-bit) |
| **Pushbutton 1** | Reset Best Score | GPIO 33 | Input (`PULLUP`, Active `LOW`) |
| **Pushbutton 2** | Restart Game (`GAME_OVER`) | GPIO 16 | Input (`PULLUP`, Active `LOW`) |

---

### ⚙️ Key Requirements & Functional Implementation

**1. 16×2 LCD Interface & Dynamic CGRAM Custom Sprites**
- Implements a custom low-level 4-bit HD44780 driver (`lcdWriteNibble`, `lcdCreateChar`) without external LCD libraries.
- Overcomes the HD44780's 8-slot CGRAM hardware limit by organizing artwork into **5 context-specific sprite packs** (`Idle`, `Hungry Mini-Game`, `Outcome`, `Game Over`, `Sleep & Timer`) swapped dynamically on state transitions.
- Features multi-frame animations: a 2×2 roaming cat that blinks periodically (`2500 ms` open / `150 ms` closed) and walks horizontally across columns `0–3`, animated corner hearts/sparkles, rising sleep `z`/`Z` characters, an 80-pixel sub-pixel progress bar, and a floating halo on `GAME OVER`.

**2. Meaningful Multi-Sensor Integration (3 Laboratory Sensors)**
- **Photoresistor (`ADC1_CH6`):** Detects ambient darkness (`raw < 1500`) to let the cat sleep during `"I'm tired!"` and bright light (`raw > 3400`) for `"I want light!"` and `"Nightmare!"`.
- **HC-SR04 Ultrasonic Sensor:** Measures hand distance (`2.0–400.0 cm`) and requires holding steady within `±2.0 cm` of a randomized target distance (`5–24 cm`) across `6` consecutive `50 ms` samples (`300 ms` sustained interaction) to fulfill `"Pet me!"` and `"Nightmare!"`.
- **MPU6050 IMU (`I2C_NUM_0`):** Reads 3-axis acceleration (`±2g`) and gyroscope (`±250 °/s`) data to detect shake gestures (`accelX² + accelY² + accelZ² > 3.24 g²`) during `"I'm bored!"` and smooth lateral tilt (`accelY`) during the food-catching mini-game.

**3. Six Interactive Care Tasks & Gameplay Progression**
- **6 Distinct Prompts:**
  - `"I'm tired!"` — Cover the LDR (`+5 pts`, `+1 Health`)
  - `"I want light!"` — Shine light on the LDR (`+5 pts`, `+1 Love`)
  - `"Pet me!"` — Hold hand at target ultrasonic distance (`+8 pts`, `+1 Love`)
  - `"Nightmare!"` — Combine bright light on LDR + target ultrasonic distance (`+12 pts`, `+1 Love & Health`)
  - `"I'm bored!"` — Shake the breadboard/IMU (`+7 pts`, `+1 Love`)
  - `"I'm hungry!"` — Complete the tilt-controlled catching mini-game (`+20 pts`, `+1 Fed`)
- **Adaptive Difficulty & Speed Bonuses:** Every `3` successful tasks reduces task timers by `250 ms` (down to a `5000 ms` minimum). Completing tasks with `>= 70%`, `>= 40%`, or `>= 15%` time remaining awards `+50%`, `+30%`, or `+15%` bonus points, respectively.

**4. Non-Blocking PWM Audio Engine (LEDC)**
- Driven by `ledc` (`LEDC_TIMER_0`, 10-bit resolution) with a non-blocking state-machine sequencer (`buzzerUpdate()`) featuring automatic note-articulation gaps (`10–18 ms`) and custom per-melody duty-cycle volume levels (`130–512`).
- Plays **14 distinct melodies and SFX**: startup jingle, task alert, looping nightmare theme, urgent tempo-accelerating low-time warning (`< 3.5 s`), lullaby, purr/love chime, happy fanfare, sad melody, bite SFX, eating celebration, bomb hit, game-over dirge, UI confirmation beep, and score reset tone.

**5. Complete Game States & Debounced Controls**
- Manages `IDLE`, `TASK`, `OUTCOME`, `RESULTS`, and `GAME_OVER` states seamlessly, alongside overlay prompts (`CONFIRM_RESETD`, `RESET_DONED`).
- Software-debounced buttons (`40 ms` window) allow restarting from `GAME_OVER` (`GPIO 16`) or resetting the saved high score via a two-step confirmation within `5 s` (`GPIO 33`).

**6. Non-Blocking FreeRTOS Concurrent Architecture**
- Partitions execution into **5 independent FreeRTOS tasks** plus serial diagnostics:
  - `GameLogicTask` (Priority `4`, `30 ms` period) — core state machine, task evaluation, and scoring.
  - `SensorTask` (Priority `3`, `30 ms` period) — continuous ADC, I2C IMU, and ultrasonic polling.
  - `DisplayTask` (Priority `2`, `30 ms` period) — frame-paced LCD rendering (`70 ms` refresh) and CGRAM animation updates.
  - `BuzzerTask` (Priority `1`, `10 ms` period) — real-time note scheduling and state-synchronized audio triggers.
  - `ButtonTask` (Priority `1`, `10 ms` period) — responsive button debouncing and reset confirmation timers.

### 🌟 Bonus Features

**7. Tilt-Controlled Food-Catching Mini-Game with Sub-Pixel Sprite Scrolling**
- Triggered by `"I'm hungry!"`, transforming the 16×2 LCD into an 11-column arcade arena (`cols 0–10`) plus a live 5-column HUD (`cols 11–15` tracking caught food `X/10` and bomb hits `💣X/3`).
- Features variable-speed tilt controls (`±0.20g` deadzone; `> 0.50g` doubles movement speed from `170 ms` to `85 ms` per column) and spawns randomized falling items (`40%` Fish, `40%` Kibble, `20%` Bomb).
- **Dynamic Sub-Pixel Vertical Bit-Shifting:** `renderSlidingItem()` dynamically slices and writes 8-pixel sprites across paired top/bottom CGRAM slots (`SLOT_OBJ0_TOP/BOT`, `SLOT_OBJ1_TOP/BOT`) on every vertical step, creating smooth pixel-by-pixel falling motion across the physical gap between LCD Row 0 and Row 1.

**8. Persistent High Score via ESP32 NVS (`nvs_flash`)**
- Automatically saves new high scores to non-volatile flash memory (`namespace: "game"`, `key: "best"`), preserving the player's all-time best score across resets and power cycles.

**9. Multi-Sensor Combo Tasks & Anti-Repetition Scheduler**
- Combines simultaneous photoresistor and ultrasonic sensor thresholds in `"Nightmare!"`, and uses a weighted random task selector (`choseTask()`) that reduces repeat probability to `25%` after two consecutive identical prompts.

---

### 📸 Prototype Circuit Photo & Schematic

| Circuit Photo 1 | Circuit Photo 2 |
| :---: | :---: |
| ![Circuit Photo 1](circuit_poza.png) | ![Circuit Photo 2](circuit_poza2.png) |

### Circuit Schematic

<img src="circuit_schema.png" width="60%" alt="Circuit Schematic">

---

### 🎥 Video Demonstration

Check out the full functional demonstration showing startup, idle cat animations, LDR dark/light tasks, ultrasonic distance petting, IMU shake detection, the tilt-controlled "I'm hungry!" mini-game, PWM melodies, NVS high-score persistence, and GAME OVER / restart flow: https://www.youtube.com/watch?v=PLACEHOLDER

[![Project Video](https://img.youtube.com/vi/PLACEHOLDER/0.jpg)](https://www.youtube.com/watch?v=PLACEHOLDER)

---

### Credits & Acknowledgments

- **AI Assistance:** LLM was utilized for composing the buzzer melodies and sound effect note sequences, designing a part of the custom 5×8 CGRAM pixel-art sprites, bug fixing/debugging, and structuring this documentation.

---

### 📁 Project Repository Files Summary
- [`Sensor_game/`](./Sensor_game) — Main PlatformIO / ESP-IDF project folder containing the workspace and `platformio.ini`.
- [`Sensor_game/src/main.cpp`](./Sensor_game/src/main.cpp) — Peripheral initialization, FreeRTOS task creation (`SensorTask`, `GameLogicTask`, `DisplayTask`, `BuzzerTask`, `ButtonTask`), and serial telemetry logging.
- [`Sensor_game/src/gamelogic.cpp`](./Sensor_game/src/gamelogic.cpp) & [`include/gamelogic.h`](./Sensor_game/include/gamelogic.h) — Core virtual pet state machine, 6 care tasks, adaptive difficulty, scoring, and NVS best-score persistence.
- [`Sensor_game/src/eatinggame.cpp`](./Sensor_game/src/eatinggame.cpp) & [`include/eatinggame.h`](./Sensor_game/include/eatinggame.h) — IMU tilt-controlled food-catching mini-game with sub-pixel vertical CGRAM sprite rendering.
- [`Sensor_game/src/display.cpp`](./Sensor_game/src/display.cpp) & [`include/display.h`](./Sensor_game/include/display.h) — Low-level 4-bit HD44780 LCD driver and screen/animation state renderer.
- [`Sensor_game/src/sprites.cpp`](./Sensor_game/src/sprites.cpp) & [`include/sprites.h`](./Sensor_game/include/sprites.h) — Custom 5×8 CGRAM pixel-art sprite definitions, dynamic sprite-pack loaders, and 80-pixel timer bar renderer.
- [`Sensor_game/src/buzzer.cpp`](./Sensor_game/src/buzzer.cpp) & [`include/buzzer.h`](./Sensor_game/include/buzzer.h) — Non-blocking LEDC PWM audio sequencer and 14 custom melodies/SFX.
- [`Sensor_game/src/hardware.cpp`](./Sensor_game/src/hardware.cpp) & [`include/hardware.h`](./Sensor_game/include/hardware.h) — Pin definitions, HC-SR04 ultrasonic measurement, MPU6050 I2C driver, ADC1 readers, and debounced button handlers.
- [`Sensor_game/include/config.h`](./Sensor_game/include/config.h) — Hardware peripheral initialization routines (LCD, I2C, Ultrasonic, ADC1, LEDC, GPIO).
- `[Sensor_game/platformio.ini`](./Sensor_game/platformio.ini) — PlatformIO / ESP-IDF build configuration file.
- [`circuit_poza.png`](./circuit_poza.png) & [`circuit_poza2.png`](./circuit_poza2.png) — Prototype breadboard circuit photos.
- [`circuit_schema.png`](./circuit_schema.png) — Complete wiring schematic.
- [`img/`](./img) — Directory containing additional zoomed-in and side-angle photos of the assembled circuit.
