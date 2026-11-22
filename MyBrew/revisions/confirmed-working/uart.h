#ifndef MYBREW_UART_H
#define MYBREW_UART_H
#include <stdbool.h>
void uart_init(void);
/* Copies one complete line; false if previous line is still transmitting.
 * Main-loop caller only; global interrupts must be enabled to transmit. */
bool uart_write_line(const char *line);
#endif
