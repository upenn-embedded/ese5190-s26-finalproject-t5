#ifndef F_CPU
#define F_CPU 16000000UL /* Must match the actual MCU clock. */
#endif

#include "HX711.h"
#include <avr/interrupt.h>
#include <util/delay.h>

static void clock_pulse(void)
{
    HX711_SCK_PORT |= (1U << HX711_SCK_PIN);
    _delay_us(1);
    HX711_SCK_PORT &= (uint8_t)~(1U << HX711_SCK_PIN);
    _delay_us(1);
}

void HX711_init(void)
{
    HX711_DT_DDR &= (uint8_t)~(1U << HX711_DT_PIN);
    HX711_DT_PORT &= (uint8_t)~(1U << HX711_DT_PIN);
    HX711_SCK_PORT &= (uint8_t)~(1U << HX711_SCK_PIN);
    HX711_SCK_DDR |= (1U << HX711_SCK_PIN);
}

bool HX711_is_ready(void)
{
    return !(HX711_DT_INPUT & (1U << HX711_DT_PIN));
}

bool HX711_read(int32_t *value)
{
    if (!value || !HX711_is_ready())
        return false;

    uint32_t raw = 0;
    uint8_t saved_sreg = SREG;
    /* An interrupt must not stretch SCK HIGH into power-down (>60 us). */
    cli();
    for (uint8_t i = 0; i < 24; i++) {
        clock_pulse();
        raw = (raw << 1) |
              ((HX711_DT_INPUT >> HX711_DT_PIN) & 1U);
    }
    for (uint8_t i = 0; i < HX711_GAIN_CLOCKS; i++)
        clock_pulse();
    SREG = saved_sreg;

    /* Signed 24-bit two's complement, including negative readings. */
    *value = (raw & 0x800000UL) ? (int32_t)raw - 16777216L : (int32_t)raw;
    return true;
}
