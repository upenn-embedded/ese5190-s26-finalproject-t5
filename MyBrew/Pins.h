#ifndef MYBREW_PINS_H
#define MYBREW_PINS_H
#include <avr/io.h>
/* All physical pins live here. Names are MCU port bits, NOT package numbers.
 * LCD wiring unchanged; PB4 is sonar ECHO (disconnect for ISP programming).
 * PD0 drives the buzzer (UART RX is not used); PD1 is UART0 TX.
 * PC6 RESET and PB6/PB7 crystal pins are not used. All modules share GND.
 */
#define LCD_PORT PORTB
#define LCD_INPUT PINB
#define LCD_DDR DDRB
#define LCD_DC PB0
#define LCD_RST PB1
#define LCD_TFT_CS PB2
#define LCD_MOSI PB3
#define LCD_SCK PB5
#define LCD_LITE_PORT PORTD
#define LCD_LITE_DDR DDRD
#define LCD_LITE PD6

#define ENCODER_DDR DDRD
#define ENCODER_PORT PORTD
#define ENCODER_INPUT PIND
#define ENCODER_CLK_PIN PD2
#define ENCODER_DT_PIN PD3
#define ENCODER_SW_PIN PD4

#define JOYSTICK_X_DDR DDRC
#define JOYSTICK_X_PORT PORTC
#define JOYSTICK_X_BIT PC1
#define JOYSTICK_X_CHANNEL 1
#define JOYSTICK_X_DIDR DIDR0
#define JOYSTICK_X_DID_BIT ADC1D
#define JOYSTICK_Y_DDR DDRC
#define JOYSTICK_Y_PORT PORTC
#define JOYSTICK_Y_BIT PC0
#define JOYSTICK_Y_CHANNEL 0
#define JOYSTICK_Y_DIDR DIDR0
#define JOYSTICK_Y_DID_BIT ADC0D

/* Active HIGH, pump 1=water, 2=coffee liquid, 3=milk. */
#define PUMP_DDR DDRC
#define PUMP_PORT PORTC
#define PUMP_1_PIN PC2
#define PUMP_2_PIN PC3
#define PUMP_3_PIN PC4

/* Moved off encoder PD2/PD3. */
#define HX711_DT_DDR DDRD
#define HX711_DT_PORT PORTD
#define HX711_DT_PIN PIND
#define HX711_DT_BIT PD5
#define HX711_SCK_DDR DDRD
#define HX711_SCK_PORT PORTD
#define HX711_SCK_BIT PD7

#define SONAR_TRIG_DDR DDRC
#define SONAR_TRIG_PORT PORTC
#define SONAR_TRIG_BIT PC5
/* PB4 is also ISP MISO: disconnect sensor ECHO while using ISP. */
#define SONAR_ECHO_DDR DDRB
#define SONAR_ECHO_PORT PORTB
#define SONAR_ECHO_INPUT PINB
#define SONAR_ECHO_BIT PB4

/* Buzzer, active HIGH, through an NPN/N-MOSFET low-side switch.
 * PD0 is the only free pin left (PORTE is not usable on this board). */
#define BUZZER_DDR DDRD
#define BUZZER_PORT PORTD
#define BUZZER_INPUT PIND
#define BUZZER_BIT PD0

/* UART0 hardware TX is fixed to PD1. RX is not enabled. */
#define UART_TX_DDR DDRD
#define UART_TX_PORT PORTD
#define UART_TX_BIT PD1
#endif
