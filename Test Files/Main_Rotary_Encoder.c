// Test-only main.c: each input event lights its LED for 50 ms.
// No coffee recipe logic is stored in the rotary driver.
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include <stdint.h>
#include "Rotary_Encoder.h"

// ATmega328PB Xplained Mini; CPU clock assumed to be 16 MHz.
// Timer0 CTC: 16 MHz / 64 / (249 + 1) = 1000 Hz => 1 ms.
#define LED_DIRECTION_A PB1
#define LED_DIRECTION_B PB2
#define LED_PRESS       PB3
#define LED_MASK ((1U << LED_DIRECTION_A) | (1U << LED_DIRECTION_B) | \
                  (1U << LED_PRESS))
#define LED_ON_MS 50U

static volatile uint16_t ms_ticks = 0;

ISR(TIMER0_COMPA_vect)
{
    ++ms_ticks;
}

static void timer0_init_1ms(void)
{
    TCCR0A = (1U << WGM01);                // CTC mode
    TCCR0B = 0;
    TCNT0 = 0;
    OCR0A = 249;
    TIFR0 = (1U << OCF0A);                // clear pending flag
    TIMSK0 |= (1U << OCIE0A);            // enable compare-match interrupt
    TCCR0B = (1U << CS01) | (1U << CS00); // prescaler 64
}

static uint16_t get_ms(void)
{
    uint16_t value;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        value = ms_ticks;
    }
    return value;
}

int main(void)
{
    DDRB |= LED_MASK;
    PORTB &= (uint8_t)~LED_MASK;

    rotary_encoder_init();
    timer0_init_1ms();
    sei();

    uint8_t led_active = 0U;
    uint16_t led_start_ms = 0U;

    while (1) {
        const rotary_event_t event = rotary_encoder_poll();

        if (event != ROTARY_EVENT_NONE) {
            PORTB &= (uint8_t)~LED_MASK;

            switch (event) {
                case ROTARY_EVENT_DIRECTION_A:
                    PORTB |= (1U << LED_DIRECTION_A);
                    break;
                case ROTARY_EVENT_DIRECTION_B:
                    PORTB |= (1U << LED_DIRECTION_B);
                    break;
                case ROTARY_EVENT_PRESS:
                    PORTB |= (1U << LED_PRESS);
                    break;
                default:
                    break;
            }
            led_start_ms = get_ms();
            led_active = 1U;
        }

        // Auto-clear after 50 ms; never block input polling.
        if (led_active &&
            (uint16_t)(get_ms() - led_start_ms) >= LED_ON_MS) {
            PORTB &= (uint8_t)~LED_MASK;
            led_active = 0U;
        }
    }
}
