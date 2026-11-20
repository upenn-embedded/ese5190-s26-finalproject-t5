#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include "Joystick.h"
#include <util/delay.h>

#define JOYSTICK_X_INVERT   1  /* Set to 1 if moving right lowers x_raw. */
#define JOYSTICK_Y_INVERT   1  /* Lab 4: moving up increases y_raw. */
#define JOYSTICK_DEADZONE   100
#define JOYSTICK_RELEASE    60 /* Smaller return threshold prevents chatter. */

static int16_t x_center = 512, y_center = 512;
static joystick_event_t pending_event = JOYSTICK_NONE;

static uint16_t adc_convert(void)
{
    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC)) { }
    return ADC;
}

static uint16_t read_axis(uint8_t channel)
{
    ADMUX = (1 << REFS0) | channel; /* AVcc reference, right-adjusted result. */
    (void)adc_convert();
    return adc_convert();
}

static joystick_event_t update_event(int16_t dx, int16_t dy)
{
    int16_t x_distance = dx < 0 ? -dx : dx;
    int16_t y_distance = dy < 0 ? -dy : dy;

    if (pending_event != JOYSTICK_NONE) {
        if (x_distance <= JOYSTICK_RELEASE && y_distance <= JOYSTICK_RELEASE) {
            joystick_event_t event = pending_event;
            pending_event = JOYSTICK_NONE;
            return event;
        }
    } else if (x_distance > JOYSTICK_DEADZONE || y_distance > JOYSTICK_DEADZONE) {
        /* Latch one direction for this entire movement. */
        if (x_distance >= y_distance) {
            pending_event = dx < 0 ? JOYSTICK_LEFT : JOYSTICK_RIGHT;
        } else {
            pending_event = dy < 0 ? JOYSTICK_UP : JOYSTICK_DOWN;
        }
    }

    return JOYSTICK_NONE;
}

void joystick_init(void)
{
    JOYSTICK_X_DDR &= ~(1 << JOYSTICK_X_BIT);
    JOYSTICK_Y_DDR &= ~(1 << JOYSTICK_Y_BIT);
    /* Analog inputs: no pull-ups; disable digital input buffers. */
    JOYSTICK_X_PORT &= ~(1 << JOYSTICK_X_BIT);
    JOYSTICK_Y_PORT &= ~(1 << JOYSTICK_Y_BIT);
    JOYSTICK_X_DIDR |= (1 << JOYSTICK_X_DID_BIT);
    JOYSTICK_Y_DIDR |= (1 << JOYSTICK_Y_DID_BIT);
    PRR0 &= ~(1 << PRADC);

    /* ADC clock: 16 MHz / 128 = 125 kHz; polling, single conversion. */
    ADCSRA = 0;
    ADCSRB = 0;
    ADMUX = (1 << REFS0);
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);

    uint32_t x_total = 0, y_total = 0;
    for (uint8_t i = 0; i < 32; i++) {
        x_total += read_axis(JOYSTICK_X_CHANNEL);
        y_total += read_axis(JOYSTICK_Y_CHANNEL);
        _delay_ms(2);
    }
    x_center = (int16_t)(x_total / 32);
    y_center = (int16_t)(y_total / 32);
    /* Same fallback as Lab 4 if an axis is held near an endpoint at boot. */
    if (x_center < 256 || x_center > 768) x_center = 512;
    if (y_center < 256 || y_center > 768) y_center = 512;
    pending_event = JOYSTICK_NONE;
}

joystick_event_t joystick_poll(void)
{
    int16_t dx = (int16_t)read_axis(JOYSTICK_X_CHANNEL) - x_center;
    int16_t dy = (int16_t)read_axis(JOYSTICK_Y_CHANNEL) - y_center;
    if (JOYSTICK_X_INVERT) dx = -dx;
    if (JOYSTICK_Y_INVERT) dy = -dy;

    return update_event(dx, dy);
}
