#ifndef HX711_H
#define HX711_H

#include <stdbool.h>
#include <stdint.h>
#include <avr/io.h>

/* ATmega328PB Xplained Mini wiring:
 * HX711 DT/DOUT -> PD2
 * HX711 SCK     -> PD3
 * HX711 GND     -> MCU GND
 * Change the macros below if different GPIO pins are used.
 */
#define HX711_DT_DDR     DDRD
#define HX711_DT_PORT    PORTD
#define HX711_DT_PIN     PIND
#define HX711_DT_BIT     PD2

#define HX711_SCK_DDR    DDRD
#define HX711_SCK_PORT   PORTD
#define HX711_SCK_BIT    PD3

/* Extra SCK pulses after the 24 data bits:
 * 1: Channel A, gain 128 (25 pulses total)
 * 2: Channel B, gain 32  (26 pulses total)
 * 3: Channel A, gain 64  (27 pulses total)
 */
#define HX711_GAIN_CLOCKS  1

void HX711_init(void);
bool HX711_is_ready(void);
bool HX711_read(int32_t *value);

#endif /* HX711_H */
