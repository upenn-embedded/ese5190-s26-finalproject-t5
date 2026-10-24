# Final Project

**Team Number:** 5

**Team Name:** **MyBrew**

| Team Member Name | Email Address       |
|------------------|---------------------|
| Jiarui Chen         | chen50@engineering.upenn.edu           |
| Jiaqi Zhao          | zhaojiaq@engineering.upenn.edu           |
| Haoyuan tong         | thytong@engineering.upenn.edu           |

**GitHub Repository URL:** https://github.com/upenn-embedded/ese5190-s26-finalproject-t5

<!-- **GitHub Pages Website URL:** [for final submission]* -->

## Final Project Proposal

### 1. Abstract
MyBrew is an automated coffee mixing system that allows users to prepare a customized drink through a rotary encoder. Coffee concentrate, milk, and water are stored in separate containers and delivered into the user’s cup by three small pumps. By rotating and pressing the encoder, the user can adjust and confirm the amount of each liquid. A load cell continuously measures the cup weight and stops each pump when the selected amount is reached, while a temperature sensor monitors the refrigerated fresh milk. The LCD displays the configured recipe, preparation progress, milk temperature, and abnormal conditions. Because the pumps dispense slowly, the user can leave the device running and complete other tasks until a buzzer provides a completion or fault notification.
### 2. Motivation
Many coffee enthusiasts enjoy adjusting the amounts of coffee, milk, and water to create a drink that matches their personal preferences. Our goal is to make this process more convenient, measurable, and repeatable while allowing the user to remain in control of the recipe. The rotary encoder provides a simple way to adjust and confirm the amount of each liquid, while the LCD displays the selected recipe and preparation status. Once preparation begins, the user can perform other tasks instead of waiting beside the relatively slow pumps.

The system combines manual recipe selection with automatic measurement and dispensing. The user places a cup on the load cell, uses the rotary encoder to configure the recipe, checks the milk storage temperature, and starts the preparation process. The load cell measures the change in cup weight while each liquid is dispensed, allowing the software to stop the corresponding pump when its target amount is reached. During this process, the LCD displays the real-time weight progress and system status. The system can also detect abnormal conditions, such as a missing cup, insufficient weight increase, or an unsafe milk temperature, and notify the user through the LCD and buzzer.

The project also studies how multiple sensors, actuators, and user-interface components can be integrated into a real-time embedded control system. The software must read the rotary encoder, load cell, and temperature sensor at regular intervals, control multiple pumps, update the LCD, and continuously check for abnormal conditions. These operations require timers, interrupts, digital communication, GPIO output, signal filtering, state-machine design, and task scheduling. Therefore, the project provides a practical way to apply the embedded-systems concepts covered in the course while creating a functional and convenient coffee mixing device.

### 3. System Block Diagram

![System Block Diagram](images/System%20Block%20Diagram%20V2.jpg)

### 4. Design Sketch

![Design Sketch](images/MyBrew_Design_Sketch_V2.jpg)

### 5. Software Requirements Specification (SRS)

**5.1 Definitions, Abbreviations**

- **Timer:** A hardware peripheral used to generate periodic events. In this project, timers schedule IMU sampling, weight measurement, display updates, button debouncing, and pump-control tasks.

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
| **SRS-01** | A hardware timer keeps the main software tasks running at regular intervals instead of using long blocking delays. The program reads the IMU and load cell about every 100 ms and refreshes the display about every 200 ms. The timing will be checked using UART timestamps during a 10-second test. |
| **SRS-02** | The button on the handheld controller uses a GPIO interrupt to switch between coffee, milk, and sugar solution. The ISR only records that a button event occurred, and the main program handles the ingredient change. A 50 ms software debounce prevents one press from creating several events. During validation, the button will be pressed 20 times, and each press should move the selection forward exactly once. |
| **SRS-03** | The temperature sensor measures the storage temperature of the refrigerated fresh milk. The measured temperature is shown on the LCD before and during drink preparation. If the temperature is outside the configured acceptable range, the system displays a warning, activates the buzzer, and prevents milk dispensing until the condition is resolved. The sensor will be tested using several known temperatures within and outside the acceptable range. |
| **SRS-04** | The scale software reads the load cell through the HX711 ADC and converts the raw value into grams using a tare offset and calibration factor. Before a drink is prepared, the user can place an empty cup on the scale and reset its displayed weight to zero. While a pump is running, the change in total weight is added to the amount of the selected ingredient. The scale will be tested with several known weights and at least three different empty cups. |
| **SRS-05** | The pump-control code produces PWM or digital control signals for the coffee, milk, and water pumps. The confirmed recipe determines which pump operates and its target dispensing amount. Only one pump can operate at a time, and the load-cell measurement stops the pump when the target amount is reached. Each pump will be tested separately, and the output signals will be checked with a logic analyzer or oscilloscope. |
| **SRS-06** | The MCU reads motion data from the IMU through I2C. It sends the weight of each ingredient, the total weight, and the current system state to the OLED/LCD screen through I2C or SPI, depending on the final screen. The screen displays the weight of each ingredient, the total weight, and the current state: `READY`, `DISPENSING`, or `COMPLETE`. UART sends sensor readings, pump commands, errors, and state transitions to a computer for debugging and validation. |
| **SRS-07** | Weight monitoring and pump safety run as the highest-priority real-time tasks. If the drink reaches the selected target weight, the cup is removed, or the scale stops returning valid data, the program immediately turns off all pumps and enters a safe state. The display and UART tasks run at lower priority because a short delay in these tasks does not affect safety. We will complete at least 10 water-dispensing tests and measure the time between detecting a stop condition and disabling the pumps. |
| **SRS-08** | A state machine organizes the user flow into `INIT`, `TARE`, `READY`, `DISPENSING`, `COMPLETE`, and `ERROR`. The pumps remain off during initialization, taring, completion, and error handling. Three LEDs next to the liquid containers indicate ingredient selection. The selected ingredient LED blinks during selection and remains on when the system is ready for an IMU gesture. Only one ingredient LED can be active at a time. Validation confirms that the screen and LEDs match the current software state. UART messages will be used to record the state sequence during normal operation and several simulated error conditions. |

### 6. Hardware Requirements Specification (HRS)

**6.1 Definitions, Abbreviations**

Here, you will define any special terms, acronyms, or abbreviations you plan to use for hardware

**6.2 Functionality**

| ID     | Description                                                                                                                        |
| ------ | ---------------------------------------------------------------------------------------------------------------------------------- |
| HRS-01 | A distance sensor shall be used for obstacle detection. The sensor shall detect obstacles at a maximum distance of at least 10 cm. |
| HRS-02 | A noisemaker shall be inside the trap with a strength of at least 55 dB.                                                           |
| HRS-03 | An electronic motor shall be used to reset the trap remotely and have a torque of 40 Nm in order to reset the trap mechanism.      |
| HRS-04 | A camera sensor shall be used to capture images of the trap interior. The resolution shall be at least 480p.                       |

### 7. Bill of Materials (BOM)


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