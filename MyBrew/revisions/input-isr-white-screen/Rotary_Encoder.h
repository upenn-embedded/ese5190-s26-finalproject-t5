#ifndef ROTARY_ENCODER_H
#define ROTARY_ENCODER_H
#include <stdint.h>

// Hardware-only input events. The driver does not know anything about
// coffee, milk, water, quantities, menus, or LED behavior.
typedef enum {
    ROTARY_EVENT_NONE = 0,
    ROTARY_EVENT_CW,          // Clockwise: CLK falling edge, DT high (default)
    ROTARY_EVENT_CCW,         // Counterclockwise: CLK falling edge, DT low (default)
    ROTARY_EVENT_PRESS         // SW high -> low; only once per press
} rotary_event_t;

// ATmega328PB: CLK=PD2, DT=PD3, SW=PD4.
// Configure inputs with internal pull-ups and capture initial pin states.
void rotary_encoder_init(void);

// Nonblocking: call repeatedly in main's input/settings state.
// Returns one input event or NONE. 25 ms switch debounce and 3 ms rotation edge suppression.
rotary_event_t rotary_encoder_poll(void);
/* Called by the 1 ms timer ISR, including while the LCD is drawing. */
void rotary_encoder_tick(uint32_t now);

#endif
