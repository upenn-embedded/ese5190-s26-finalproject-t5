#include "Config.h"
#include "Pins.h"
#include "Buzzer.h"
#include <stdbool.h>

volatile uint8_t buzzer_tone_enabled;
volatile uint8_t buzzer_half_period = BUZZER_LOW_HALF_TICKS;
static uint32_t phase_at;
static uint16_t on_time, off_time;
static uint8_t beeps_left;     /* Beeps still to start after the current one. */
static bool active, sounding;

static void output(bool on)
{
    sounding = on;
#if BUZZER_PASSIVE
    buzzer_tone_enabled = on;           /* Timer2 ISR toggles the pin. */
    if (!on) BUZZER_PORT &= (uint8_t)~(1U << BUZZER_BIT);
#else
    if (on) BUZZER_PORT |= 1U << BUZZER_BIT;
    else    BUZZER_PORT &= (uint8_t)~(1U << BUZZER_BIT);
#endif
}

void buzzer_init(void)
{
    buzzer_tone_enabled = 0;
    BUZZER_PORT &= (uint8_t)~(1U << BUZZER_BIT);   /* Latch LOW first. */
    BUZZER_DDR |= 1U << BUZZER_BIT;
    active = sounding = false;
}

void buzzer_play(uint32_t now, uint8_t count, uint16_t on_ms,
                 uint16_t off_ms, uint8_t half_period)
{
    if (count == 0) return;
    buzzer_half_period = half_period ? half_period : 1;
    on_time = on_ms;
    off_time = off_ms;
    beeps_left = count - 1;
    phase_at = now;
    active = true;
    output(true);
}

void buzzer_off(void)
{
    active = false;
    output(false);
}

void buzzer_update(uint32_t now)
{
    if (!active) return;
    uint32_t elapsed = now - phase_at;
    if (sounding) {
        if (elapsed < on_time) return;
        output(false);
        if (beeps_left == 0) { active = false; return; }
        phase_at = now;
    } else if (elapsed >= off_time) {
        --beeps_left;
        phase_at = now;
        output(true);
    }
}
