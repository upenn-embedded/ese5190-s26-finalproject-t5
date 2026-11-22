#include "Config.h"
#include "Timebase.h"
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include "Rotary_Encoder.h"
static volatile uint32_t ticks;
ISR(TIMER2_COMPA_vect) { ++ticks; rotary_encoder_tick(ticks); }
void timebase_init(void)
{
    /* Timer2 provides timekeeping; LCD uses GPIO only. No timer output pins. */
    TCCR2A = (1 << WGM21);
    TCCR2B = (1 << CS22); /* Timer2 prescaler 64. */
    OCR2A = F_CPU / 64UL / 1000UL - 1;
    TCNT2 = 0;
    TIMSK2 = (1 << OCIE2A);
}
uint32_t millis(void)
{
    uint32_t value;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { value = ticks; }
    return value;
}
