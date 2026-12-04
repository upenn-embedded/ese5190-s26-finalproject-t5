## Post-MVP Update

This update follows the [Remaining Work](../README.md#remaining-work) list from the MVP Demo. Since then, we have completed empty-reservoir detection and screen standby, added a buzzer, and removed the temperature sensor from the project scope.

| Item | Status | Summary |
|---|---|---|
| Buzzer | Added | Driven from **PD0** through a low-side transistor switch; non-blocking driver |
| Empty reservoir detection | Implemented | Less than 1 g gained during 5 s of pumping → stop all pumps, sound a 2 s beep, show `EMPTY` |
| Screen standby | Implemented | Nothing within 1 m for 10 s while no cup is present → screen off; one echo turns it back on |
| Ultrasonic range | Limited to 1 m | Readings beyond 1000 mm are treated as "nothing detected" |
| Tare guard | Implemented | If the ultrasonic sensor sees a cup during `TARE`, zeroing is blocked and the LCD asks the user to remove the cup |
| Temperature sensor (SRS-03, HRS-05) | Removed from scope | Not enough free pins; the MyBrew firmware never contained temperature code, so no code was removed |

> All firmware changes passed a host-side syntax check. They have **not** yet been compiled with the AVR toolchain or tested on the prototype.

### Pin Assignment

PORTE cannot be used on our board. With every other pin already assigned, **PD0** (UART0 RX) is the only free GPIO. The firmware enables only UART TX, so the buzzer can use this pin.

| Port | Pins in use | Free |
|---|---|---|
| PB | PB0–PB3, PB5 LCD · PB4 sonar ECHO · PB6/PB7 crystal | — |
| PC | PC0/PC1 joystick · PC2–PC4 pumps · PC5 sonar TRIG · PC6 RESET | — |
| PD | **PD0 buzzer** · PD1 UART TX · PD2–PD4 encoder · PD5/PD7 HX711 · PD6 backlight | — |

### Buzzer Driver Circuit

A small 2-pin buzzer can draw 20–30 mA, which is close to the GPIO limit. We therefore switch it with a low-side NPN or N-MOSFET instead of driving it from the pin directly.

```text
          +5V                              +5V
           │                                │
       ┌───┴───┐                        ┌───┴───┐
       │Buzzer │  (opt. 1N4148           │Buzzer │
       └───┬───┘   across buzzer)        └───┬───┘
           │ C                               │ D
PD0 ─[1kΩ]─┤ S8050 / 2N2222    PD0 ─[100Ω]─┤ 2N7000 / AO3400
           │ E                          │    │ S
          GND                       [100kΩ] GND
                                        │
                                       GND
```

| Buzzer type | `BUZZER_PASSIVE` | Drive method |
|---|---|---|
| Active (built-in oscillator, default) | `0` | PD0 held HIGH while sounding |
| Passive (needs a square wave) | `1` | The 1 ms Timer2 ISR toggles PD0, producing a 500 Hz tone |

The driver (`Buzzer.c`) does not block: `buzzer_beep(now, ms)` starts a beep, and `buzzer_update(now)` in the main loop turns it off when the time is up.

### Empty Reservoir Detection

The containers have no level sensors. Instead, the firmware uses the scale: a running pump must keep increasing the cup weight.

```text
 Pump N starts ──> save check weight + time
        │
        ▼
 every new HX711 sample while Pump N runs:
   reached target? ── yes ──> stop pump, settle, next pump
        │ no
   5 s since check? ── no ──> keep pumping
        │ yes
   gained ≥ 1 g? ── yes ──> reset check weight + time, keep pumping
        │ no
        ▼
 ALL PUMPS OFF → EMPTY state → 2 s beep → LCD shows "EMPTY"
        │
   knob press (user refilled)
        ▼
 TARE (start page; the interrupted drink is abandoned)
```

The LCD shows which liquid ran out. That ingredient's box gets a red border and the label `EMPTY`. The status bar turns red and shows `Refill water + press` (or coffee or milk). The existing 100 s pump timeout remains as a backup safety check.

### Ultrasonic Range Limit and Screen Standby

`ultrasonic_distance_mm()` now returns 1–1000 mm, or 0 for "nothing within 1 m / no valid echo". The echo timeout (6 ms ≈ 1.03 m round trip) already covers this range.

Standby is only allowed while no cup is involved, in `TARE` (before zeroing starts) and in `WAIT_CUP`:

| Condition | Result |
|---|---|
| No echo within 1 m for 10 s | Backlight off and `DISPOFF` sent to the ST7735 (display RAM is kept) |
| One echo within 1 m | Screen on immediately |
| Knob pressed while dark | Screen on; this press is used only to wake the screen and does not start a tare |
| Stage leaves `TARE`/`WAIT_CUP` (e.g. a cup is placed) | Screen on |

We added the knob wake-up so that a faulty ultrasonic sensor cannot leave the screen dark permanently.

### Tare Guard: No Cup During Zeroing

Previously the firmware trusted the user's knob press, so the scale could be zeroed with a cup on it. The cup's weight then became the new zero, and cup detection and dispensing were wrong for that cycle. The ultrasonic sensor now guards the tare:

| Situation in `TARE` | Result |
|---|---|
| Sonar confirms a cup (3 readings ≤ `CUP_DISTANCE_MM`) | Status shows `Remove cup + press`; knob presses are ignored |
| A cup is detected while zeroing is in progress | Zeroing is aborted and the same prompt is shown |
| Cup removed (3 readings > `CUP_RELEASE_MM`, or nothing within 1 m) | Prompt returns to `Empty scale + press`; zeroing works normally |

"Nothing within 1 m" now counts as a far reading. Without this, the cup flag could stay set after the cup is lifted (the sensor returns 0 when nothing is in range) and block the tare indefinitely. The weight-based cup checks are unchanged. The guard only works if the sensor is mounted so that it actually sees the cup on the platform.

### Updated State Machine

```mermaid
stateDiagram-v2
    [*] --> TARE
    TARE --> WAIT_CUP: knob + stable zero + sonar sees no cup
    WAIT_CUP --> CONFIGURE: cup weight confirmed
    CONFIGURE --> WAIT_CUP: cup removed
    CONFIGURE --> BASELINE: Brew + knob
    BASELINE --> BREWING: cup weight averaged
    BREWING --> READY: all targets reached
    READY --> TARE: cup removed
    BREWING --> EMPTY: under 1 g gained in 5 s
    EMPTY --> TARE: knob (refilled)
    BASELINE --> ERROR: cancel / cup removed / scale fault
    BREWING --> ERROR: cancel / cup removed / scale fault / timeout
    ERROR --> TARE: knob
    note right of WAIT_CUP: Standby (screen off) is only\npossible in TARE and WAIT_CUP
```

### New Configuration Parameters (`Config.h`)

| Macro | Default | Meaning |
|---|---:|---|
| `EMPTY_CHECK_MS` | `5000` | Pumping window for the empty-reservoir check |
| `EMPTY_MIN_GAIN_G` | `1` | Minimum weight gain per window |
| `EMPTY_BEEP_MS` | `2000` | Length of the empty-reservoir beep |
| `SONAR_MAX_MM` | `1000` | Maximum valid ultrasonic distance |
| `STANDBY_TIMEOUT_MS` | `10000` | Time with nothing within 1 m before standby |
| `LCD_ON_BRIGHTNESS` | `255` | Backlight level when the screen is on |
| `BUZZER_PASSIVE` | `0` | `0` = active buzzer, `1` = passive buzzer (500 Hz) |

### Changed Files

| File | Change |
|---|---|
| `Buzzer.c/.h` | **New.** Non-blocking buzzer driver (add `Buzzer.c` to the build) |
| `Pins.h` | `BUZZER_*` on PD0 |
| `Config.h` | Parameters listed above |
| `Coffee_Machine.c` | New `EMPTY` state, 5 s / 1 g check, standby logic, buzzer calls, sonar tare guard |
| `LCD.c/.h` | `empty_item` field, red `EMPTY` label and border, `CoffeeUI_SetScreen()` |
| `Ultrasonic.c/.h` | Readings beyond 1 m return 0 |
| `Timebase.c` | Optional 500 Hz toggle for a passive buzzer |
| `main.c` | `buzzer_init()` at startup, right after the pumps are forced off |

### Updated Requirement Status

| ID | Status | Note |
|---|---|---|
| SRS-03 / HRS-05 | Removed | Temperature sensing is out of scope because of the pin budget |
| SRS-07 | Extended | An empty reservoir now stops the pumps and is reported on the LCD and buzzer |

### Remaining Verification

- Build with the AVR toolchain and flash to the prototype.
- Check the buzzer driver polarity and loudness, and confirm whether the buzzer is active or passive.
- Run each pump from an empty container and confirm that `EMPTY` triggers about 5 s after the pump starts. With a slow pump or a long tube that takes several seconds to prime, increase `EMPTY_CHECK_MS` to avoid false alarms.
- Place a cup in `TARE` and confirm `Remove cup + press` appears and the knob press is ignored. Lift it and confirm zeroing works.
- Confirm the ultrasonic sensor detects a person at about 1 m from where it is mounted, and that standby and wake-up behave as expected.
