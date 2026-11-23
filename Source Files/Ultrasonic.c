#include "Config.h"
#include "Pins.h"
#include "Ultrasonic.h"

#include <avr/io.h>
#include <util/delay.h>

#define SONAR_TICK_US 10U

void ultrasonic_init(void)
{
    SONAR_TRIG_PORT &= (uint8_t)~(1U << SONAR_TRIG_PIN);
    SONAR_TRIG_DDR |= (1U << SONAR_TRIG_PIN);

    SONAR_ECHO_DDR &= (uint8_t)~(1U << SONAR_ECHO_PIN);
    SONAR_ECHO_PORT &= (uint8_t)~(1U << SONAR_ECHO_PIN);
}

uint16_t ultrasonic_distance_mm(void)
{
    uint16_t budget = (uint16_t)(SONAR_TIMEOUT_US / SONAR_TICK_US);
    uint16_t pulse_ticks = 0;

    SONAR_TRIG_PORT &= (uint8_t)~(1U << SONAR_TRIG_PIN);
    _delay_us(2);
    SONAR_TRIG_PORT |= (1U << SONAR_TRIG_PIN);
    _delay_us(10);
    SONAR_TRIG_PORT &= (uint8_t)~(1U << SONAR_TRIG_PIN);

    while (!(SONAR_ECHO_INPUT & (1U << SONAR_ECHO_PIN))) {
        if (budget-- == 0U) {
            return 0U;
        }
        _delay_us(SONAR_TICK_US);
    }

    while (SONAR_ECHO_INPUT & (1U << SONAR_ECHO_PIN)) {
        if (budget-- == 0U) {
            return 0U;
        }
        ++pulse_ticks;
        _delay_us(SONAR_TICK_US);
    }

    return (uint16_t)(((uint32_t)pulse_ticks * 343UL + 100UL) / 200UL);
}
