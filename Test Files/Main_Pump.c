/* Standalone motor test: build with Pump.c and Header Files on the
 * include path. This file must be the only main() in the test project.
 */
#include "Pump.h"

int main(void)
{
    /* Change this parameter to select which motors stay on:
     * PUMP_ALL            : all three on (default)
     * PUMP_1              : only motor 1 on
     * PUMP_1 | PUMP_3     : motors 1 and 3 on
     * PUMP_NONE           : all off
     */
    const uint8_t motor_mask = PUMP_ALL;

    pump_init();
    pump_set_mask(motor_mask);

    while (1) {
        /* GPIO outputs hold their levels; selected motors stay on. */
    }
}
