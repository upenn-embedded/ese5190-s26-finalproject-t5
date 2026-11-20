/* Standalone motor test: build with Pump.c and Header Files on the
 * include path. This file must be the only main() in the test project.
 */
#include "Pump.h"
#include <util/delay.h>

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
    delay(500);
    while (1) {
        pump_set_mask(PUMP_1);
        delay(500);
        pump_set_mask(PUMP_2);
        delay(500);
        pump_set_mask(PUMP_3);
        delay(500);
        pump_set_mask(PUMP_NONE);
        delay(500);
    }
}
