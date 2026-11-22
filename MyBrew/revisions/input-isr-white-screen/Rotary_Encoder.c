#include "Rotary_Encoder.h"
#include "Pins.h"
#include "Timebase.h"
#include <util/atomic.h>
static volatile uint8_t initialized;
static volatile uint8_t events[16], head, tail;
static uint8_t previous_clk, stable_sw, raw_sw;
static uint32_t switch_at, edge_at;
void rotary_encoder_init(void)
{
    uint8_t mask = (1 << ENCODER_CLK_PIN) | (1 << ENCODER_DT_PIN) | (1 << ENCODER_SW_PIN);
    ENCODER_DDR &= ~mask;
    ENCODER_PORT |= mask;
    previous_clk = !!(ENCODER_INPUT & (1 << ENCODER_CLK_PIN));
    stable_sw = raw_sw = !!(ENCODER_INPUT & (1 << ENCODER_SW_PIN));
    switch_at = edge_at = millis();
    head = tail = 0;
    initialized = 1;
}
void rotary_encoder_tick(uint32_t now)
{
    if (!initialized) return;
    uint8_t pins = ENCODER_INPUT;
    uint8_t clk = !!(pins & (1 << ENCODER_CLK_PIN));
    uint8_t sw = !!(pins & (1 << ENCODER_SW_PIN));
    rotary_event_t event = ROTARY_EVENT_NONE;
    if (sw != raw_sw) { raw_sw = sw; switch_at = now; }
    if (now - switch_at >= 25 && stable_sw != raw_sw) {
        stable_sw = raw_sw;
        if (!stable_sw) event = ROTARY_EVENT_PRESS;
    }
    if (previous_clk && !clk && now - edge_at >= 3) {
        edge_at = now;
        if (event == ROTARY_EVENT_NONE)
            event = (pins & (1 << ENCODER_DT_PIN)) ? ROTARY_EVENT_CW : ROTARY_EVENT_CCW;
    }
    previous_clk = clk;
    if (event != ROTARY_EVENT_NONE) {
        uint8_t next = (head + 1) & 15;
        if (next != tail) { events[head] = (uint8_t)event; head = next; }
    }
}

rotary_event_t rotary_encoder_poll(void)
{
    rotary_event_t event = ROTARY_EVENT_NONE;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        if (tail != head) {
            event = (rotary_event_t)events[tail];
            tail = (tail + 1) & 15;
        }
    }
    return event;
}
