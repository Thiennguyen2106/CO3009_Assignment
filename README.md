# CO3009 - Microprocessors & Microcontrollers: Course Project

## Topic: Two-Road Traffic Light System on XNUCLEO-F103RB Board

---

## 👥 Group Members
| No. | Student ID | Full Name | GitHub Email | Role / Task |
|-----|------------|-----------|-----------------|-------------|
| 1   | 2453196 | Nguyễn Ngọc Thiện | thien.nguyen2453196@gmail.com      |  |
| 2   | [StudentID2] | [Member 2] | [@github2]      | |
| 3   | [StudentID3] | [Member 3] | [@github3]      |  |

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
| **D3** | `PB3` | Output Push-Pull | `TL1_A` | Traffic Light 1 - Pin A | 2 pins control 4 states |
| **D4** | `PB5` | Output Push-Pull | `TL1_B` | Traffic Light 1 - Pin B | (Red, Green, Amber, Off) |
| **D5** | `PB4` | Output Push-Pull | `TL2_A` | Traffic Light 2 - Pin A | 2 pins control 4 states |
| **D6** | `PB10` | Output Push-Pull | `TL2_B` | Traffic Light 2 - Pin B | (Red, Green, Amber, Off) |
| **D7** | `PA8` | Input (Pull-up)   | `BTN_1` | Button Module 1 - Btn 1 | Mode switch (Active LOW) |
| **D8** | `PA9` | Input (Pull-up)   | `BTN_2` | Button Module 1 - Btn 2 | Up / Next (Active LOW) |
| **D9** | `PC7` | Input (Pull-up)   | `BTN_3` | Button Module 2 - Btn 1 | Down / Prev (Active LOW) |
| **D10**| `PB6` | Input (Pull-up)   | `BTN_4` | Button Module 2 - Btn 2 | Confirm (Active LOW) |
| **I2C1** | `PB8` (SCL) / `PB9` (SDA) | I2C Mode (Remap) | `I2C1_SCL / SDA` | DHT20 (`0x38`) & 16x2 LCD (`0x21`/`0x27`/`0x3F`) | Red GROVE I2C slot |
| **On-board** | `PA5` | Output Push-Pull | `LD2` | On-board Green LED | System heartbeat (500 ms) |
| **On-board** | `PC13` | Input (`GPIO_NOPULL` EXTI) | `B1` | Blue User Button | Reset to Auto (Active LOW) |

*(Pin definitions above match `Assignment.ioc` and `Core/Inc/main.h`.)*

### Member 3 I2C / LCD / DHT20 Modules
- `i2c_scanner.c/.h`: Scans 7-bit I2C addresses (`1..127`), detects DHT20 (`0x38`) and PCF8574 LCD (`0x20..0x27`, `0x39..0x3F`), stores result in `g_i2c_scan_result`.
- `lcd.c/.h`: Non-blocking 4-bit PCF8574 I2C 16x2 LCD driver (`P0=RS, P1=RW, P2=EN, P3=BL, P4..P7=D4..D7`).
- `dht20.c/.h`: Non-blocking DHT20 state machine (CRC-8 verified, 2 s sampling interval, automatic non-blocking re-init recovery).
- `lcd_ui.c/.h`: Hardware-independent UI layer (time-sliced to at most 1 row per 100 ms tick so I2C occupancy stays `< 8 ms`).
- `member3_integration.c/.h`: Initializes I2C scanner, LCD, and DHT20, displaying a 1.5 s I2C diagnostic screen at startup.

## ⚠️ Important Setup Instructions for STM32CubeIDE

> [!CAUTION]
> **CRITICAL CONFIGURATION NOTICE**:
> 1. In STM32CubeIDE, create a project via **Board Selector** and search for **NUCLEO-F103RB** (not STM32F103C6).
> 2. In `.ioc` configuration: Go to **Pinout & Configuration -> System Core -> SYS**.
> 3. Under **Debug**, you **MUST select `Serial Wire`**.
> *Failure to do this can permanently disable the debug port, preventing the board from being flashed again!*

### Initializing Timer Interrupt:
- Configure **TIM2** to generate a periodic interrupt every **10 ms**:
  - Clock frequency $f_{TIM} = 64\text{ MHz}$ (HSI + PLL x16 per `Assignment.ioc`, `APB1TimFreq_Value = 64000000`).
  - Prescaler (PSC) = `6399`, Auto-Reload Register (ARR) = `99` $\Rightarrow T = \frac{(6399+1)(99+1)}{64\times 10^6} = 10\text{ ms}$.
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
