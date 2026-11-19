#ifndef JOYSTICK_H
#define JOYSTICK_H

#include <stdbool.h>
#include <stdint.h>
#include <avr/io.h>

/* ATmega328PB Xplained Mini, 16 MHz:
 * VRy -> PC0 / A0 / ADC0 (same as Lab 4).
 * VRx -> PC1 / A1 / ADC1 (new second axis).
 * VCC -> board VCC (5 V in Lab 4), GND -> board GND. SW is unused.
 */

/* Pin assignment: temporary defaults, edit here when allocating pins.
 * Use ADC-capable pins. GPIO bit, ADC channel and digital-disable bit
 * must all refer to the same physical pin for each axis.
 */
#define JOYSTICK_X_DDR      DDRC
#define JOYSTICK_X_PORT     PORTC
#define JOYSTICK_X_BIT      PC1     // to be defined
#define JOYSTICK_X_CHANNEL  1
#define JOYSTICK_X_DIDR     DIDR0
#define JOYSTICK_X_DID_BIT  ADC1D

#define JOYSTICK_Y_DDR      DDRC
#define JOYSTICK_Y_PORT     PORTC
#define JOYSTICK_Y_BIT      PC0     // to be defined
#define JOYSTICK_Y_CHANNEL  0
#define JOYSTICK_Y_DIDR     DIDR0
#define JOYSTICK_Y_DID_BIT  ADC0D

typedef struct {
    uint16_t x_raw;       /* 10-bit ADC result: 0 to 1023. */
    uint16_t y_raw;       /* X and Y are sampled sequentially. */
    int8_t x_direction;  /* -1 = left, 0 = center, +1 = right. */
    int8_t y_direction;  /* -1 = up,   0 = center, +1 = down. */
} JoystickData;

/* Configure ADC and average 32 readings per axis to learn the center.
 * Keep the joystick released during initialization (about 80 ms).
 * Uses AVcc reference and ADC single conversions; no timer/ISR is needed.
 * This module configures the shared ADC. Do not use it concurrently with
 * another ADC driver; coordinate access/configuration when integrating.
 */
void joystick_init(void);

/* Read both axes and their current directions, including diagonal input.
 * Call after joystick_init(). Blocks briefly for ADC conversions.
 * Returns false for NULL; otherwise writes *data and returns true.
 * Directions are held values, not one-shot events. See inversion settings
 * in Joystick.c if the physical mounting reverses an axis.
 */
bool joystick_read(JoystickData *data);

#endif /* JOYSTICK_H */
