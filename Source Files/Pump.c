#include "Pump.h"

#define PUMP_PIN_MASK ((1U << PUMP_WATER_PIN) | \
                       (1U << PUMP_COFFEE_PIN) | \
                       (1U << PUMP_MILK_PIN))

void pump_init(void)
{
    /* Set the output latches LOW before enabling the output drivers. */
    pump_set_mask(PUMP_NONE);
    PUMP_DDR |= PUMP_PIN_MASK;
}

void pump_set_mask(uint8_t motor_mask)
{
    uint8_t outputs = 0;

    if (motor_mask & PUMP_WATER) {
        outputs |= (1U << PUMP_WATER_PIN);
    }
    if (motor_mask & PUMP_COFFEE) {
        outputs |= (1U << PUMP_COFFEE_PIN);
    }
    if (motor_mask & PUMP_MILK) {
        outputs |= (1U << PUMP_MILK_PIN);
    }

    /* Update all three gates while preserving the other port pins. */
    PUMP_PORT = (PUMP_PORT & (uint8_t)~PUMP_PIN_MASK) | outputs;
}
