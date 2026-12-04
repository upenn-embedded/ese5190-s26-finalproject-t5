# MyBrew Requirements Specification (Derived from Current Firmware)

This document restates the SRS and HRS from the [project README](../README.md) (sections 5 and 6) so that they describe what the firmware in this folder actually does. It was written by reading the code (`Coffee_Machine.c`, the drivers and `Config.h`, version of 2026-12-04), not by testing.

- IDs SRS-01 to SRS-08 and HRS-01 to HRS-08 keep their original topics so the two documents can be compared line by line. New requirements continue from SRS-09 and HRS-09.
- Every number is a `Config.h` value or a driver constant and changes if those are edited.
- **Verify** says how each requirement should be checked. Unless a measured value is quoted, a requirement has **not** been formally verified.

## Changes from the Original Specification

| ID | Original | Now |
|---|---|---|
| SRS-01 | Timer interrupts schedule encoder, scale, display | One 1 ms timebase (Timer2) plus a non-blocking super-loop; tasks are polled, not interrupt-driven |
| SRS-02 | Encoder via GPIO interrupts | Encoder polled every loop; a joystick was added for navigation |
| SRS-03 | Milk temperature sensing | **Removed** (no free pins). Its role as a dispensing interlock is replaced by empty-reservoir detection (SRS-09) |
| SRS-05 | PWM pump control | On/off control, one pump at a time |
| SRS-07 | Stop on target, cup removal, scale fault | Adds pump timeout, user cancel and empty reservoir; cup removal now returns to the start page |
| SRS-08 | States `INIT`…`COMPLETE`, three ingredient LEDs | Eight states (below); LEDs are wired to the pump drivers, not the MCU |
| SRS-09 to SRS-12 | — | **New:** empty reservoir, buzzer patterns, standby, ultrasonic tare guard |
| HRS-02 | MOSFET driver accepting PWM | On/off drive only |
| HRS-05 | Temperature sensor | **Removed** |
| HRS-08 | Audible notification | Passive buzzer on PD0 through a transistor |
| HRS-09, HRS-10 | — | **New:** ultrasonic sensor, MCU pin and timer budget |

## Software Requirements Specification (SRS)

### Definitions

| Term | Meaning in this firmware |
|---|---|
| Super-loop | `main()` calls `CoffeeMachine_Update()` forever. Each call does one pass and returns; nothing waits in a loop for a condition. |
| `millis()` | Milliseconds since power-up, counted by the Timer2 interrupt. All timeouts compare against it. |
| Tare | Averaging 8 empty-scale readings into the zero point `zero_raw`. |
| Baseline | Averaging 8 readings with the empty cup on the scale (`cup_raw`); progress is measured from it. |
| Settling | The 500 ms wait after a pump stops, so the tube finishes dripping before the next pump starts. |
| `sonar_near` | The ultrasonic sensor sees a cup on the platform (3 readings ≤ 50 mm). |
| Presence | Any ultrasonic echo within 1 m; used only for screen standby. |

### Functionality

| ID | Requirement | Verify |
|---|---|---|
| **SRS-01** | **Timing.** Timer2 interrupts at 4 kHz; every 4th interrupt advances `millis()` by 1 ms. The main loop never blocks for long. The longest waits are an ultrasonic measurement (≤ about 12 ms, at most once every 100 ms), two ADC conversions per joystick axis, LCD SPI writes, and the 24-bit HX711 read, during which interrupts are off for tens of µs. The ultrasonic sensor is scanned every 100 ms, the scale is read whenever it has data, and the LCD is redrawn at most every 100 ms. | Toggle a spare test pin once per loop and measure the loop period with a logic analyzer; check that the 10 s standby fires at 10 s ± 0.1 s. |
| **SRS-02** | **User input.** The rotary encoder is polled every loop and decoded from its quadrature sequence; 4 transitions = one step (±1 g). The push button is debounced for 25 ms and reports one event per press. The button confirms Brew, cancels a running brew, resets after an error or empty reservoir, starts the tare, and wakes the screen. A two-axis joystick (ADC, centre measured from 32 samples at power-up, dead zone 100, release threshold 60) emits one event when it returns to centre: left/right selects Water/Coffee/Milk, down selects Brew, up returns from Brew to Water. | Detect at least 19 of 20 steps in each direction and 10 of 10 presses; 10 of 10 joystick moves in each direction. |
| **SRS-03** | **Removed.** Temperature sensing is out of scope: no pins are left for the sensor, and the firmware contains no temperature code. | — |
| **SRS-04** | **Weight measurement.** The HX711 is read as a signed 24-bit value (channel A, gain 128). Grams = (raw − reference) ÷ `SCALE_COUNTS_PER_GRAM` (−413 counts/g; must be calibrated for the load cell). Tare starts only when the user presses the knob, takes 8 readings within 5 s, and is rejected if they vary by more than 500 counts (about 1.2 g). A cup is detected when the net weight is ≥ 2 g for 3 consecutive readings (2 if `sonar_near`). The baseline is taken 300 ms after Brew is pressed, from 8 readings within 5 s. Each ingredient is measured from its own starting weight, so earlier drips do not count towards it. | Weigh at least three known masses and compare with a reference scale; repeat a brew with three different empty cups. |
| **SRS-05** | **Pump control.** Pumps are switched on and off digitally (no PWM), active HIGH. All pumps are forced off before any other initialisation. Only one pump runs at a time, in the order water → coffee → milk; ingredients set to 0 g are skipped. A pump stops when its ingredient's weight gain reaches the target, followed by 500 ms of settling. Recipes are set in 1 g steps with a total of at most 100 g. | Check PC2–PC4 with a logic analyzer: never more than one HIGH, correct order and skipped zero-gram ingredients. |
| **SRS-06** | **Display and logging.** The ST7735 LCD (SPI) shows each ingredient's target, the recipe total, the poured weight, a progress bar with a percentage, a status line, a highlight on the selected item, and a red `EMPTY` label on an empty ingredient. Only changed areas are redrawn, at most 10 times per second. UART0 (9600 baud, 8N1, TX only, interrupt-driven) logs each state change and `STANDBY`, `WAKE` and `CUP_REMOVED`. A log line is dropped rather than delaying the control loop if the previous line is still being sent. | Run a brew while capturing UART; the logged state sequence matches the screen. |
| **SRS-07** | **Safety.** All pumps turn off, as the first action, when: the target is reached (normal stop); the cup is removed (2 consecutive readings < 2 g; returns to the tare page); the scale sends no data for 1 s outside the tare, error and empty pages (→ `ERROR`); one pump has run for 100 s (→ `ERROR`); the user presses the knob during baseline or brewing (→ `ERROR`); or the reservoir is empty (→ `EMPTY`, see SRS-09). Stop latency is set by the HX711 sample rate: cup removal needs two samples. | Over at least 10 water runs, lift the cup and unplug the HX711 while a pump runs; measure the delay from the event to the pump pin going LOW. |
| **SRS-08** | **State machine.** States: `TARE`, `WAIT_CUP`, `CONFIGURE`, `BASELINE`, `BREWING`, `READY`, `ERROR`, `EMPTY`. Pumps can only be on in `BREWING`. Transitions are listed in the table below. | Exercise every transition and compare the UART log with the table. |
| **SRS-09** | **Empty reservoir detection.** While a pump runs, the cup must gain at least 1 g in every 10 s window. If not, the pump stops and the machine enters `EMPTY`: the ingredient is marked `EMPTY` in red, the status line shows `Refill <liquid> + press`, and the buzzer sounds once (SRS-10). A knob press returns to the tare page; the interrupted drink is not resumed. | Run each pump from an empty container; `EMPTY` must appear 10–11 s after the pump starts. |
| **SRS-10** | **Audible feedback.** The buzzer is driven with a square wave generated in the Timer2 interrupt (frequency = 2000 Hz ÷ half-period ticks) and never blocks the loop. Drink ready: two 120 ms beeps at 2 kHz with a 100 ms gap. Empty reservoir: one 1 s beep at 500 Hz, which stops early if the user presses the knob. Errors are shown on the LCD only; there is no error beep. | Record the buzzer pin with a logic analyzer; check frequency and timing. |
| **SRS-11** | **Presence detection and standby.** Ultrasonic readings beyond 1 m (or with no echo) count as "nothing". Standby is only allowed on the tare page (before zeroing starts) and in `WAIT_CUP`. After 10 s with nothing within 1 m, the backlight turns off and the display is switched off; the screen contents are kept. One echo within 1 m, a knob press or leaving those two states turns the screen back on. The knob press that wakes the screen does nothing else. | Walk away for 10 s, return within 1 m, and check that the screen turns off and back on; test knob wake-up with the sensor covered. |
| **SRS-12** | **Ultrasonic tare guard.** On the tare page, if the sensor sees a cup (3 readings ≤ 50 mm), zeroing is refused or aborted and the status line shows `Remove cup + press`. The cup counts as gone after 3 readings > 60 mm or with nothing within 1 m. Weight alone still decides whether a cup is present in every other state. | Place a cup on the tare page and press: zeroing must not start. Lift the cup: zeroing must work. |

### State Transitions (SRS-08)

| From | Event | To |
|---|---|---|
| (power-up) | — | `TARE` |
| `TARE` | Knob pressed, no cup seen by the sensor, 8 stable readings | `WAIT_CUP` |
| `TARE` | Scale silent > 1 s or tare not finished in 5 s | `ERROR` |
| `WAIT_CUP` | Cup weight confirmed | `CONFIGURE` |
| `CONFIGURE` | Brew pressed, recipe > 0 g and cup on scale | `BASELINE` |
| `CONFIGURE` / `BASELINE` / `BREWING` | Cup removed | `TARE` ("Cup removed + press") |
| `BASELINE` | 8 readings averaged | `BREWING` |
| `BASELINE` / `BREWING` | Knob pressed (cancel), scale silent > 1 s, baseline not finished in 5 s, pump timeout | `ERROR` |
| `BREWING` | All ingredients done | `READY` (two high beeps) |
| `BREWING` | < 1 g gained in 10 s | `EMPTY` (one low beep) |
| `READY` | Cup removed | `TARE` |
| `ERROR` / `EMPTY` | Knob pressed | `TARE` |

## Hardware Requirements Specification (HRS)

| ID | Requirement | Verify |
|---|---|---|
| **HRS-01** | **Power.** A 12 V supply (USB-C PD sink) powers the pumps; a buck converter supplies 5 V to the MCU, LCD, HX711, sensors and buzzer, within ±5% at ≥ 500 mA. **Open issue:** the MVP measured 12.20 V and **5.45 V**, which is above the 5.25 V limit. The buck output should be trimmed, or the tolerance revised. | Measure 5 V under load with all three pumps running and the backlight on. |
| **HRS-02** | **Pump drivers.** Three 12 V pumps, each switched by its own driver from PC2 (water), PC3 (coffee) and PC4 (milk), active HIGH, on/off only. The MCU pins are inputs during reset and programming, so each driver must keep its pump **off** when its input floats (gate or base pull-down). Each driver needs flyback protection. The pump indicator LEDs are wired to the driver outputs. | Hold the MCU in reset with 12 V applied: no pump may run. |
| **HRS-03** | **Dispensing rate.** Each pump shall deliver at least 50 mL in 60 s. **The firmware adds two limits:** at least 1 g every 10 s, or `EMPTY` is reported; and the whole ingredient within the 100 s pump timeout. One ingredient can be set to the full 100 g, so a pump needs **≥ 1 g/s**. The original 50 mL / 60 s (≈ 0.83 g/s) is not enough; either faster pumps are needed or `PUMP_TIMEOUT_MS` must be raised. | Time 100 g of water from each pump. |
| **HRS-04** | **Weight sensing.** A load cell read through an HX711 (DT PD5, SCK PD7) measures the cup and its contents over at least 0–500 g with ±5 g accuracy after calibration. With the platform still, 8 consecutive readings shall vary by less than 500 counts (≈ 1.2 g) so that tare succeeds, and the scale must resolve the 1 g changes used by SRS-09. | Calibrate with known masses; log 8-reading spreads with the pumps running. |
| **HRS-05** | **Removed.** No temperature sensor. | — |
| **HRS-06** | **User input.** A mechanical rotary encoder (A/B on PD2/PD3, push button on PD4, internal pull-ups, button active-low) and a two-axis analog joystick (X on PC1/ADC1, Y on PC0/ADC0, AVcc reference). The joystick must be centred when the machine powers up. | Same counts as SRS-02. |
| **HRS-07** | **Display.** A 1.8" ST7735 TFT, 160 × 128, on SPI0 (DC PB0, RST PB1, CS PB2, MOSI PB3, SCK PB5). The backlight is PWM-controlled from PD6 (Timer0 ≈ 244 Hz) and must turn fully off at duty 0 for standby. | Check that standby turns the backlight off completely. |
| **HRS-08** | **Audible feedback.** A small passive buzzer on PD0, switched by a low-side NPN or N-MOSFET (not driven directly from the pin), plays 500 Hz and 2 kHz tones. It shall be audible at 0.5 m in a quiet room. | Listen at 0.5 m for both tones. |
| **HRS-09** | **Ultrasonic sensor.** An HC-SR04-style sensor (TRIG PC5, ECHO PB4) measures up to 1 m (6 ms echo timeout). It must be mounted so that it sees a cup on the platform within 50 mm **and** a person standing in front of the machine within 1 m. PB4 is also the ISP MISO line, so ECHO must be disconnected while programming. | Check that `sonar_near` turns on with a cup in place and that a person at 1 m wakes the screen. |
| **HRS-10** | **MCU and resource budget.** ATmega328PB with a 16 MHz external crystal. Timers: Timer0 runs the backlight PWM, Timer1 times the ultrasonic echo, Timer2 drives the 1 ms timebase and the buzzer tone. **No GPIO is spare:** PORTE cannot be used on this board, and PD0 (the last free pin, UART RX) now drives the buzzer, so the UART is TX-only. | Compare the pin map in `Pins.h` with the wiring. |

### Pin Map (from `Pins.h`)

| Port | Pin | Function |
|---|---|---|
| PB | PB0, PB1, PB2, PB3, PB5 | LCD DC, RST, CS, MOSI, SCK |
| PB | PB4 | Ultrasonic ECHO (shared with ISP MISO) |
| PB | PB6, PB7 | 16 MHz crystal |
| PC | PC0, PC1 | Joystick Y, X (ADC) |
| PC | PC2, PC3, PC4 | Pumps: water, coffee, milk |
| PC | PC5 | Ultrasonic TRIG |
| PC | PC6 | RESET |
| PD | PD0 | Buzzer |
| PD | PD1 | UART0 TX |
| PD | PD2, PD3, PD4 | Encoder A, B, push button |
| PD | PD5, PD7 | HX711 DT, SCK |
| PD | PD6 | LCD backlight PWM (OC0A) |
