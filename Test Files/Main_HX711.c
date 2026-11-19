/* Minimal HX711 raw ADC test. */
#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include <stdint.h>
#include <stdio.h>
#include <util/delay.h>
#include "HX711.h"
#include "uart.h"

int main(void)
{
    int32_t raw;    //this is the weight raw data

    uart_init();
    HX711_init();

    while (1) {
        /* HX711_read checks whether a new sample is ready. */
        if (HX711_read(&raw)) 
        {
            printf("HX711 ADC: %ld\r\n", (long)raw);
        }
        _delay_ms(100);
    }
}
