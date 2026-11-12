#ifndef F_CPU
#define F_CPU 16000000UL  /* Set to the MCU's actual clock */
#endif

#include "hx711.h"
#include <avr/interrupt.h>
#include <util/delay.h>

// generate clock pulse (high-low)
static void clock_pulse(void)
{
    HX711_SCK_PORT |= (1 << HX711_SCK_BIT);    // output high
    _delay_us(1);
    HX711_SCK_PORT &= ~(1 << HX711_SCK_BIT); // output low
    _delay_us(1);
}

void HX711_init(void)
{
    HX711_DT_DDR &= ~(1 << HX711_DT_BIT); // DT as input 
    HX711_DT_PORT &= ~(1 << HX711_DT_BIT); // no internal pull-up

    HX711_SCK_PORT &= ~(1 << HX711_SCK_BIT); // idle LOW to allow ADC on HX711
    HX711_SCK_DDR |= (1 << HX711_SCK_BIT); // set SCK as output
}


// When ISR(INT0_vect)
void HX711_read(int32_t *value)
{
    uint32_t raw = 0;

    /* Read 24 bits, MSB first. Sample DT after each HIGH -> LOW clock pulse. */
    for (uint8_t i = 0; i < 24; i++) 
    {
        clock_pulse();
        raw <<= 1;
        if (HX711_DT_PIN & (1 << HX711_DT_BIT)) 
            raw |= 1;
    }

    /* Select the gain for the NEXT conversion. */
    for (uint8_t i = 0; i < HX711_GAIN_CLOCKS; i++) 
    {
        clock_pulse();
    }

    /* Sign-extend the signed 24-bit two's-complement result. */
    if (raw & 0x800000UL) 
    {
        raw |= 0xFF000000UL;
    }

    *value = (int32_t)raw;
}
