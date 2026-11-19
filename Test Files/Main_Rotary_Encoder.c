/* Minimal rotary encoder usage example.
 * CLK=PD2, DT=PD3, SW=PD4; example LEDs use PB1, PB2 and PB3.
 * Each reported event toggles its LED. No timer or blocking delay.
 */
#include <avr/io.h>
#include "Rotary_Encoder.h"

int main(void)
{
    /* 1. Initialize the encoder and example output LEDs. */
    rotary_encoder_init();
    DDRB |= (1U << PB1) | (1U << PB2) | (1U << PB3);
    PORTB &= ~((1U << PB1) | (1U << PB2) | (1U << PB3));

    while (1) {
        /* 2. Poll frequently; one call returns one event or NONE. */
        rotary_event_t event = rotary_encoder_poll();

        /* 3. Replace these LED actions with your application actions. */
        switch (event) {
        case ROTARY_EVENT_CW:
            PORTB ^= (1U << PB1);  /* CW: example action is to increase a value. */
            break;
        case ROTARY_EVENT_CCW:
            PORTB ^= (1U << PB2);  /* CCW: example action is to decrease a value. */
            break;
        case ROTARY_EVENT_PRESS:
            PORTB ^= (1U << PB3);  /* Example: confirm the selected value. */
            break;
        default:
            break;                /* No event: continue polling. */
        }
    }
}
