#ifndef MYBREW_BUZZER_H
#define MYBREW_BUZZER_H
#include <stdint.h>

/* Non-blocking buzzer on BUZZER_BIT (Pins.h), active HIGH.
 * Active buzzer: pin held HIGH while sounding (fixed pitch).
 * Passive buzzer (BUZZER_PASSIVE = 1): the 4 kHz Timer2 tick toggles the pin
 * every buzzer_half_period ticks -> tone = 2000 Hz / half_period. */
extern volatile uint8_t buzzer_tone_enabled;
extern volatile uint8_t buzzer_half_period;

void buzzer_init(void);
/* count beeps of on_ms, separated by off_ms, at the given half period. */
void buzzer_play(uint32_t now, uint8_t count, uint16_t on_ms,
                 uint16_t off_ms, uint8_t half_period);
void buzzer_off(void);
/* Call every main-loop pass; steps the beep pattern. */
void buzzer_update(uint32_t now);
#endif
