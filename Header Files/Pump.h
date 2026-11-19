#ifndef PUMP_H
#define PUMP_H

#include <stdint.h>
#include <avr/io.h>

/* ATmega328PB: temporary gate pins; update to match the wiring.
 * Active-high MOSFET control: HIGH = on, LOW = off.
 * All three pins must belong to PUMP_PORT / PUMP_DDR.
 */
#define PUMP_DDR    DDRC
#define PUMP_PORT   PORTC
#define PUMP_1_PIN  PC2
#define PUMP_2_PIN  PC3
#define PUMP_3_PIN  PC4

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
