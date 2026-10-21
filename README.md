# Final Project

**Team Number:** 5

**Team Name:** **MyBrew**

| Team Member Name | Email Address       |
|------------------|---------------------|
| Jiarui Chen         | chen50@engineering.upenn.edu           |
| Jiaqi Zhao          | zhaojiaq@engineering.upenn.edu           |
| Haoyuan tong         | thytong@engineering.upenn.edu           |

**GitHub Repository URL:** https://github.com/upenn-embedded/ese5190-s26-finalproject-t5

**GitHub Pages Website URL:** [for final submission]*

## Final Project Proposal

### 1. Abstract
MyBrew is a gesture-controlled coffee mixing system that allows users to prepare a customized drink through a handheld IMU controller. Coffee, milk, and sugar solution are stored in separate containers and delivered into the user’s cup by three small pumps. A pushbutton on the controller allows the user to select which ingredient to control, while the orientation of the IMU determines how much of the selected liquid is dispensed. A load cell continuously measures the weight of the cup, supports automatic taring, and stops the pumps when the drink reaches the selected cup capacity. A display shows the current weight of each ingredient and the total drink weight in real time.
### 2. Motivation
Many coffee enthusiasts enjoy adjusting the amounts of coffee, milk, and sweetener to create a drink that matches their personal preference. Our goal is to make this process more interactive, measurable, and repeatable while allowing the user to remain in control of the recipe. The system uses gesture input to provide a natural way to control liquid dispensing and uses real-time weight measurements to record the amount of each ingredient. This allows users to explore different ingredient ratios, understand how their choices affect the final drink, and reproduce a preferred recipe in the future.

The system combines manual decision-making with automatic measurement and dispensing. The user selects coffee, milk, or sugar solution with a button and controls the selected pump by tilting a handheld IMU controller. The load cell measures the change in cup weight while the liquid is being dispensed. The software uses this information to calculate the amount of each ingredient and show the current recipe on the display. When the total weight reaches the selected cup capacity, the system stops the pumps automatically. This feedback process allows the user to customize the drink while the device handles measurement, ingredient tracking, and overflow prevention.

The project also studies how gesture-based input can be used in a real-time embedded control system. The software must read the IMU and load cell at regular intervals, process button events, control multiple pumps, update the display, and continuously check the cup weight. These operations require timers, interrupts, digital communication, PWM or GPIO output, signal filtering, and task scheduling. Therefore, the project provides a practical way to apply the embedded systems concepts covered in the course while creating a functional and user-controlled coffee mixing device.

### 3. System Block Diagram

### 4. Design Sketches

### 5. Software Requirements Specification (SRS)

**5.1 Definitions, Abbreviations**

- **Timer:** A hardware peripheral used to generate periodic events. In this project, timers schedule IMU sampling, weight measurement, display updates, button debouncing, and pump-control tasks.

- **Interrupt and ISR:** An interrupt temporarily redirects the program to an Interrupt Service Routine (ISR) when an event occurs. In this project, interrupts respond to button presses and timer events.

- **IMU:** An Inertial Measurement Unit used to measure the orientation and motion of the handheld controller. The software converts the IMU data into tilt angles and dispensing commands.

- **ADC:** An Analog-to-Digital Converter used to convert analog sensor signals into digital values. In this project, the ADC converts the load-cell signal into weight data that can be processed by the microcontroller.

- **PWM:** Pulse Width Modulation used to control the average power delivered to a pump. The PWM duty cycle determines how long the pump-control signal remains active during each PWM period.

- **Serial Communication:** A method of transferring data between the microcontroller and peripheral devices. This project uses I2C to communicate with the IMU and display, and UART to transmit debugging and validation data.

- **RTS and RMS:** A Real-Time System (RTS) must complete tasks within defined timing requirements. Rate Monotonic Scheduling (RMS) assigns higher priority to periodic tasks with shorter execution periods.

- **State Machine:** A software structure that divides system operation into defined states and controls transitions between them. The main states of this project are `INIT`, `TARE`, `READY`, `DISPENSING`, `COMPLETE`, and `ERROR`.

**5.2 Functionality**

| ID     | Description                                                                                                                                                                                                              |
| ------ | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |

| **SRS-01** | A hardware timer keeps the main software tasks running at regular intervals instead of using long blocking delays. The program reads the IMU and load cell about every 100 ms and refreshes the display about every 200 ms. The timing will be checked using UART timestamps during a 10-second test. |
| **SRS-02** | The button on the handheld controller uses a GPIO interrupt to switch between coffee, milk, and sugar solution. The ISR only records that a button event occurred, and the main program handles the ingredient change. A 50 ms software debounce prevents one press from creating several events. During validation, the button will be pressed 20 times, and each press should move the selection forward exactly once. |
| **SRS-03** | The IMU is read through I2C, and its acceleration data is converted into the tilt of the handheld controller. Small movements near the resting position are ignored so that the pumps do not start by accident. Tilting the controller starts the selected pump, and returning it to the neutral position stops the pump. We will test each ingredient with at least 10 tilt-and-return motions and confirm that the correct pump responds each time. |
| **SRS-04** | The scale software reads the load cell through the HX711 ADC and converts the raw value into grams using a tare offset and calibration factor. Before a drink is prepared, the user can place an empty cup on the scale and reset its displayed weight to zero. While a pump is running, the change in total weight is added to the amount of the selected ingredient. The scale will be tested with several known weights and at least three different empty cups. |
| **SRS-05** | The pump-control code produces PWM or digital control signals for the coffee, milk, and sugar-solution pumps. The selected ingredient and the IMU tilt determine which pump runs and how strongly it is driven. Only one pump can operate at a time, and changing the selected ingredient does not start a pump until a valid tilt gesture is detected. Each pump and control level will be tested separately, and the output signals will be checked with a logic analyzer or oscilloscope. |
| **SRS-06** | The display shows the selected ingredient, the amount of each liquid, the total cup weight, and the current operating state. The IMU and display communicate with the microcontroller through I2C, while UART sends sensor readings, pump commands, and error messages to a computer for debugging. A complete dispensing cycle will be recorded to confirm that the displayed and UART values match the internal program values. |
| **SRS-07** | Weight monitoring and pump safety run as the highest-priority real-time tasks. If the drink reaches the selected target weight, the cup is removed, or the scale stops returning valid data, the program immediately turns off all pumps and enters a safe state. The display and UART tasks run at lower priority because a short delay in these tasks does not affect safety. We will complete at least 10 water-dispensing tests and measure the time between detecting a stop condition and disabling the pumps. |
| **SRS-08** | A state machine organizes the user flow into `INIT`, `TARE`, `READY`, `DISPENSING`, `COMPLETE`, and `ERROR`. The pumps remain off during initialization, taring, completion, and error handling. Dispensing is only allowed after the cup has been tared, an ingredient has been selected, and a valid IMU gesture has been detected. UART messages will be used to record the state sequence during normal operation and several simulated error conditions. |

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


### 9. Sprint Planning

| Milestone  | Functionality Achieved | Distribution of Work |
| ---------- | ---------------------- | -------------------- |
| Sprint #1  |                        |                      |
| Sprint #2  |                        |                      |
| MVP Demo   |                        |                      |
| Final Demo |                        |                      |



<!-- ## Sprint Review #1

### Last week's progress

### Current state of project

### Next week's plan

## Sprint Review #2

### Last week's progress

### Current state of project

### Next week's plan

## MVP Demo

## Final Report

Don't forget to make the GitHub pages public website!
If you’ve never made a GitHub pages website before, you can follow this webpage (though, substitute your final project repository for the GitHub username one in the quickstart guide):  [https://docs.github.com/en/pages/quickstart](https://docs.github.com/en/pages/quickstart)

### 1. Video

### 2. Images

### 3. Results

#### 3.1 Software Requirements Specification (SRS) Results

| ID     | Description                                                                                               | Validation Outcome                                                                          |
| ------ | --------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------- |
| SRS-01 | The IMU 3-axis acceleration will be measured with 16-bit depth every 100 milliseconds +/-10 milliseconds. | Confirmed, logged output from the MCU is saved to "validation" folder in GitHub repository. |

#### 3.2 Hardware Requirements Specification (HRS) Results

| ID     | Description                                                                                                                        | Validation Outcome                                                                                                      |
| ------ | ---------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------- |
| HRS-01 | A distance sensor shall be used for obstacle detection. The sensor shall detect obstacles at a maximum distance of at least 10 cm. | Confirmed, sensed obstacles up to 15cm. Video in "validation" folder, shows tape measure and logged output to terminal. |
|        |                                                                                                                                    |                                                                                                                         |

### 4. Conclusion


## References -->

