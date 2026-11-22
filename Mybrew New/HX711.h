#ifndef HX711_H
#define HX711_H

#include <stdbool.h>
#include <stdint.h>
#include <avr/io.h>

#include "Pins.h"

/* Extra pulses: 1 = A/128, 2 = B/32, 3 = A/64. */
#define HX711_GAIN_CLOCKS  1

void HX711_init(void);
bool HX711_is_ready(void);
/* Nonblocking: false means no sample (or NULL); *value is unchanged. */
bool HX711_read(int32_t *value);

#endif /* HX711_H */
