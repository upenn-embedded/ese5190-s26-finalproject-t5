#include "Pump.h"

#define PUMP_PIN_MASK ((1U << PUMP_1_PIN) | (1U << PUMP_2_PIN) | (1U << PUMP_3_PIN))

void pump_init(void)
{
    /* Set the output latches LOW before enabling the output drivers. */
    pump_set_mask(PUMP_NONE);
    PUMP_DDR |= PUMP_PIN_MASK;
}

void pump_set_mask(uint8_t motor_mask)
{
    uint8_t outputs = 0;

    if (motor_mask & PUMP_1) {
        outputs |= (1U << PUMP_1_PIN);
    }
    if (motor_mask & PUMP_2) {
        outputs |= (1U << PUMP_2_PIN);
    }
    if (motor_mask & PUMP_3) {
        outputs |= (1U << PUMP_3_PIN);
    }

    /* Update all three gates while preserving the other port pins. */
    PUMP_PORT = (PUMP_PORT & (uint8_t)~PUMP_PIN_MASK) | outputs;
}
