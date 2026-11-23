#ifndef PUMP_H
#define PUMP_H

#include <stdint.h>
#include "Pins.h"

/* Motor selection bits, independent of the physical GPIO pin numbers. */
#define PUMP_NONE   0x00
#define PUMP_WATER  0x01U
#define PUMP_COFFEE 0x02U
#define PUMP_MILK   0x04U
#define PUMP_ALL    (PUMP_WATER | PUMP_COFFEE | PUMP_MILK)

/* Backward-compatible names used by the existing standalone pump test. */
#define PUMP_1 PUMP_WATER
#define PUMP_2 PUMP_COFFEE
#define PUMP_3 PUMP_MILK

/* Configure the gate pins as outputs, initially all off. */
void pump_init(void);

/* Call after pump_init(). Selected motors turn on; all others turn off.
 * Combine selections with |, e.g. PUMP_WATER | PUMP_MILK.
 */
void pump_set_mask(uint8_t motor_mask);

#endif /* PUMP_H */
