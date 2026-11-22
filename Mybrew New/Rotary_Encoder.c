#include "Rotary_Encoder.h"
#include "Pins.h"
#include "Timebase.h"

/* Most mechanical encoders have four quadrature transitions per detent. */
#define ENCODER_TRANSITIONS_PER_STEP 4
#define BUTTON_DEBOUNCE_MS 25UL

static uint8_t previous_ab, raw_button, stable_button;
static int8_t movement;
static uint32_t button_at;

void rotary_encoder_init(void)
{
    uint8_t mask = (1U << ENCODER_CLK_PIN) |
                   (1U << ENCODER_DT_PIN) | (1U << ENCODER_SW_PIN);
    ENCODER_DDR &= (uint8_t)~mask;
    ENCODER_PORT |= mask;           /* Internal pullups. */
    uint8_t pins = ENCODER_INPUT;
    previous_ab = (uint8_t)((!!(pins & (1U << ENCODER_CLK_PIN)) << 1) |
                            !!(pins & (1U << ENCODER_DT_PIN)));
    raw_button = stable_button = !!(pins & (1U << ENCODER_SW_PIN));
    movement = 0;
    button_at = millis();
}

rotary_event_t rotary_encoder_poll(void)
{
    uint8_t pins = ENCODER_INPUT;
    uint8_t ab = (uint8_t)((!!(pins & (1U << ENCODER_CLK_PIN)) << 1) |
                           !!(pins & (1U << ENCODER_DT_PIN)));
    uint8_t sw = !!(pins & (1U << ENCODER_SW_PIN));
    uint32_t now = millis();

    if (sw != raw_button) {
        raw_button = sw;
        button_at = now;
    }
    if (stable_button != raw_button &&
        (uint32_t)(now - button_at) >= BUTTON_DEBOUNCE_MS) {
        stable_button = raw_button;
        if (stable_button == 0) return ROTARY_EVENT_PRESS;
    }

    if (ab != previous_ab) {
        uint8_t transition = (uint8_t)((previous_ab << 2) | ab);
        previous_ab = ab;
        /* Clockwise is CLK falling with DT high; reverse for opposite wiring. */
        switch (transition) {
        case 0xD: case 0x4: case 0x2: case 0xB: ++movement; break;
        case 0xE: case 0x8: case 0x1: case 0x7: --movement; break;
        default: movement = 0; break; /* Both bits changed: missed/bad edge. */
        }
        if (movement >= ENCODER_TRANSITIONS_PER_STEP) {
            movement = 0;
            return ROTARY_EVENT_CW;
        }
        if (movement <= -ENCODER_TRANSITIONS_PER_STEP) {
            movement = 0;
            return ROTARY_EVENT_CCW;
        }
    }
    return ROTARY_EVENT_NONE;
}
