#ifndef ROTARY_ENCODER_H
#define ROTARY_ENCODER_H

#include "Pins.h"

// Hardware-only input events. The driver does not know anything about
// coffee, milk, water, quantities, menus, or LED behavior.
typedef enum {
    ROTARY_EVENT_NONE = 0,
    ROTARY_EVENT_CW,          // Clockwise: CLK falling edge, DT high (default)
    ROTARY_EVENT_CCW,         // Counterclockwise: CLK falling edge, DT low (default)
    ROTARY_EVENT_PRESS         // SW high -> low; only once per press
} rotary_event_t;

// Pin assignments are centralized in Pins.h.
// Configure inputs with internal pull-ups and capture initial pin states.
void rotary_encoder_init(void);

// Nonblocking: call repeatedly in main's input/settings state.
// Returns one debounced input event or NONE.
rotary_event_t rotary_encoder_poll(void);

#endif /* ROTARY_ENCODER_H */
