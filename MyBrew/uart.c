/* Adapted from lcd-diagnostic/uart.c: UART0 initialization retained,
 * TX-only 8N1 and interrupt-driven output replace blocking stdio. */
#include "Config.h"
#include "Pins.h"
#include "uart.h"
#include <avr/interrupt.h>
#include <string.h>

#define UART_BAUD_PRESCALER (F_CPU / (16UL * UART_BAUD_RATE) - 1UL)
static char tx_buffer[192];
static volatile uint8_t tx_length, tx_position;

void uart_init(void)
{
    UCSR0B = 0;
    UCSR0A = 0;
    UBRR0H = (uint8_t)(UART_BAUD_PRESCALER >> 8);
    UBRR0L = (uint8_t)UART_BAUD_PRESCALER;
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00); /* 8 data, no parity, 1 stop. */
    UART_TX_PORT |= (1 << UART_TX_BIT);
    UART_TX_DDR |= (1 << UART_TX_BIT);
    tx_length = tx_position = 0;
    UCSR0B = (1 << TXEN0);
}

bool uart_write_line(const char *line)
{
    if (tx_length) return false;
    size_t length = strlen(line);
    if (!length || length >= sizeof(tx_buffer)) return false;
    /* ISR is disabled when idle. Publish only after the full copy. */
    memcpy(tx_buffer, line, length);
    tx_position = 0;
    tx_length = (uint8_t)length;
    UCSR0B |= (1 << UDRIE0);
    return true;
}

ISR(USART0_UDRE_vect)
{
    UDR0 = tx_buffer[tx_position++];
    if (tx_position >= tx_length) {
        UCSR0B &= ~(1 << UDRIE0);
        tx_length = 0;
    }
}
