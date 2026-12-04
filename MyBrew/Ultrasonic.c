#include "Config.h"
#include "Pins.h"
#include "Ultrasonic.h"
#include <util/delay.h>

#define TICKS_PER_US (F_CPU / 8UL / 1000000UL)
#define ECHO_HIGH() (SONAR_ECHO_INPUT & (1U << SONAR_ECHO_BIT))

void ultrasonic_init(void)
{
    SONAR_TRIG_PORT &= ~(1U << SONAR_TRIG_BIT);
    SONAR_TRIG_DDR |= 1U << SONAR_TRIG_BIT;
    SONAR_ECHO_DDR &= ~(1U << SONAR_ECHO_BIT);
    SONAR_ECHO_PORT |= 1U << SONAR_ECHO_BIT;
    TCCR1A = 0;
    TCCR1B = 1U << CS11;      /* Timer1 / 8, free-running. */
    TIMSK1 = 0;
}

uint16_t ultrasonic_distance_mm(void)
{
    if (ECHO_HIGH()) return 0;
    SONAR_TRIG_PORT |= 1U << SONAR_TRIG_BIT;
    _delay_us(10);
    SONAR_TRIG_PORT &= ~(1U << SONAR_TRIG_BIT);

    uint16_t started = TCNT1;
    while (!ECHO_HIGH()) {
        if ((uint16_t)(TCNT1 - started) >= SONAR_ECHO_TIMEOUT_US * TICKS_PER_US)
            return 0;
    }
    started = TCNT1;
    while (ECHO_HIGH()) {
        if ((uint16_t)(TCNT1 - started) >= SONAR_ECHO_TIMEOUT_US * TICKS_PER_US)
            return 0;
    }
    uint16_t ticks = (uint16_t)(TCNT1 - started);
    uint16_t mm = (uint16_t)((uint32_t)ticks * 343UL / (2000UL * TICKS_PER_US));
    return mm > SONAR_MAX_MM ? 0 : mm;   /* Beyond 1 m counts as "nothing". */
}
