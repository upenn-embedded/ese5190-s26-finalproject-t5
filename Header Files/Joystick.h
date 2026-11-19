#ifndef JOYSTICK_H
#define JOYSTICK_H

#include <stdint.h>

typedef enum {
    JOYSTICK_NONE = 0,
    JOYSTICK_UP,
    JOYSTICK_DOWN,
    JOYSTICK_LEFT,
    JOYSTICK_RIGHT
} joystick_event_t;

/*
 * Initialize ADC0 and ADC1 for joystick input.
 */
void joystick_init(void);

/*
 * Nonblocking application interface.
 *
 * A direction is returned only once after the joystick moves
 * away from the center. The joystick must return to the center
 * before another direction can be generated.
 */
joystick_event_t joystick_poll(void);

/*
 * Optional functions for calibration and debugging.
 */
uint16_t joystick_read_x(void);
uint16_t joystick_read_y(void);

#endif