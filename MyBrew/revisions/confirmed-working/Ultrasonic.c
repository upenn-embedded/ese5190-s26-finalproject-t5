#include "Config.h"
#include "Pins.h"
#include "Ultrasonic.h"
#include <util/delay.h>
#define TICKS_US (F_CPU / 8UL / 1000000UL)
#define ECHO_HIGH() (SONAR_ECHO_INPUT & (1 << SONAR_ECHO_BIT))
void ultrasonic_init(void)
{
    SONAR_TRIG_PORT &= ~(1 << SONAR_TRIG_BIT);
    SONAR_TRIG_DDR |= (1 << SONAR_TRIG_BIT);
    SONAR_ECHO_DDR &= ~(1 << SONAR_ECHO_BIT);
    SONAR_ECHO_PORT &= ~(1 << SONAR_ECHO_BIT);
    TCCR1A = 0;
    TCCR1B = (1 << CS11);
    TIMSK1 = 0;
}
uint16_t ultrasonic_distance_mm(void)
{
    if (ECHO_HIGH()) return 0;
    SONAR_TRIG_PORT |= (1 << SONAR_TRIG_BIT);
    _delay_us(10);
    SONAR_TRIG_PORT &= ~(1 << SONAR_TRIG_BIT);
    uint16_t start = TCNT1;
    while (!ECHO_HIGH()) {
        if ((uint16_t)(TCNT1 - start) >= 3000UL * TICKS_US) return 0;
    }
    start = TCNT1;
    while (ECHO_HIGH()) {
        if ((uint16_t)(TCNT1 - start) >= 3000UL * TICKS_US) return 0;
    }
    uint16_t width = TCNT1 - start;
    /* Sound speed approximately 343 m/s, round trip. */
    return (uint32_t)width * 343UL / (2000UL * TICKS_US);
}
