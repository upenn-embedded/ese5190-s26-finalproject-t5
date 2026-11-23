#ifndef UART_H
#define UART_H

#include <stdbool.h>
#include <stdint.h>

void uart_init(void);

/*
 * Queue a NUL-terminated string for interrupt-driven transmission.
 * Returns false without queueing anything when the complete string
 * does not fit in the transmit buffer.
 */
bool uart_write_line(const char *text);

#endif /* UART_H */
