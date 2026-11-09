# CO3009 - Microprocessors & Microcontrollers: Course Project

## Topic: Two-Road Traffic Light System on XNUCLEO-F103RB Board

---

## 👥 Group Members
| No. | Student ID | Full Name | GitHub Username | Role / Task |
|-----|------------|-----------|-----------------|-------------|
| 1   | [StudentID1] | [Member 1] | [@github1]      | Group Leader / Scheduler, FSM |
| 2   | [StudentID2] | [Member 2] | [@github2]      | Hardware drivers (DHT20, LCD) |
| 3   | [StudentID3] | [Member 3] | [@github3]      | Button debouncing, Testing, Report |

---

## 📌 Project Overview
This project implements an intelligent traffic light controller for a two-road intersection using the **XNUCLEO-F103RB** board (STM32F103RB MCU). The system is built upon a non-preemptive **$O(1)$ Cooperative Task Scheduler** with hardware/software layer separation and modular Finite State Machines (FSM).

### Key Features
1. **$O(1)$ Scheduler**:
   - Manages all system tasks without blocking calls (`HAL_Delay` is strictly prohibited).
   - Functions: `SCH_Add_Task()`, `SCH_Delete_Task()`, `SCH_Update()` (strictly $O(1)$ complexity via sorted delta-delay list), and `SCH_Dispatch_Tasks()`.
   - Supports both periodic tasks and one-shot tasks.
2. **Automatic Mode**:
   - Manages normal traffic cycling: RED – GREEN – AMBER across two perpendicular roads.
   - Strictly ensures mutually safe transitions (both roads are never GREEN concurrently).
3. **Manual Mode**:
   - Allows users to manually force and switch traffic light phases using push buttons.
4. **Timing Adjustment Mode (Tuning Mode)**:
   - Configures duration of Red, Green, and Amber states using buttons and displays current settings on the LCD.
   - Enforces time consistency rules (e.g., $T_{\text{Red}} = T_{\text{Green}} + T_{\text{Amber}}$).
5. **Environment Monitoring**:
   - Reads ambient temperature and relative humidity from the **DHT20** sensor via I2C.
   - Periodically updates sensor values on the **1602 LCD**.

---

## 🔌 Hardware Pin Mapping
Based on XNUCLEO-F103RB and GROVE expansion shield connections:

| Arduino Pin | STM32 Pin | GPIO Mode | User Label (.ioc) | Connected Device | Notes |
|:-----------:|:---------:|:---------:|:-----------------:|:----------------:|:------|
| **D3** | `PB0` (or per schematic) | Output Push-Pull | `TL1_A` | Traffic Light 1 - Pin A | 2 pins control 4 states |
| **D4** | `PB7` (or per schematic) | Output Push-Pull | `TL1_B` | Traffic Light 1 - Pin B | (Red, Green, Amber, Off) |
| **D5** | `PB6` (or per schematic) | Output Push-Pull | `TL2_A` | Traffic Light 2 - Pin A | 2 pins control 4 states |
| **D6** | `PB1` (or per schematic) | Output Push-Pull | `TL2_B` | Traffic Light 2 - Pin B | (Red, Green, Amber, Off) |
| **D7** | `PC7` (or per schematic) | Input (Pull-up)   | `BTN_1` | Button Module 1 - Btn 1 | Active LOW / Debounced |
| **D8** | `PA9` (or per schematic) | Input (Pull-up)   | `BTN_2` | Button Module 1 - Btn 2 | Active LOW / Debounced |
| **D9** | `PA8` (or per schematic) | Input (Pull-up)   | `BTN_3` | Button Module 2 - Btn 1 | Active LOW / Debounced |
| **D10**| `PB10` (or per schematic)| Input (Pull-up)   | `BTN_4` | Button Module 2 - Btn 2 | Active LOW / Debounced |
| **I2C1** | `PB8` (SCL) / `PB9` (SDA) | I2C Mode | `I2C1_SCL / SDA` | DHT20 & LCD | Red GROVE I2C slot |
| **On-board** | `PA5` / `PC9` | Output Push-Pull | `LED_GREEN` | On-board LEDs | System heartbeat |
| **On-board** | `PC13` | Input | `B1_USER` | Blue User Button | Mode toggle / Reset |

*(Note: Verify exact pin definitions against the board schematic in section 2.1 - 2.2 of the project guide).*

---

## 🗂️ Project Directory Structure
```text
.
├── .gitignore                      # Git ignore patterns for CubeIDE build artifacts
├── README.md                       # Project documentation & instructions
├── Core/
│   ├── Inc/
│   │   ├── global.h                # Global variables, states, timing macros
│   │   ├── scheduler.h             # O(1) Scheduler API & data structures
│   │   ├── software_timer.h        # Auxiliary software timers for FSMs
│   │   ├── button.h                # Button reading & debouncing module
│   │   ├── traffic_light.h         # Traffic light GPIO control driver
│   │   ├── dht20.h                 # DHT20 temperature & humidity sensor driver (I2C)
│   │   ├── lcd.h                   # I2C 1602 LCD display driver
│   │   ├── fsm_automatic.h         # Finite state machine for Automatic mode
│   │   ├── fsm_manual.h            # Finite state machine for Manual mode
│   │   └── fsm_tuning.h            # Finite state machine for Tuning mode
│   └── Src/
│       ├── global.c
│       ├── scheduler.c
│       ├── software_timer.c
│       ├── button.c
│       ├── traffic_light.c
│       ├── dht20.c
│       ├── lcd.c
│       ├── fsm_automatic.c
│       ├── fsm_manual.c
│       └── fsm_tuning.c
```

---

## ⚠️ Important Setup Instructions for STM32CubeIDE

> [!CAUTION]
> **CRITICAL CONFIGURATION NOTICE**:
> 1. In STM32CubeIDE, create a project via **Board Selector** and search for **NUCLEO-F103RB** (not STM32F103C6).
> 2. In `.ioc` configuration: Go to **Pinout & Configuration -> System Core -> SYS**.
> 3. Under **Debug**, you **MUST select `Serial Wire`**.
> *Failure to do this can permanently disable the debug port, preventing the board from being flashed again!*

### Initializing Timer Interrupt:
- Configure **TIM2** to generate a periodic interrupt every **10 ms**:
  - Clock frequency $f_{TIM} = 8\text{ MHz}$ (or as configured in Clock Tree).
  - Prescaler (PSC) = `7999`, Auto-Reload Register (ARR) = `9`.
  - Enable TIM2 global interrupt in NVIC.
  - In `main.c`, start timer with `HAL_TIM_Base_Start_IT(&htim2);`.
  - In `HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)`, call `SCH_Update();`.

---

## 🛠️ Build & Flash Instructions
1. Clone the repository:
   ```bash
   git clone https://github.com/Thiennguyen2106/CO3009_Assignment.git
   ```
2. Open **STM32CubeIDE** and import this repository as an Existing Project into your workspace.
3. Build the project: Click **Project -> Build All** (`Ctrl + B`). Verify `0 errors, 0 warnings`.
4. Connect the **XNUCLEO-F103RB** board via Mini-USB cable.
5. Click **Run -> Run** (`Ctrl + F11`) or **Debug** (`F11`) to flash the firmware.

---

## 📝 Git Workflow & Contribution Guidelines
- Do not commit build directories (`Debug/`, `Release/`) or generated binary files (`.elf`, `.hex`, `.o`).
- Use clear commit messages adhering to conventional commits:
  - `feat(scheduler): implement O(1) sorted delta-list task addition`
  - `feat(button): add 3-stage debouncing and long press detection`
  - `feat(fsm): implement automatic traffic cycling state machine`
  - `fix(lcd): correct I2C slave address shifting`
