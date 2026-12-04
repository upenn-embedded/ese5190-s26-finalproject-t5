#include "Config.h"
#include "Timebase.h"
#include "Buzzer.h"
#include "Pins.h"
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
static volatile uint32_t ticks;
static uint8_t sub_tick;
#if BUZZER_PASSIVE
static uint8_t tone_tick;
#endif
/* 4 kHz interrupt: every 4th call advances millis(); the buzzer tone uses
 * the full rate so a passive buzzer can reach 2 kHz. */
ISR(TIMER2_COMPA_vect)
{
    if (++sub_tick >= 4) {
        sub_tick = 0;
        ++ticks;
    }
#if BUZZER_PASSIVE
    /* Writing 1 to PINx toggles the pin. */
    if (buzzer_tone_enabled && ++tone_tick >= buzzer_half_period) {
        tone_tick = 0;
        BUZZER_INPUT = 1U << BUZZER_BIT;
    }
#endif
}
void timebase_init(void)
{
    /* Timer2 CTC at 4 kHz (4 calls = 1 ms). Timer0 drives the LCD backlight. */
    TCCR2A = (1 << WGM21);
    TCCR2B = (1 << CS21) | (1 << CS20); /* Timer2 prescaler 32. */
    OCR2A = F_CPU / 32UL / 4000UL - 1;  /* 124 */
    TCNT2 = 0;
    TIMSK2 = (1 << OCIE2A);
}
uint32_t millis(void)
{
    uint32_t value;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { value = ticks; }
    return value;
}
