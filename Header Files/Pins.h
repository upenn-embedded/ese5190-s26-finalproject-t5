#ifndef MYBREW_PINS_H
#define MYBREW_PINS_H

#include <avr/io.h>

/*
 * Central ATmega328PB pin allocation.
 *
 * LCD: PB0, PB1, PB2, PB3, PB5 and PD6
 * Encoder: PD2, PD3, PD4
 * HX711: PD5, PD7
 * UART TX: PD1
 * Joystick ADC: PC0, PC1
 * Pumps: PC2, PC3, PC4
 * Ultrasonic: PC5 trigger, PB4 echo
 *
 * PB4 is also ISP MISO. Disconnect the ultrasonic ECHO lead while
 * programming through ISP if the sensor interferes with programming.
 */

#define ENCODER_DDR              DDRD
#define ENCODER_PORT             PORTD
#define ENCODER_INPUT            PIND
#define ENCODER_CLK_PIN          PD2
#define ENCODER_DT_PIN           PD3
#define ENCODER_SW_PIN           PD4

#define HX711_DT_DDR             DDRD
#define HX711_DT_PORT            PORTD
#define HX711_DT_INPUT           PIND
#define HX711_DT_PIN             PD5
#define HX711_SCK_DDR            DDRD
#define HX711_SCK_PORT           PORTD
#define HX711_SCK_PIN            PD7

#define JOYSTICK_X_DDR           DDRC
#define JOYSTICK_X_PORT          PORTC
#define JOYSTICK_X_BIT           PC1
#define JOYSTICK_X_CHANNEL       1U
#define JOYSTICK_X_DIDR          DIDR0
#define JOYSTICK_X_DID_BIT       ADC1D

#define JOYSTICK_Y_DDR           DDRC
#define JOYSTICK_Y_PORT          PORTC
#define JOYSTICK_Y_BIT           PC0
#define JOYSTICK_Y_CHANNEL       0U
#define JOYSTICK_Y_DIDR          DIDR0
#define JOYSTICK_Y_DID_BIT       ADC0D

#define PUMP_DDR                 DDRC
#define PUMP_PORT                PORTC
#define PUMP_WATER_PIN           PC2
#define PUMP_COFFEE_PIN          PC3
#define PUMP_MILK_PIN            PC4

#define SONAR_TRIG_DDR           DDRC
#define SONAR_TRIG_PORT          PORTC
#define SONAR_TRIG_PIN           PC5
#define SONAR_ECHO_DDR           DDRB
#define SONAR_ECHO_PORT          PORTB
#define SONAR_ECHO_INPUT         PINB
#define SONAR_ECHO_PIN           PB4

#define UART_TX_DDR              DDRD
#define UART_TX_PORT             PORTD
#define UART_TX_PIN              PD1

#endif /* MYBREW_PINS_H */
