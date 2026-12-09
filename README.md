# G8RTOS Bowl

A real-time American football game built from scratch on a TI Tiva microcontroller, using a custom preemptive RTOS, with concurrent gameplay, graphics, audio, and input handling.

[Watch the demo on YouTube!](https://www.youtube.com/watch?v=hMlsVaNh7H0)

## Project Overview

This was the final project for EEL 4745: Microprocessor Applications 2 (RTOS). It pairs a custom-built RTOS with a playable American football game, running on a TI Tiva TM4C123 LaunchPad with a Multimod board. It demonstrates preemptive scheduling, semaphores, FIFOs, periodic and aperiodic events, and dynamic threads, all under real timing and hardware constraints.

Gameplay includes animated players, route-based receiver AI, real-time collision detection, joystick-controlled play calling, sound effects, and a football state machine covering downs, drives, scoring, kickoffs, and turnovers.

## Hardware & Platform

- **MCU:** TI TM4C123GH6PM (ARM Cortex-M4F)
- **Display:** ST7789 LCD over SPI
- **Inputs:** analog joystick and push buttons (GPIO plus an I2C expander)
- **Audio:** UART-based sound trigger system, driven by a companion script on a connected PC
- **Peripherals used:** SPI, UART, ADC, GPIO, I2C, timers, interrupts

## System Architecture

### Custom RTOS Built from Scratch (G8RTOS)

- Preemptive, priority-based scheduler
- Dynamic thread creation and termination
- Blocking, sleeping, and yielding threads
- Spin-lock semaphores for shared resources (SPI, UART, I/O)
- FIFO-based inter-process communication
- Periodic, aperiodic (interrupt-driven), and background threads

### Thread Model

- **Background/system threads:** idle thread, periodic screen redraw thread
- **Gameplay threads (dynamic):** QB, WR, and DB behavior threads; ball physics; passing, tackling, touchdown, and incomplete-pass handlers; game state transitions (kickoff, play select, fourth down, end of game)
- **Interrupt-driven threads:** GPIO button interrupts, joystick press interrupts

Threads are created and killed dynamically to match the current game state, keeping CPU idle time low and the system responsive.

## Gameplay Features

- Route-based receiver AI (slant, go, curl, in, out, post, corner)
- Joystick-controlled quarterback and ball carrier
- Real-time collision detection (DB vs. WR/QB)
- Football logic: downs, line of scrimmage, end zones, touchdowns, field goals, turnovers, drives
- Animated sprites with flicker-free rendering
- Audio cues for game events (touchdown, tackle, incomplete pass, win/loss)
- Custom bitmap sprites for players, UI, and menus

## Concurrency & Synchronization

- Semaphores protect SPI, UART, joystick, and button access
- FIFOs pass data between threads
- Periodic events redraw the screen every 100 ms
- Aperiodic events respond immediately to hardware interrupts

## Tech Stack

- **Language:** C
- **RTOS:** custom G8RTOS
- **Toolchain:** TI Code Composer Studio
- **Drivers:** custom Multimod peripheral drivers

## Running the Audio

The sound effects play on a PC connected to the microcontroller over UART, not on the board itself. Run `assets/Python_on_PC/sound.py` on a laptop connected to the Tiva LaunchPad, and change the `COM` port in the script if needed to match your machine.

## Screenshots

![Home screen screenshot](assets/images/home.png)

![Start screen screenshot](assets/images/start.png)

![Plays selection screenshot](assets/images/plays.png)

![Gameplay screenshot](assets/images/gameplay.png)

More details on the project writeup: https://apaezs.github.io/projects/1_project/

## Repository Layout

- `src/` — application source: `main.c`, `extra.c/.h` (field/game-object logic), `threads.c/.h` (G8RTOS threads), `uartstdio.c/.h`
- `lib/` — `G8RTOS/` (the custom RTOS), `MultimodDrivers/` (peripheral drivers), `driverlib/` (TI TivaWare)
- `assets/` — `bitmaps/` (sprite data compiled into the firmware), `images/` (README screenshots), `Python_on_PC/` (PC-side audio script + sound files)
- `targetConfigs/`, `tm4c123gh6pm.cmd` — CCS target config and linker script (must stay at the project root; CCS looks for both by convention)
- `.ccsproject`, `.cproject`, `.project`, `.settings/`, `.launches/` — Code Composer Studio project metadata
