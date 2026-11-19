/* Standalone joystick usage example; build as the only main().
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
    JoystickData stick;
    uart_init();
    printf("Keep joystick centered during startup.\r\n");
    joystick_init();
    printf("X: -1=left, +1=right; Y: -1=up, +1=down; 0=center.\r\n");

    while (1) {
        if (joystick_read(&stick)) 
        {
            printf("X=%u Y=%u Xdir=%d Ydir=%d\r\n",
                   (unsigned)stick.x_raw, (unsigned)stick.y_raw,
                   (int)stick.x_direction, (int)stick.y_direction);
        }
        _delay_ms(100);
    }
}
