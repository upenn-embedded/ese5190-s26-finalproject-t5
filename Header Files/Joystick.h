#ifndef JOYSTICK_H
#define JOYSTICK_H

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

typedef enum {
    JOYSTICK_NONE = 0,
    JOYSTICK_LEFT,
    JOYSTICK_RIGHT,
    JOYSTICK_UP,
    JOYSTICK_DOWN
} joystick_event_t;

/* Configure ADC and average 32 readings per axis to learn the center.
 * Keep the joystick released during initialization (about 80 ms).
 * Uses AVcc reference and ADC single conversions; no timer/ISR is needed.
 * This module configures the shared ADC. Do not use it concurrently with
 * another ADC driver; coordinate access/configuration when integrating.
 */
void joystick_init(void);

/* Call repeatedly after joystick_init(); blocks briefly for ADC conversions.
 * Record the first direction, then emit it ONCE when both axes return to
 * center. Holding or changing direction before returning emits NONE.
 * Diagonal input selects the larger offset (X wins an exact tie).
 * See inversion settings in Joystick.c if mounting reverses an axis.
 * Build with Joystick.c, not the alternative Joystick_test.c.
 */
joystick_event_t joystick_poll(void);

#endif /* JOYSTICK_H */
