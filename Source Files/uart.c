#include "Config.h"
#include "Pins.h"
#include "uart.h"

#include <avr/interrupt.h>
#include <avr/io.h>
#include <string.h>

#define UART_TX_BUFFER_SIZE 192U

static volatile char tx_buffer[UART_TX_BUFFER_SIZE];
static volatile uint8_t tx_head;
static volatile uint8_t tx_tail;
static volatile uint8_t tx_count;

ISR(USART0_UDRE_vect)
{
    if (tx_count == 0U) {
        UCSR0B &= (uint8_t)~(1U << UDRIE0);
        return;
    }

    UDR0 = (uint8_t)tx_buffer[tx_tail];
    tx_tail = (uint8_t)((tx_tail + 1U) % UART_TX_BUFFER_SIZE);
    --tx_count;
}

void uart_init(void)
{
    const uint16_t ubrr =
        (uint16_t)(F_CPU / (16UL * UART_BAUD_RATE) - 1UL);

    UART_TX_DDR |= (1U << UART_TX_PIN);
    UART_TX_PORT |= (1U << UART_TX_PIN);

    UBRR0H = (uint8_t)(ubrr >> 8);
    UBRR0L = (uint8_t)ubrr;
    UCSR0A = 0;
    UCSR0B = (1U << TXEN0);
    UCSR0C = (1U << UCSZ01) | (1U << UCSZ00);

    tx_head = 0;
    tx_tail = 0;
    tx_count = 0;
}

bool uart_write_line(const char *text)
{
    size_t length;
    uint8_t saved_sreg;

    if (text == 0) {
        return false;
    }
    length = strlen(text);
    if (length == 0U || length >= UART_TX_BUFFER_SIZE) {
        return false;
    }

    saved_sreg = SREG;
    cli();
    if (length > (size_t)(UART_TX_BUFFER_SIZE - tx_count)) {
        SREG = saved_sreg;
        return false;
    }

    while (*text != '\0') {
        tx_buffer[tx_head] = *text++;
        tx_head = (uint8_t)((tx_head + 1U) % UART_TX_BUFFER_SIZE);
        ++tx_count;
    }
    UCSR0B |= (1U << UDRIE0);
    SREG = saved_sreg;
    return true;
}
