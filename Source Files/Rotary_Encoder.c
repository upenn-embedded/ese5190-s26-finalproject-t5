#include "Rotary_Encoder.h"
#include <avr/io.h>
#include <stdint.h>

// KY-040 datasheet, pp. 3 and 5: CLK=A, DT=B; A leads B for CW.
// At a CLK falling edge: DT high => CW; DT low => CCW.
// https://www.handsontec.com/dataspecs/module/Rotary%20Encoder.pdf
// Set to 0 only if the actual module/wiring reverses this mapping.
#define CW_WHEN_DT_HIGH          1U
#define BUTTON_STABLE_SAMPLES    5U

static uint8_t previous_clk;
static uint8_t stable_sw;
static uint8_t raw_sw;
static uint8_t sw_stable_count;

void rotary_encoder_init(void)
{
    const uint8_t mask = (uint8_t)((1U << ENCODER_CLK_PIN) |
                                   (1U << ENCODER_DT_PIN)  |
                                   (1U << ENCODER_SW_PIN));

    ENCODER_DDR &= (uint8_t)~mask;
    ENCODER_PORT |= mask;

    const uint8_t pins = ENCODER_INPUT;
    previous_clk = (pins & (1U << ENCODER_CLK_PIN)) != 0U;
    stable_sw = (pins & (1U << ENCODER_SW_PIN)) != 0U;
    raw_sw = stable_sw;
    sw_stable_count = 0;
}

rotary_event_t rotary_encoder_poll(void)
{
    const uint8_t pins = ENCODER_INPUT;
    const uint8_t clk = (pins & (1U << ENCODER_CLK_PIN)) != 0U;
    const uint8_t dt  = (pins & (1U << ENCODER_DT_PIN)) != 0U;
    const uint8_t sw  = (pins & (1U << ENCODER_SW_PIN)) != 0U;

    rotary_event_t event = ROTARY_EVENT_NONE;

    if (sw != raw_sw) {
        raw_sw = sw;
        sw_stable_count = 1U;
    } else if (sw_stable_count < BUTTON_STABLE_SAMPLES) {
        ++sw_stable_count;
    }

    if (sw_stable_count >= BUTTON_STABLE_SAMPLES &&
        raw_sw != stable_sw) {
        stable_sw = raw_sw;
        if (!stable_sw) {
            event = ROTARY_EVENT_PRESS;
        }
    }
    // Common KY-040 approach: one CLK falling edge represents one step.
    else if (previous_clk && !clk) {
        const uint8_t clockwise = CW_WHEN_DT_HIGH ? dt : !dt;
        event = clockwise ? ROTARY_EVENT_CW : ROTARY_EVENT_CCW;
    }

    previous_clk = clk;
    return event;
}
