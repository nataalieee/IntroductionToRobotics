# Homework 6 - Three-Floor Elevator Controller

**Student:** Pogar Denisa Natalia  
**Group:** 251  
**Course:** Embedded Systems  

---

### 📑 Homework Description
This project implements an event-driven, three-floor elevator control system using an **ESP32** microcontroller and the native **ESP-IDF** framework. 

The controller manages physical floor request buttons, simulates realistic door operations and floor-to-floor movement, tracks pending floor requests, and coordinates synchronised visual and audible feedback across a 7-segment display, individual floor indicator LEDs, a movement status LED, an RGB status LED, and a passive buzzer.

---

### 🛠️ Hardware Setup & Schematics
The entire system operates on a single fixed breadboard circuit utilizing the following components:
- **ESP32** microcontroller
- **74HC595** Shift Register 
- **7-Segment Display** 
- **3 × Pushbuttons** (Floor 1, Floor 2, and Floor 3 call buttons)
- **3 × Floor Indicator LEDs** (pending request indicators)
- **1 × Movement Indicator LED** (blinks exclusively while the elevator is in transit)
- **1 × Common-Cathode RGB LED** (visualises door and directional movement states)
- **1 × Passive Buzzer** (audible feedback)
- **Current-Limiting Resistors & Jumper Wires**

> **Hardware Constraints & Precautions:**
> * Current-limiting resistors (**330 Ω**) are placed in series with each of the 7-segment display segment lines driven by the 74HC595 shift register.
> * Current-limiting resistors (**220Ω**) are connected in series with the 3 pending-floor LEDs, the movement indicator LED, the buzzer and each of the 3 RGB LED channels (Red, Green, Blue).
> * The three floor request buttons (**GPIO 19, 16, 17**) are wired to **GND** utilizing the ESP32's internal pull-up resistors, meaning an active press reads `LOW`.
> * Both the 7-segment display and the RGB LED are Common Cathode, with `GPIO 25` held `LOW` to enable the active display digit.
> * All components operate strictly within the ESP32's **3.3V** logic levels.

### Pin Mapping
| Component | Signal | ESP32 GPIO | Mode / Peripheral |
| :--- | :--- | :--- | :--- |
| **74HC595** | Data | GPIO 23 | Digital Output |
| **74HC595** | Shift Clock (`SHCP`) | GPIO 18 | Digital Output |
| **74HC595** | Latch (`STCP`) | GPIO 22 | Digital Output |
| **7-Segment Display** | Digit Enable (Common Cathode) | GPIO 25 | Digital Output (`LOW` = ON) |
| **Pushbutton 1** | Floor 1 Request | GPIO 19 | Input (`PULLUP`, Active `LOW`) |
| **Pushbutton 2** | Floor 2 Request | GPIO 16 | Input (`PULLUP`, Active `LOW`) |
| **Pushbutton 3** | Floor 3 Request | GPIO 17 | Input (`PULLUP`, Active `LOW`) |
| **Floor 1 LED** | Floor 1 Pending Indicator | GPIO 32 | Digital Output |
| **Floor 2 LED** | Floor 2 Pending Indicator | GPIO 2 | Digital Output |
| **Floor 3 LED** | Floor 3 Pending Indicator | GPIO 5 | Digital Output |
| **Movement LED** | Elevator Transit Indicator | GPIO 26 | Digital Output (Blinks when moving) |
| **RGB LED** | Red Channel | GPIO 4 | LEDC PWM (`CH 0`, `TIMER 0`) |
| **RGB LED** | Green Channel | GPIO 13 | LEDC PWM (`CH 1`, `TIMER 0`) |
| **RGB LED** | Blue Channel | GPIO 21 | LEDC PWM (`CH 2`, `TIMER 0`) |
| **Passive Buzzer** | Audio Signal | GPIO 14 | LEDC PWM (`CH 3`, `TIMER 1`) |

---

### ⚙️ Key Requirements & Functional Implementation

**1. Initial State & Progressive Floor Display**
- On boot, the elevator initializes stationary at **Floor 1** (`currentFloor = 0`, state `STOPPED`) and immediately updates the 7-segment display to show `1`.
- During multi-floor travel, the elevator steps sequentially through intermediate floors (`1 -> 2 -> 3`), updating the 7-segment display and serial logs upon reaching each floor rather than jumping directly to the destination.

**2. Floor Request Buttons & Software Debouncing**
- Three physical buttons register requests for Floors 1, 2, and 3 into a bitmask (`floorsRequested`).
- Inputs are sampled every `10 ms` in a dedicated task using `esp_timer_get_time()` and a `150 ms` per-button debounce window (`buttonsDebounce`) to eliminate mechanical bounce and prevent a single press from registering multiple times.
- Requests are accepted continuously, even while the elevator is moving or opening/closing its doors.

**3. Elevator Operating States**
The control state machine coordinates five distinct operating states (`elevatorState`):
- **`STOPPED`:** Elevator is idle at the current floor with doors open/ready; RGB LED is off.
- **`DOORS_OPEN`:** Doors open upon reaching a requested floor (`500 ms`), clearing the floor's bit from `floorsRequested` and turning off its indicator LED.
- **`DOORS_CLOSE`:** Doors close before departing or after servicing a stop (`500 ms`), accompanied by visual and audio alerts.
- **`MOVING_UP` / `MOVING_DOWN`:** Simulates floor-to-floor travel (`1500 ms` per floor), updating `currentFloor` and the 7-segment display at each floor boundary.

**4. Pending Floor Request Indicators**
- Three dedicated LEDs (**GPIO 32, 2, 5**) mirror the bits of `floorsRequested`.
- When a floor request is accepted, its LED turns ON immediately and stays illuminated until the elevator arrives at that floor and opens its doors, turning OFF once the request is serviced.

**5. Independent Movement Indicator LED**
- A separate status LED (**GPIO 26**) blinks at a `200 ms` ON / `200 ms` OFF cadence exclusively during `MOVING_UP` and `MOVING_DOWN` states, and stays `OFF` whenever the elevator is stationary.

**6. Audible Buzzer Notifications (LEDC PWM)**
- Driven via the native ESP-IDF `ledc` peripheral (`LEDC_TIMER_1`, 10-bit duty resolution):
  - **Door Open / Close Notification:** Two crisp `2000 Hz` beeps (`120 ms` ON, `100 ms` OFF).
  - **Movement Hum:** Continuous `1000 Hz` tone while travelling between floors.
  - **Idle:** Duty cycle set to `0` when stopped.

**7. Non-Blocking Concurrent Architecture & ESP-IDF Logging**
- Hardware polling, state transitions, and peripheral updates run concurrently via FreeRTOS tasks without blocking button detection during simulated travel or door intervals.
- Native `ESP_LOGI` diagnostics report system initialization, incoming floor requests, state transitions (`MOVING UP`, `MOVING DOWN`, `DOORS CLOSING`), and floor arrivals over the Serial Monitor.


### 🌟 Bonus Features

**8. 74HC595 Shift Register Display Driver**
- Uses a **74HC595** serial-in, parallel-out shift register to drive the 7-segment display using only 3 data/control lines (`DS`, `SHCP`, `STCP`) plus digit enable.
- Custom bit-banging in `setDisplayNumber()` shifts 8-bit segment encodings (`byteEncodings[]`) MSB-first via bitwise operations (`>>`, `&`, `~`) without external display libraries.
  - Floor 1: `0b01100000` 
  - Floor 2: `0b11011010` 
  - Floor 3: `0b11110010` 

**9. Directional Floor Scheduling (Bitmask LOOK-Style Logic)**
- Instead of strictly servicing requests in arrival order, uses bitwise checks on `floorsRequested` to continue servicing upper floor requests and intermediate stops along the way before reversing direction downward.

**10. RGB LED Visual State Feedback**
- A Common-Cathode RGB LED driven by 3 synchronized 8-bit PWM channels provides instant visual cues:
  - **Blinking Green:** Doors Opening
  - **Blinking Red:** Doors Closing 
  - **Solid Blue:** Moving Up 
  - **Yellow:** Moving Down 
  - **OFF:** Stationary

**11. Multi-Task & Multicore FreeRTOS Execution**
- The application is partitioned into five independent FreeRTOS tasks pinned across both ESP32 CPU cores using `xTaskCreatePinnedToCore()`:
  - **Core 0:** `input` (priority `3`, `10 ms` polling), `leduri` (priority `1`), and `RGB led` (priority `1`) — handling fast input capture and visual indicator updates.
  - **Core 1:** `elevator logic` (priority `3`) and `Buzzer` (priority `1`) — isolating state-machine transitions and PWM audio generation from input polling.

---

### 📸 Prototype Circuit Photo & Schematic

| Circuit Photo 1 | Circuit Photo 2 |
| :---: | :---: |
| ![Circuit Photo 1](circuit_poza.png) | ![Circuit Photo 2](circuit_poza2.png) |

### Circuit Schematic

<img src="circuit_schema.png" width="60%" alt="Circuit Schematic">

### Serial Monitor Output

<img src="serial_monitor_hm6.png" width="60%" alt="Serial Monitor Logs">

---

### 🎥 Video Demonstration

Check out the full functional demonstration showing startup at Floor 1, floor requests registered both while idle and in transit, sequential 7-segment floor updates, pending request LEDs, movement LED blinking, RGB state indicators, buzzer notifications, and ESP-IDF serial logs: https://www.youtube.com/watch?v=osnTQ_7j45M

[![Project Video](https://img.youtube.com/vi/osnTQ_7j45M/0.jpg)](https://www.youtube.com/watch?v=osnTQ_7j45M)

---

### Credits & Acknowledgments

- **AI Assistance:** LLM was utilized for code review, debugging and structuring this documentation.

---

### 📁 Project Repository Files Summary
- [`Homework6/`](./Homework6) — Main PlatformIO / ESP-IDF project folder containing the workspace and `platformio.ini`.
- [`Homework6/src/main.cpp`](./Homework6/src/main.cpp) — Core elevator state machine, 74HC595 shift-register driver, and FreeRTOS multicore tasks[cite: 1].
- [`Homework6/include/config.h`](./Homework6/include/config.h) — GPIO, LEDC PWM timer/channel definitions, and hardware initialization.
- [`Homework6/platformio.ini`](./Homework6/platformio.ini) — PlatformIO configuration file.
- [`img/`](./img) — Directory containing additional zoomed-in and side-angle photos of the assembled circuit.
- [`circuit_poza.png`](./circuit_poza.png) & [`circuit_poza2.png`](./circuit_poza2.png) — Circuit photos.
- [`circuit_schema.png`](./circuit_schema.png) — Complete wiring schematic.
- [`serial_monitor_hm6.png`](./serial_monitor_hm6.png) — Captured ESP-IDF Serial Monitor log output.
