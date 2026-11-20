/* Standalone joystick usage example; build as the only main().
 * Use Joystick.c, not the alternative Joystick_test.c.
 * Add the existing Lab UART uart.c/uart.h to the test project.
 * UART: 9600 baud, 8 data bits, no parity, 2 stop bits.
 */
#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include <stdio.h>
#include <util/delay.h>
#include "Joystick.h"
#include "uart.h"

int main(void)
{
    uart_init();
    printf("Keep joystick centered during startup.\r\n");
    joystick_init();
    printf("Move and return to center: one direction event per movement.\r\n");

    while (1) {
        joystick_event_t event = joystick_poll();
        switch (event) {
        case JOYSTICK_LEFT:
            printf("LEFT\r\n");
            break;
        case JOYSTICK_RIGHT:
            printf("RIGHT\r\n");
            break;
        case JOYSTICK_UP:
            printf("UP\r\n");
            break;
        case JOYSTICK_DOWN:
            printf("DOWN\r\n");
            break;
        default:
            break;
        }
        _delay_ms(10);
    }
}
