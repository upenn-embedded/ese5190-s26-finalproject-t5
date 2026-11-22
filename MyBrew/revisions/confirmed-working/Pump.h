#ifndef PUMP_H
#define PUMP_H

#include <stdint.h>
#include <avr/io.h>

#include "Pins.h"

/* Motor selection bits, independent of the physical GPIO pin numbers. */
#define PUMP_NONE   0x00
#define PUMP_1      0x01
#define PUMP_2      0x02
#define PUMP_3      0x04
#define PUMP_ALL    (PUMP_1 | PUMP_2 | PUMP_3)

/* Configure the gate pins as outputs, initially all off. */
void pump_init(void);

/* Call after pump_init(). Selected motors turn on; all others turn off.
 * Combine selections with |, e.g. PUMP_1 | PUMP_3. No PWM or timers.
 */
void pump_set_mask(uint8_t motor_mask);

#endif /* PUMP_H */
