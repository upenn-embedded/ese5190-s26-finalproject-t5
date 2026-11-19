#ifndef HX711_H
#define HX711_H

#include <stdbool.h>
#include <stdint.h>
#include <avr/io.h>

/* ATmega328PB: HX711 DOUT -> PD2, SCK -> PD3, common GND. */
#define HX711_DT_DDR       DDRD
#define HX711_DT_PORT      PORTD
#define HX711_DT_PIN       PIND
#define HX711_DT_BIT       PD2
#define HX711_SCK_DDR      DDRD
#define HX711_SCK_PORT     PORTD
#define HX711_SCK_BIT      PD3

/* Extra pulses: 1 = A/128, 2 = B/32, 3 = A/64. */
#define HX711_GAIN_CLOCKS  1

void HX711_init(void);
bool HX711_is_ready(void);
/* Nonblocking: false means no sample (or NULL); *value is unchanged. */
bool HX711_read(int32_t *value);

#endif /* HX711_H */
