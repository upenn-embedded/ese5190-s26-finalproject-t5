# Final Project

**Team Number:** 5

**Team Name:** BrewPrint

| Team Member Name | Email Address       |
|------------------|---------------------|
| Jiarui Chen         | chen50@engineering.upenn.edu           |
| Jiaqi Zhao          | zhaojiaq@engineering.upenn.edu           |
| Haoyuan tong         | thytong@engineering.upenn.edu           |

**GitHub Repository URL:** https://github.com/upenn-embedded/ese5190-s26-finalproject-t5

**GitHub Pages Website URL:** [for final submission]*

## Final Project Proposal

### 1. Abstract
BrewPrint is a consumer-friendly device that measures the physical and chemical characteristics of brewed coffee. The device measures pH, electrical conductivity, temperature, and optical color to create a simple feature profile for each coffee，allowing users to save a favorite cup as a benchmark reference sample. It presents the measured values and simple descriptions through a display, colored LEDs, and sound feedback. Rather than rating coffee subjectively, BrewPrint helps users better understand the characteristics of different coffees. Over time, users can use the collected measurements to learn more about their personal preferences and make better-informed choices when selecting coffee beans, roast levels, and brewing methods in the future.
### 2. Motivation
Most coffee drinkers describe coffee using words such as acidic, strong, light, or dark. However, these descriptions are subjective, and users usually do not have an easy way to measure the physical and chemical characteristics of their coffee.
BrewPrint provides a simple way for ordinary users to measure several features of brewed coffee, including pH, electrical conductivity, temperature, and optical color. The device presents these measurements through a clear display, LEDs, and simple categories that are easier to understand than raw sensor data.
The goal is not to judge whether a coffee is good or bad. Instead, it gives users a consistent set of measurements that they can use to understand and compare different coffees on their own. For example, users may observe how roast level, coffee beans, water temperature, or brewing method affect the measured results.
From an engineering perspective, BrewPrint is an ideal and comprehensive embedded systems design problem. It integrates analog sensors (ADC reading for pH and conductivity), digital communication protocols (I2C/SPI for displays and sensors), hardware timers, interrupts (for pushbuttons and event handling), signal filtering (debouncing), and potential motor/actuator control for automated probe lowering. This combination of multi-sensor inputs and diverse user outputs makes it a challenging yet highly achievable device.
### 3. System Block Diagram

![System Block Diagram](images/System%20Block%20Diagram.jpg)

### 4. Design Sketches

### 5. Software Requirements Specification (SRS)

**5.1 Definitions, Abbreviations**

Here, you will define any special terms, acronyms, or abbreviations you plan to use for hardware

**5.2 Functionality**

| ID     | Description                                                                                                                                                                                                              |
| ------ | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| SRS-01 | The IMU 3-axis acceleration will be measured with 16-bit depth every 100 milliseconds +/-10 milliseconds                                                                                                                 |
| SRS-02 | The distance sensor shall operate and report values at least every .5 seconds.                                                                                                                                           |
| SRS-03 | Upon non-nominal distance detected (i.e., the trap mechanism has changed at least 10 cm from the nominal range), the system shall be able to detect the change and alert the user in a timely manner (within 5 seconds). |
| SRS-04 | Upon a request from the user, the system shall get an image from the internal camera and upload the image to the user system within 10s.                                                                                 |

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

BrewPrint will be demonstrated on a table with three liquid containers for water, coffee concentrate, and milk. The user will first long press the button to turn on the device, and the buzzer will produce a short beep. The load cell will detect whether a cup is placed on the weighing platform before dispensing.

The user can press the button to enter liquid selection mode and rotate the IMU controller to select a liquid. The corresponding LED will blink during selection and remain on after confirmation. The user can then rotate the controller to adjust the pump speed. During dispensing, the LCD will display the amount of liquid added to the cup. The pump will stop if the cup is removed. The user can repeat this process to mix different liquids. Long pressing the button again will turn off the device with a longer beep.

The demonstration will be conducted indoors and will require a stable table and a power supply. All liquid containers will be filled and the load cell will be calibrated in advance. A tray will be placed under the device to prevent spills.

### 9. Sprint Planning

| Milestone | Functionality Achieved | Distribution of Work |
|---|---|---|
| Sprint #1 | Select the main components and test them separately, including the IMU, load cell, pumps, button, LEDs, LCD, and buzzer. | **Member 1:** Set up the basic firmware and test the IMU and button. **Member 2:** Select components and test the sensors and pump drivers. **Member 3:** Design the device structure and test the LCD, LEDs, and buzzer. |
| Sprint #2 | Connect the components to the MCU and implement basic liquid selection, pump control, weight measurement, and LCD display. | **Member 1:** Develop the main control program and combine the firmware modules. **Member 2:** Work on pump control and load cell calibration. **Member 3:** Build the prototype, program the display and indicators, and help with debugging. |
| MVP Demo | Demonstrate basic liquid dispensing using the button, cup detection, and weight measurement. The LEDs and buzzer should work properly, and the LCD should show whether a cup is present or removed. Basic IMU readings and pump operation will also be tested. | **Member 1:** Test the main program and button functions. **Member 2:** Check the sensor readings and pump operation. **Member 3:** Assemble the basic device and test the user interface. |
| Final Demo | Complete the dispensing system for water, coffee, and milk. Use the IMU to select liquids and adjust the flow rate. The LCD will display the weight, while the LEDs and buzzer provide feedback. The pump will stop automatically when the cup is removed. | **Member 1:** Complete the firmware and control functions. **Member 2:** Finish hardware testing and calibration. **Member 3:** Complete the enclosure and device assembly. All members will work together on system integration and final testing. |