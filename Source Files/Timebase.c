#include "Config.h"
#include "Timebase.h"

#include <avr/interrupt.h>
#include <avr/io.h>

static volatile uint32_t s_millis;

ISR(TIMER1_COMPA_vect)
{
    ++s_millis;
}

void timebase_init(void)
{
    TCCR1A = 0;
    TCCR1B = 0;
    TCNT1 = 0;
    OCR1A = (uint16_t)(F_CPU / 64UL / 1000UL - 1UL);
    TCCR1B = (1U << WGM12) | (1U << CS11) | (1U << CS10);
    TIMSK1 = (1U << OCIE1A);
}

uint32_t millis(void)
{
    uint8_t saved_sreg = SREG;
    uint32_t value;

    cli();
    value = s_millis;
    SREG = saved_sreg;
    return value;
}
