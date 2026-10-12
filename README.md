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


### 9. Sprint Planning

| Milestone  | Functionality Achieved | Distribution of Work |
| ---------- | ---------------------- | -------------------- |
| Sprint #1  |                        |                      |
| Sprint #2  |                        |                      |
| MVP Demo   |                        |                      |
| Final Demo |                        |                      |

**This is the end of the Project Proposal section. The remaining sections will be filled out based on the milestone schedule.**

## Sprint Review #1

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


## References

