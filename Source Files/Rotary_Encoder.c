#include "rotary_encoder.h"
#include <avr/io.h>
#include <stdint.h>

#define ENCODER_CLK_PIN  PD2
#define ENCODER_DT_PIN   PD3
#define ENCODER_SW_PIN   PD4

// Swap direction labels if the physical direction is reversed:
// 1: DT high at CLK falling edge => DIRECTION_A
// 0: DT low  at CLK falling edge => DIRECTION_A
#define DIRECTION_A_WHEN_DT_HIGH 1

static uint8_t previous_clk;
static uint8_t previous_sw;

void rotary_encoder_init(void)
{
    const uint8_t mask = (uint8_t)((1U << ENCODER_CLK_PIN) |
                                   (1U << ENCODER_DT_PIN)  |
                                   (1U << ENCODER_SW_PIN));

    DDRD &= (uint8_t)~mask;  // inputs
    PORTD |= mask;           // enable internal pull-ups

    const uint8_t pins = PIND;
    previous_clk = (pins & (1U << ENCODER_CLK_PIN)) != 0U;
    previous_sw = (pins & (1U << ENCODER_SW_PIN)) != 0U;
}

rotary_event_t rotary_encoder_poll(void)
{
    const uint8_t pins = PIND; // read all three signals at once
    const uint8_t clk = (pins & (1U << ENCODER_CLK_PIN)) != 0U;
    const uint8_t dt  = (pins & (1U << ENCODER_DT_PIN)) != 0U;
    const uint8_t sw  = (pins & (1U << ENCODER_SW_PIN)) != 0U;

    rotary_event_t event = ROTARY_EVENT_NONE;

    // Active-low switch: emit only on the press edge, not while held.
    if (previous_sw && !sw) {
        event = ROTARY_EVENT_PRESS;
    }
    // Common KY-040 approach: one CLK falling edge represents one step.
    else if (previous_clk && !clk) {
        const uint8_t direction_a = DIRECTION_A_WHEN_DT_HIGH ? dt : !dt;
        event = direction_a ? ROTARY_EVENT_DIRECTION_A
                            : ROTARY_EVENT_DIRECTION_B;
    }

    previous_clk = clk;
    previous_sw = sw;
    return event;
}
