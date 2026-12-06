# Final Project

**Team Number:** 5

**Team Name:** **MyBrew**

| Team Member Name | Email Address       |
|------------------|---------------------|
| Jiarui Chen         | chen50@engineering.upenn.edu           |
| Jiaqi Zhao          | zhaojiaq@engineering.upenn.edu           |
| Haoyuan tong         | thytong@engineering.upenn.edu           |

**GitHub Repository URL:** https://github.com/upenn-embedded/ese5190-s26-finalproject-t5

**GitHub Pages Website URL:** https://upenn-embedded.github.io/ese5190-s26-finalproject-t5/

## Final Project Proposal

### 1. Abstract
MyBrew is an automated coffee mixing system that allows users to prepare a customized drink through a rotary encoder. Coffee concentrate, milk, and water are stored in separate containers and delivered into the user’s cup by three small pumps. By rotating and pressing the encoder, the user can adjust and confirm the amount of each liquid. A load cell continuously measures the cup weight and stops each pump when the selected amount is reached, while a temperature sensor monitors the refrigerated fresh milk. The LCD displays the configured recipe, preparation progress, milk temperature, and abnormal conditions. Because the pumps dispense slowly, the user can leave the device running and complete other tasks until a buzzer provides a completion or fault notification.
### 2. Motivation
Many coffee enthusiasts enjoy adjusting the amounts of coffee, milk, and water to create a drink that matches their personal preferences. Our goal is to make this process more convenient, measurable, and repeatable while allowing the user to remain in control of the recipe. The rotary encoder provides a simple way to adjust and confirm the amount of each liquid, while the LCD displays the selected recipe and preparation status. Once preparation begins, the user can perform other tasks instead of waiting beside the relatively slow pumps.

The system combines manual recipe selection with automatic measurement and dispensing. The user places a cup on the load cell, uses the rotary encoder to configure the recipe, checks the milk storage temperature, and starts the preparation process. The load cell measures the change in cup weight while each liquid is dispensed, allowing the software to stop the corresponding pump when its target amount is reached. During this process, the LCD displays the real-time weight progress and system status. The system can also detect abnormal conditions, such as a missing cup, insufficient weight increase, or an unsafe milk temperature, and notify the user through the LCD and buzzer.

The project also studies how multiple sensors, actuators, and user-interface components can be integrated into a real-time embedded control system. The software must read the rotary encoder, load cell, and temperature sensor at regular intervals, control multiple pumps, update the LCD, and continuously check for abnormal conditions. These operations require timers, interrupts, digital communication, GPIO output, signal filtering, state-machine design, and task scheduling. Therefore, the project provides a practical way to apply the embedded-systems concepts covered in the course while creating a functional and convenient coffee mixing device.

### 3. System Block Diagram

![System Block Diagram](images/System%20Block%20Diagram%20V2.png)

### 4. Design Sketch

![Design Sketch](images/MyBrew_Design_Sketch_V2.jpg)

### 5. Software Requirements Specification (SRS)

**5.1 Definitions, Abbreviations**

- **Timer:** A hardware peripheral used to generate periodic events. In this project, timers schedule rotary encoder input processing, weight measurement, display updates, button debouncing, and pump-control tasks.

- **Interrupt and ISR:** An interrupt temporarily redirects the program to an Interrupt Service Routine (ISR) when an event occurs. In this project, interrupts respond to button presses and timer events.

- **Rotary Encoder:**  A user-input device that detects rotational movement and button presses. In this project, rotating the encoder adjusts the amount of each liquid, while pressing it confirms the selected amount and moves to the next step.

- **ADC:** An Analog-to-Digital Converter used to convert analog sensor signals into digital values. In this project, the ADC converts the load-cell signal into weight data that can be processed by the microcontroller.

- **PWM:** Pulse Width Modulation used to control the average power delivered to a pump. The PWM duty cycle determines how long the pump-control signal remains active during each PWM period.

- **Serial Communication:** A method of transferring data between the microcontroller and peripheral devices. This project uses I2C to communicate with the IMU and display, and UART to transmit debugging and validation data.

- **RTS and RMS:** A Real-Time System (RTS) must complete tasks within defined timing requirements. Rate Monotonic Scheduling (RMS) assigns higher priority to periodic tasks with shorter execution periods.

- **State Machine:** A software structure that divides system operation into defined states and controls transitions between them. The main states of this project are `INIT`, `TARE`, `READY`, `DISPENSING`, `COMPLETE`, and `ERROR`.

**5.2 Functionality**

| ID | Description |
|---|---|
| **SRS-01** | A hardware timer keeps the main software tasks running at regular intervals instead of using long blocking delays. A hardware timer keeps the main software tasks running at regular intervals instead of using long blocking delays. Rotary encoder transitions are captured through GPIO interrupts or processed every 5–10 ms, the load cell and temperature sensor are sampled about every 100 ms, and the display is refreshed about every 200 ms. The timing will be checked using UART timestamps during a 10-second test. |
| **SRS-02** | The rotary encoder uses two GPIO inputs to detect clockwise and counterclockwise rotation. Its push button is used to confirm the selected amount and move to the next recipe item. The GPIO interrupt handlers only record encoder or button events, while the main program processes these events. A software debounce prevents one physical action from producing multiple events. During validation, the encoder shall correctly detect at least 19 out of 20 steps in each direction and 10 out of 10 button presses. |
| **SRS-03** | The temperature sensor measures the storage temperature of the refrigerated fresh milk. The measured temperature is shown on the LCD before and during drink preparation. If the temperature is outside the configured acceptable range, the system displays a warning, activates the buzzer, and prevents milk dispensing until the condition is resolved. The sensor will be tested using several known temperatures within and outside the acceptable range. |
| **SRS-04** | The scale software reads the load cell through the HX711 ADC and converts the raw value into grams using a tare offset and calibration factor. Before a drink is prepared, the user can place an empty cup on the scale and reset its displayed weight to zero. While a pump is running, the change in total weight is added to the amount of the selected ingredient. The scale will be tested with several known weights and at least three different empty cups. |
| **SRS-05** | The pump-control code produces PWM or digital control signals for the coffee, milk, and water pumps. The confirmed recipe determines which pump operates and its target dispensing amount. Only one pump can operate at a time, and the load-cell measurement stops the pump when the target amount is reached. Each pump will be tested separately, and the output signals will be checked with a logic analyzer or oscilloscope. |
| **SRS-06** | The MCU reads the rotary encoder’s quadrature signals and push button through GPIO. Clockwise and counterclockwise rotation adjust the selected ingredient amount, while pressing the encoder confirms the selection. The MCU sends ingredient amounts, total weight, milk temperature, and system state to the LCD through SPI or I2C, depending on the final display. The screen displays the weight of each ingredient, the total weight, and the current state: `READY`, `DISPENSING`, or `COMPLETE`. UART sends sensor readings, pump commands, errors, and state transitions to a computer for debugging and validation. |
| **SRS-07** | Weight monitoring and pump safety run as the highest-priority real-time tasks. If the drink reaches the selected target weight, the cup is removed, or the scale stops returning valid data, the program immediately turns off all pumps and enters a safe state. The display and UART tasks run at lower priority because a short delay in these tasks does not affect safety. We will complete at least 10 water-dispensing tests and measure the time between detecting a stop condition and disabling the pumps. |
| **SRS-08** | A state machine organizes the user flow into `INIT`, `TARE`, `READY`, `DISPENSING`, `COMPLETE`, and `ERROR`. The pumps remain off during initialization, taring, completion, and error handling. Three LEDs next to the liquid containers indicate ingredient selection. The selected ingredient LED blinks while its amount is being adjusted and remains on after the user confirms the amount using the rotary encoder push button. Only one ingredient LED can be active at a time. Validation confirms that the screen and LEDs match the current software state. UART messages will be used to record the state sequence during normal operation and several simulated error conditions. |

### 6. Hardware Requirements Specification (HRS)

**6.1 Definitions, Abbreviations**

| Term | Definition |
|---|---|
| MCU | Microcontroller Unit; the main processing unit responsible for controlling the system. |
| GPIO | General-Purpose Input/Output; digital pins used to interface with peripheral devices. |
| PWM | Pulse Width Modulation; a technique used to control the operation and speed of motors. |
| ADC | Analog-to-Digital Converter; converts analog sensor signals into digital values. |
| SPI | Serial Peripheral Interface; a communication protocol used to communicate with peripheral devices. |
| NTC | Negative Temperature Coefficient; a thermistor whose resistance decreases as temperature increases. |
| Buck Converter | A DC-to-DC switching regulator that steps down a higher input voltage to a lower regulated output voltage. |
| MOSFET | Metal-Oxide-Semiconductor Field-Effect Transistor; an electronic switch used to control power delivery to a load. |

**6.2 Functionality**

| ID | Description |
|---|---|
| HRS-01 | **Power Management:** The system shall operate from a 12V DC power source and provide a regulated 5V supply for low-voltage electronics. The 5V output shall remain within ±5% of its nominal voltage under a continuous load of at least 500mA. |
| HRS-02 | **Pump Control:** The system shall incorporate three independently controlled liquid pumps operating at 12V DC. Each pump shall be controlled through a dedicated MOSFET driver capable of receiving PWM signals from the MCU. |
| HRS-03 | **Liquid Dispensing:** Each liquid pump shall be capable of dispensing at least 50mL of water within 60 seconds under normal operating conditions. |
| HRS-04 | **Weight Measurement:** The system shall incorporate a weight sensing mechanism capable of measuring the combined weight of a beverage container and its contents over a range of at least 0–500g, with an accuracy of ±5g after calibration. |
| HRS-05 | **Temperature Measurement:** The system shall incorporate an analog temperature sensor capable of measuring liquid temperature over a range of 10°C to 40°C, with an accuracy of ±2°C compared to a reference thermometer. |
| HRS-06 | **User Input:** The system shall incorporate a mechanical rotary encoder connected to the MCU through GPIO pins for navigating beverage options. The encoder shall provide two quadrature signals to detect clockwise and counterclockwise rotation. A push-button input shall be used to confirm selections. The input system shall correctly detect at least 19 out of 20 rotational steps in each direction and 10 out of 10 button presses during validation testing. |
| HRS-07 | **Visual Display:** The system shall incorporate a display with a resolution of at least 128 × 160 pixels and support serial communication with the MCU. The display shall be capable of presenting beverage selections, weight measurements, temperature readings, and dispensing status. |
| HRS-08 | **Audible Feedback:** The system shall provide an audible notification mechanism to indicate dispensing completion or system errors. The notification shall be audible from a distance of at least 0.5m in a quiet indoor environment. |

### 7. Bill of Materials (BOM)

https://docs.google.com/spreadsheets/d/1lhF5WqnsaCRN9_BqGA2ylGXNG87b9n7tQWvP0z98424/edit?usp=sharing



### 8. Final Demo Goals

MyBrew will be demonstrated on a table with three liquid containers for water, coffee concentrate, and milk. The user will first place an empty cup on the weighing platform, and the system will detect its presence.

The user can rotate and press the rotary encoder to set and confirm the amount of each liquid. The LCD will display the selected recipe and the milk temperature measured by the temperature sensor. After confirming the settings, the user can start the preparation.

The three pumps will dispense the liquids according to the selected recipe. Since the pumps operate at a relatively low speed, the user can do other tasks nearby without manually controlling the dispensing process. During preparation, the LCD will show the current weight and progress. If the cup is removed, the weight limit is reached, or an error is detected, the system will stop dispensing and display a warning. The buzzer will notify the user when the drink is ready or when an error occurs.

The demonstration will be conducted indoors with a stable table and a power supply. The liquid containers will be filled, the milk will be kept cold, and the weighing platform will be calibrated in advance.

### 9. Sprint Planning

| Milestone | Functionality Achieved | Distribution of Work |
|---|---|---|
| Sprint #1 | Select the main components and test them separately, including the rotary encoder, load cell, temperature sensor, pumps, LCD, and buzzer. | **Member 1:** Set up the basic firmware and test the rotary encoder. **Member 2:** Select components and test the sensors and pump drivers. **Member 3:** Design the device structure and test the LCD and buzzer. |
| Sprint #2 | Connect the components to the MCU and implement recipe settings, pump control, weight measurement, temperature monitoring, and LCD display. | **Member 1:** Develop the main control program and integrate the firmware modules. **Member 2:** Work on pump control and sensor calibration. **Member 3:** Build the prototype, program the display functions, and help with debugging. |
| MVP Demo | Demonstrate basic liquid dispensing, cup detection, and weight measurement. The rotary encoder should allow basic user input, while the LCD displays the cup status and measured weight. The temperature sensor and buzzer should also work properly. | **Member 1:** Test the main program and rotary encoder. **Member 2:** Verify sensor readings and pump operation. **Member 3:** Assemble the basic device and test the user interface. |
| Final Demo | Complete the automatic mixing system for water, coffee, and milk. Users can set a recipe using the rotary encoder and start preparation. The LCD will display the recipe, milk temperature, and dispensing progress. The system will stop dispensing when the target weight is reached or an error occurs, and the buzzer will notify the user. | **Member 1:** Complete the firmware and control functions. **Member 2:** Finish hardware testing and calibration. **Member 3:** Complete the enclosure and device assembly. All members will participate in system integration, debugging, and final testing. |


## Sprint Review #1

### Last week's progress
We completed the BOM and ordered the required components from DigiKey. We also assigned responsibilities to each team member for software architecture, hardware design, assembly, and testing. On the software side, we designed the overall system workflow and modular software architecture. We implemented the basic HX711 load-cell driver, rotary encoder input module, and test code. We also completed the initial ST7735 LCD interface, which displays the selected water, coffee, and milk amounts, total weight, milk temperature, brewing progress, and current system status.

### Current state of project


#### Block Diagram
![Block Diagram](images/MyBrew_Workflow_v2.png)

#### Source and Header files and structures
```text
Firmware/
├── Lib/
│   ├── ST7735.c
│   ├── ST7735.h
│   ├── LCD_GFX.c
│   ├── LCD_GFX.h
│   └── ASCII_LUT.h
│
├── Source Files/
│   ├── Coffee_Machine.c
│   ├── HX711.c
│   ├── Rotary_Encoder.c
│   ├── LCD.c
│   ├── Joystick.c
│   ├── Pump.c
│   ├── Temperature.c
│   └── Feedback.c
│
├── Header Files/
│   ├── Coffee_Machine.h
│   ├── HX711.h
│   ├── Rotary_Encoder.h
│   ├── LCD.h
│   ├── Joystick.h
│   ├── Pump.h
│   ├── Temperature.h
│   ├── Feedback.h
│   └── Config.h
│
├── Test Files/
│   ├── test_HX711.c
│   ├── test_Rotary_Encoder.c
│   ├── test_LCD.c
│   ├── test_Pump.c
│   └── test_Temperature.c
│
└── main.c
```

#### Separate device

2.2.1. Load cell + HX711

[Datasheet of HX711](https://community.infineon.com/gfawx74859/attachments/gfawx74859/CodeExamples/546/7/HX711_v0_0_B.pdf)

![Load cell + HX711 connection diagram](images/hx711.png)

**Connection:** DT → GPIO, SCK → GPIO, VCC → 5V

**How to read data:** First set SCK to LOW to activate HX711. When data is ready, HX711 pulls DT to LOW. Then MCU sends a 24 cycle clock signal to SCK to read the 24-bit data, with 3 more bits of data setting the gain for the next conversion.

![HX711 serial timing diagram](images/hx711_timing.png)

**Code implementation:** use non-blocking polling. When DT is low, start ADC reading.

Example code in Main loop:

```c
HX711\_init();
while (1){
    // Check whether HX711 data is ready
    if (!(HX711\_DT\_PIN \& (1 << HX711\_DT\_BIT)))
        HX711\_read(\&HX711\_Value);
}
```

2.2.2. LCD Screen (ST7735 Used in LAB 4)

The user sets the recipe of each liquid using a rotary encoder. Press the center button of the rotary encoder to agree with the amount of each liquid. The system will switch between each liquid recipe from left to right, rotationally.

When finishing all settings, press SW to start the Brew. The progress bar will fill with color from left to right gradually, indicating the brew process.

When finished brewing, the pattern “Brew” is replaced by “Take your coffee”, and the system will initialize when the load cell detects an obvious weight change.

**Sample display pattern:**

![LCD interface sketch](images/lcd_scketch.png)

![ST7735 LCD photo while brewing](images/lcd_Demo1.jpg)

![ST7735 LCD photo after brewing](images/lcd_Demo2.jpg)

2.2.3. Rotary Encoder

![Rotary encoder pinout diagram](images/rotary_encoder_pin.png)

CLK, DT, SW are connected to GPIO pins of MCU. At the falling edge of CLK, if DT is HIGH, it’s rotating clockwise; if DT is LOW, it’s rotating counterclockwise.

The result of the rotary encoder is detected by rotary\_encoder.c file by calling:

```c
event = rotary\_encoder\_poll();
```

where events can be “NONE, CW, CCW, PRESS”. In the “main” function, continuously call “event = rotary\_encoder\_poll()” and process the result according to our system logic until a break signal is detected such as a “Brew” button.

Test was conducted by blinking LEDS according to different event:

![Rotary encoder LED test setup photo](images/rotary_encoder_test.jpg)


#### Software

##### `main.c`

The entry point of the firmware. It initializes all hardware modules and repeatedly calls `CoffeeMachine_Update()` to run the coffee machine workflow.

```c
int main(void)
{
    HX711_Init();
    RotaryEncoder_Init();
    LCD_Init();
    Pump_Init();
    Temperature_Init();
    Feedback_Init();
    CoffeeMachine_Init();

    while (1)
    {
        CoffeeMachine_Update();
    }

    return 0;
}
```

##### `Coffee_Machine.c`

Contains the main workflow and system state machine. It controls the sequence from cup detection and recipe selection to validation, dispensing, and completion. It also handles state transitions and stops the process if an unsafe condition occurs.

##### `HX711.c`

Reads raw data from the HX711 load-cell amplifier and converts it into weight values. It also performs calibration, filtering, weight-stability detection, tare operations, and cup-presence detection.

##### `Rotary_Encoder.c`

Reads the rotary encoder rotation and push button. It determines the rotation direction, performs button debouncing, and converts user actions into recipe adjustment, menu navigation, and confirmation events.

##### `LCD.c`

Controls the information shown on the LCD using functions provided by the ST7735 and LCD graphics libraries. It displays ingredient amounts, milk temperature, total weight, dispensing progress, system status, and error messages.

##### `Pump.c`

Controls the coffee, milk, and water pumps. It starts and stops each pump according to commands from `Coffee_Machine.c`, ensures that only the required pump is running, and supports the emergency shutdown of all pumps.

##### `Temperature.c`

Reads the milk temperature sensor through the ADC, converts the raw value into degrees Celsius, and filters unstable readings. It determines whether the milk temperature is within the permitted range before dispensing begins.

##### `Feedback.c`

Controls user-feedback devices such as LEDs and the buzzer. It provides different light and sound patterns for system startup, user confirmation, dispensing progress, completion, warnings, and errors.


#### Dimensioned Layout and Enclosure Plan

- Mechanical architecture: Developed the overall enclosure framework and established the proposed positions of the bottles, pumps, electronics, user interface, dispensing nozzle, and cup. Created assembly and dimensioned layout drawings to guide component placement and fabrication.

- Materials and fabrication: Defined a preliminary enclosure size and selected a wooden base with hard cardboard for the structural panels. The current plan is to assemble the cardboard enclosure using a hot-glue gun. Mounting holes and component-specific clearances will be finalized after measuring the actual hardware.

- Load-cell integration: Designed a cup-support arrangement that places the cup above the load cell while allowing the sensor to respond to its weight. Perfboard and FR4 fiberglass sheet are candidate materials for the weighing platform; their fit and measurement performance will be tested when the load cell arrives.

- Internal routing: Planned three independent fluid paths from the bottles through their respective pumps to the manifold and dispensing nozzle. Also mapped the power-supply and signal-wire routes, with space for maintenance and separate routing for 12 V pump power and low-voltage control signals.

![Dimensioned Layout](images/DimensionedLayout.jpg)
![Enclosure Plan](images/EnclosurePlan.jpg)

### Next week's plan

- Wait for the motor drivers, water pumps and water tubes. Try to begin combining all the parts together.

- Build the enclosure: Cut the cardboard panels and assemble them with the wooden base to complete the physical structure. Check component fit, access, and tubing clearance during assembly.

- Develop the weighing platform: Finalize the cup platform, mount the load cell, and complete its initial setup. Tare and calibrate the sensor so its output corresponds to a known weight, then test the assembled platform.

- Implement code by module: Develop and test the pump control, user interface, temperature sensing, and weight measurement functions separately.

- Integrate and debug: Review the complete hardware and software architecture for missing connections or design conflicts. Combine the modules, test the full dispensing workflow, and debug issues found during integration.


## Sprint Review #2

### Last week's progress
Last week, we completed the system workflow diagram and defined a modular firmware structure containing separate library, source, header, and test files. We assigned clear responsibilities to the main control program, coffee-machine state machine, HX711 weight measurement, rotary encoder and joystick input, LCD interface, pump control, temperature sensing, and feedback modules.

We implemented and documented the basic HX711 communication process, including its GPIO connections, data-ready detection, 24-bit data reading, and gain-selection clock pulses. We also tested the rotary encoder and verified its rotation and push-button events using LEDs. For the user interface, we connected and tested the ST7735 LCD, created a recipe display for water, coffee, and milk amounts, and added total weight, milk temperature, brewing status, and progress information. The joystick was integrated for navigating between screen items, while the rotary encoder was used to adjust and confirm ingredient values. Color-coded borders indicate the selected, editing, and confirmed states.

On the mechanical side, we developed the enclosure layout and determined the proposed positions of the liquid containers, pumps, electronics, LCD, dispensing nozzle, and cup. We selected a wooden base and cardboard panels for the initial prototype, designed a cup platform for the load cell, and planned three independent liquid paths and separate routing for pump power and low-voltage control signals.

### Current state of project

#### Software

##### `main.c`

The entry point of the firmware. It initializes all hardware modules and repeatedly calls `CoffeeMachine_Update()` to run the coffee machine workflow.

```c
int main(void)
{
    HX711_Init();
    RotaryEncoder_Init();
    Joystick_init();
    LCD_Init();
    Pump_Init();
    Temperature_Init();
    Feedback_Init();
    CoffeeMachine_Init();

    while (1)
    {
        CoffeeMachine_Update();
    }

    return 0;
}
```
##### Coffee_Machine.c
Contains the main workflow and system state machine. It controls the sequence from cup detection and recipe selection to validation, dispensing, and completion. It also handles state transitions and stops the process if an unsafe condition occurs.
##### LCD.c
Controls the information shown on the LCD using the functions provided by the ST7735 and LCD graphics libraries. It displays ingredient amounts, milk temperature, total weight, dispensing progress, system status, and error messages.
##### Joystick.c
Reads the joystick’s horizontal and vertical analog signals through the ADC and converts them into UP, DOWN, LEFT, RIGHT, or NONE events. It uses threshold and center-reset logic to prevent repeated movements while the joystick is held in one direction.

The current coffee machine prototype provides an interactive recipe-selection interface. The joystick allows the user to navigate between water, coffee, milk, and the Brew option. A blue border indicates the currently selected item, a yellow border indicates that an ingredient amount is being edited, and a green border indicates that the value has been confirmed. The LCD also displays the ingredient amounts, total weight, milk temperature, and brewing progress. After confirming the recipe, the user can select Brew to begin preparation.

##### LCD User Interface Test

The LCD displays the selected recipe, ingredient amounts, total weight, milk temperature, and brewing progress. The joystick is used to navigate between Water, Coffee, Milk, and Brew.

- Blue border: currently selected
- Yellow border: currently being edited
- Green border: confirmed

![LCD recipe interface](images/LCD_01.png)
![LCD recipe interface](images/LCD_02.png)
![LCD recipe interface](images/LCD_03.png)

#### Hardware

USB C PD Sink

![USB C PD Sink](images/12V_input.png)
![USB C PD Sink](images/12V_scope.jpg)

12V to 5V Buck

![12V to 5V Buck](images/5V_buck.png)
![12V to 5V Buck](images/5V_scope.jpg)

Analog Temperature Sensor 9700-E

![Temperature Sensor](images/Temp_sensor.png)
![Temperature Sensor](images/Temp_curve.png)

**MCP9700 Temperature Sensor Calibration**

Based on the MCP9700 datasheet, the output voltage increases linearly with temperature at approximately 10 mV/°C. In the temperature range of 0°C to 25°C, the output voltage increases from 0.50 V to 0.75 V.

Using these two points, the linear relationship is:

$$
V_{out} = 0.01T + 0.5
$$

Rearranging the equation, the temperature can be calculated from the measured voltage:

$$
T = 100V_{out} - 50
$$

where:
- T is the temperature in °C.
- Vout is the sensor output voltage in V.

This equation is used to convert the voltage measured by the ADC into an estimated ambient temperature.


#### Mechanical Structure and Assembly

**1. Enclosure Fabrication and Structural Support**

We used corrugated cardboard to fabricate the main enclosure, internal partitions, and supporting structures. The panels were measured and cut to accommodate the pumps, electronic components, and tubing while maintaining structural stability.

**2. Internal Wiring and Component Securing**

We organized the internal wiring based on the positions of the MCU, breadboard, and motor drivers. Hot glue was applied to secure the wires inside the enclosure, reducing movement and preventing interference with other components.

**3. Load Cell Mounting and Reinforced Weighing Platform**

We designed a mounting structure for the strain-gauge load cell using reinforced cardboard supports at different heights on both ends. Multiple cardboard layers were laminated with alternating corrugation directions to improve rigidity. One end was fixed to an elevated base, while the cup side used a smaller spacer and a larger reinforced cardboard panel extending toward the fixed end to form the weighing platform.

![structure](images/structure_wiring.jpg)
![structure](images/structure_pump.jpg)
![structure](images/structure_LoadCell.jpg)
![structure](images/structure_user.jpg)

### Next week's plan

**1. Pump Testing and Optimization**

Continue testing and adjusting the pumps to achieve stable liquid flow and more accurate dispensing. Check the tubing connections and improve the consistency of the dispensed amount.

**2. Load Cell Calibration**

Calibrate the load cell using known weights to improve measurement accuracy and stability. Test its ability to provide reliable real-time weight feedback during dispensing.

**3. Firmware Integration and Debugging**

Integrate the existing firmware modules and perform system-level debugging. Focus on communication between modules, weight-based automatic pump control, and safety stop functions.

**4. Mechanical Assembly and Enclosure**

Continue building and reinforcing the cardboard enclosure, securing components, and organizing internal wiring and tubing. After completing the major module tests, finish the initial assembly of the coffee machine.


## MVP Demo

MyBrew is now a working integrated prototype with its main MVP features complete. The enclosure, power supply, three pumps, load cell, LCD, joystick, rotary encoder, and ultrasonic sensor are assembled together. The firmware runs the full workflow, including scale tare, cup detection, recipe setup, weight-based dispensing, and safety shutdown. Temperature sensing, empty-reservoir detection, and screen standby are still to be added (see [Remaining Work](#remaining-work)).

### System Block diagram

![System Block diagram](images/System_Block_Diagram_MVP.png)

### Firmware Implementation

#### Application Logic

**Super-loop**

`main.c` forces the pumps OFF, initializes the drivers, enables interrupts, and then calls `CoffeeMachine_Update()` forever. Each pass:

1. Polls the rotary encoder, joystick, and HX711 (plus the ultrasonic sensor every 100 ms)
2. Fails safe if the scale has sent no new sample for 1 s (skipped in `ERROR` and in `TARE`, which has its own check)
3. Runs one step of the state machine
4. Refreshes the LCD every 100 ms

The loop has no long delays. All timing compares `millis()` timestamps with rollover-safe unsigned subtraction.

**State Machine**

| State | Behavior | Transition |
|---|---|---|
| `TARE` | User confirms an empty scale; averages 8 samples as the zero point | Stable → `WAIT_CUP`; unstable → retry |
| `WAIT_CUP` | Detects ≥ 2 g on 3 consecutive samples (2 if the sonar also sees a cup) | Cup found → `CONFIGURE` |
| `CONFIGURE` | Joystick selects an item; knob changes it by 1 g (recipe total ≤ 100 g) | Press on **Brew** with a non-empty recipe → `BASELINE`; cup removed → `WAIT_CUP` |
| `BASELINE` | Waits 300 ms, then averages 8 samples as the cup weight | Done → `BREWING` |
| `BREWING` | Dispenses water → coffee → milk | All targets met → `READY` |
| `READY` | Shows completion | Cup removed → `TARE` |
| `ERROR` | Pumps OFF; shows the reason | Press → `TARE` |

State changes are logged over UART.

**Closed-Loop Dispensing**

Only one pump runs at a time, and ingredients set to 0 g are skipped. Each ingredient is measured from its own starting weight, so earlier overshoot does not reduce the next target.

```c
pump_raw = raw;                          // baseline for this ingredient
pump_set_mask(1U << pump_index);         // start exactly one pump

// later, on each new scale sample:
if (positive_grams_from(pump_raw) >= target_for(pump_index)) {
    pump_set_mask(PUMP_NONE);            // stop, settle 500 ms, then next pump
}
```

**Safety**

Every fault goes through `fail()`, whose **first action is turning all pumps OFF**.

| Fault | Condition |
|---|---|
| Scale lost | No HX711 sample for 1 s |
| Cup removed | 2 consecutive samples below 2 g (`BASELINE`, `BREWING`) |
| Pump timeout | One pump runs for 100 s without reaching its target |
| User cancel | Knob pressed (`BASELINE`, `BREWING`) |
| Unstable startup | Tare or cup baseline not completed within 5 s |

Thresholds are defined in `Config.h`, and pin assignments in `Pins.h`.

**Critical Drivers**

| Driver | Peripheral | Role |
|---|---|---|
| `HX711.c` | GPIO (bit-bang) | Load-cell readings |
| `Pump.c` | GPIO | Three pump outputs |
| `Timebase.c` | Timer2 | 1 ms system tick |
| `Rotary_Encoder.c` | GPIO | Rotation and button events |
| `Joystick.c` | ADC | Direction events |
| `Ultrasonic.c` | Timer1 | Cup distance |
| `uart.c` | USART0 | Debug log |
| `LCD.c`, `ST7735.c`, `LCD_GFX.c` | SPI0, Timer0 | User interface |

**HX711 Load Cell**

- Non-blocking: `HX711_read()` returns `false` immediately unless DT is LOW (data ready).
- Clocks in 24 bits plus 1 extra pulse (channel A, gain 128), then sign-extends to `int32_t`.
- Disables interrupts during the transfer, because SCK held HIGH for over 60 µs powers the chip down.

**Pump Control**

- Clears the output latches *before* setting the pins as outputs, so initialization never drives a pump HIGH.
- `pump_set_mask()` updates all three pins in one port write and preserves the other pins.

**Timebase**

- Timer2 in CTC mode (prescaler 64, `OCR2A = 249`) interrupts every 1 ms.
- `millis()` reads the 32-bit counter inside an atomic block.

**Rotary Encoder**

- A state table indexed by `(previous_AB << 2) | current_AB` decodes direction.
- Reports one step per 4 valid transitions (one detent); an invalid jump resets the count.
- The push button has a 25 ms software debounce.

**Joystick**

- ADC at 125 kHz; discards the first conversion after each channel switch.
- Calibrates the center from 32 samples at boot.
- Emits **one event per gesture** when the stick returns to center. Separate trigger (100) and release (60) thresholds prevent chatter.

**Ultrasonic Sensor**

- Sends a 10 µs trigger and times the echo with Timer1 (0.5 µs resolution).
- Each wait has a 6 ms timeout; an invalid echo is treated as "unknown", not "no cup".
- Uses 30/40 mm hysteresis with 3-sample confirmation. It only assists detection and never controls a pump.

**UART Logger**

- Transmit-only, 9600 baud, driven by the data-register-empty interrupt.
- Drops a message if the previous one is still sending, so logging never blocks the control loop.

**LCD and UI**

- `ST7735.c` and `LCD_GFX.c` are adapted from the course LCD library: hardware SPI at 8 MHz, font table stored in flash (`PROGMEM`), and Timer0 PWM for the backlight.
- `LCD.c` redraws only the fields that changed, including only the changed part of the progress bar, to avoid flicker.


### MVP Demonstration

![MyBrew MVP Prototype, front view](images/MVP01.jpg)

![MyBrew MVP Prototype, side view](images/MVP03.jpg)

![MyBrew MVP Prototype, back view](images/MVP04.jpg)

![MyBrew MVP Prototype, inner view](images/MVP05.jpg)

https://drive.google.com/file/d/1JulB1HW5NU4jTy3iSpVLSv-WCfqOUu3s/view?usp=sharing

Our video demonstrates one complete brewing cycle. The system begins with an empty-scale prompt, detects the cup, allows the user to configure a recipe, and starts the pump. The LCD shows the poured weight and progress in real time. When the measured increase reaches the set amount, the pump stops and the display reaches 100%. Removing the cup returns the machine to its initial state.

### SRS and HRS Progress

The main workflow (tare → cup detection → recipe setup → weight-based dispensing → completion) is implemented. Formal validation is still pending.

#### Software Requirements

| ID | Status | Current Implementation |
|---|---|---|
| SRS-01 | Implemented | Timer2 provides a 1 ms tick. The main loop polls inputs without long delays, reads the HX711 when data is ready, and runs the ultrasonic scan and LCD refresh every 100 ms. |
| SRS-02 | Implemented | Quadrature decoding with a 25 ms button debounce, polled in the main loop instead of using GPIO interrupts. A joystick selects the recipe item. |
| SRS-04 | Implemented | HX711 readings are converted to grams using an 8-sample tare and a calibration factor. Baselines exclude the cup weight and measure each ingredient separately. |
| SRS-05 | Implemented | On/off GPIO outputs run the water, coffee, and milk pumps one at a time and stop each at its target weight. |
| SRS-06 | Implemented | The SPI LCD shows ingredient amounts, recipe total, poured weight, progress, and status. UART logs state transitions. |
| SRS-07 | Implemented | Cup removal, lost scale data, pump timeout, or user cancel turns off all pumps and enters `ERROR`. |
| SRS-08 | Implemented | The state machine covers `TARE`, `WAIT_CUP`, `CONFIGURE`, `BASELINE`, `BREWING`, `READY`, and `ERROR`; pumps run only in `BREWING`. The LCD highlights the selected ingredient. |

#### Hardware Requirements

| ID | Status | Current Implementation |
|---|---|---|
| HRS-01 | Implemented | A USB-C PD sink supplies 12 V (measured 12.20 V), and a buck converter powers the low-voltage electronics (measured 5.45 V). |
| HRS-02 | Implemented | Three 12 V pumps are switched independently through their own driver circuits using on/off control. |
| HRS-04 | Implemented | A load cell under the cup platform, read through an HX711, provides weight feedback. |
| HRS-06 | Implemented | The rotary encoder and its push button connect to MCU GPIO pins for adjustment and confirmation. |
| HRS-07 | Implemented | A 160×128 ST7735 SPI display shows recipe selection, weights, and dispensing status. |

An ultrasonic sensor (to assist cup detection) and a joystick (for menu navigation) were also added beyond the original requirements.

### Remaining Work

Because the MCU has few free pins left, we chose to wire the pump indicator LEDs, originally planned to be controlled by MCU pins, directly to the motor driver circuits.

- **Temperature sensor (SRS-03, HRS-05):** Still to be added, which requires adjusting the current pin assignment.
- **Empty reservoir detection:** Due to the limited pin count, the liquid containers have no weight or liquid level sensors, so a reservoir may run out during use. We still need to detect when a pump runs continuously for a set time without a noticeable change in the scale reading, and report on the LCD that the current liquid is used up.
- **Screen standby:** Use the ultrasonic sensor to detect whether someone is in front of the machine. If the machine has been waiting in `TARE` for a set time and the measured distance is greater than a threshold (for example, 1 m), put the screen into standby. Turn the screen back on once an object is detected within that distance.


## Final Report

Website:https://upenn-embedded.github.io/ese5190-s26-finalproject-t5/

### 1. Video

https://drive.google.com/file/d/1kfACWgdjMJMzzlLrFzGS94DRbrTBP6u2/view?usp=drive_link

### 2. Images
![MyBrew MVP Prototype, front view](images/MVP01.jpg)

![MyBrew MVP Prototype, side view](images/MVP03.jpg)

![MyBrew MVP Prototype, back view](images/MVP04.jpg)

![MyBrew MVP Prototype, inner view](images/MVP05.jpg)
### 3. Results

#### Changes from the Original Specification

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

#### Software Requirements Specification (SRS)

#### Definitions

| Term | Meaning in this firmware |
|---|---|
| Super-loop | `main()` calls `CoffeeMachine_Update()` forever. Each call does one pass and returns; nothing waits in a loop for a condition. |
| `millis()` | Milliseconds since power-up, counted by the Timer2 interrupt. All timeouts compare against it. |
| Tare | Averaging 8 empty-scale readings into the zero point `zero_raw`. |
| Baseline | Averaging 8 readings with the empty cup on the scale (`cup_raw`); progress is measured from it. |
| Settling | The 500 ms wait after a pump stops, so the tube finishes dripping before the next pump starts. |
| `sonar_near` | The ultrasonic sensor sees a cup on the platform (3 readings ≤ 50 mm). |
| Presence | Any ultrasonic echo within 1 m; used only for screen standby. |

#### Functionality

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

#### State Transitions (SRS-08)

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

#### Hardware Requirements Specification (HRS)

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



### 4. Conclusion

MyBrew brought the scale, pumps, LCD, and physical controls together into a working beverage dispenser. The prototype complete a water-dispensing cycle: the user set a tailored recipe, the LCD showed the weight as the cup filled, and the pump stopped automatically. Running one pump at a time and recording a fresh weight baseline for each ingredient let us use a single scale for the entire recipe. This project taught us how to turn a sensor reading into a control decision and how to make that decision visible to the user.

Integration exposed problems we had not anticipated. An ultrasonic sensor could miss an echo even with a cup in place, so we made consecutive load-cell readings the primary check for cup presence. We also traced progress-bar flicker to the LCD clearing and redrawing the whole bar on each update. Redrawing only the part that changed addressed that issue. As we ran out of available pins, we dropped the planned milk-temperature sensor and added a check for whether the cup gains weight during dispensing. That experience taught us to budget pins and timers early and to test components together while the machine is running.

If we repeated the project, we would define the test procedure earlier and record measurements as each feature was integrated. A possible next step is to add an ESP32 as a Wi-Fi interface so users can adjust the amounts of water, coffee, and milk from a phone. The ATmega328PB would still validate the recipe, check that a cup is present, and control the pumps. Wireless control would be an optional extension, depending on the available pins and communication interface.

