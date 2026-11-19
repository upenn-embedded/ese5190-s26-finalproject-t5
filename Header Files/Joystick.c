#include "Joystick.h"

#include <avr/io.h>
#include <stdint.h>

/* ADC channel assignment */
#define JOYSTICK_X_CHANNEL  0U  /* PC0 / ADC0 */
#define JOYSTICK_Y_CHANNEL  1U  /* PC1 / ADC1 */

/*
 * Typical ADC values:
 *
 * Full negative direction: approximately 0
 * Center:                  approximately 512
 * Full positive direction: approximately 1023
 */

/* Direction detection thresholds */
#define JOYSTICK_LOW_THRESHOLD   300U
#define JOYSTICK_HIGH_THRESHOLD  700U

/*
 * The joystick must return to this range before another
 * direction event can be generated.
 */
#define JOYSTICK_NEUTRAL_LOW     400U
#define JOYSTICK_NEUTRAL_HIGH    624U

#define JOYSTICK_CENTER          512

/*
 * Direction mapping for the actual joystick orientation:
 *
 * Physical UP    -> X axis low
 * Physical DOWN  -> X axis high
 * Physical RIGHT -> Y axis low
 * Physical LEFT  -> Y axis high
 */
#define X_LOW_EVENT   JOYSTICK_UP
#define X_HIGH_EVENT  JOYSTICK_DOWN
#define Y_LOW_EVENT   JOYSTICK_RIGHT
#define Y_HIGH_EVENT  JOYSTICK_LEFT

/*
 * When armed is 1, the driver may generate a new event.
 * After generating an event, the joystick must return to
 * the center before the driver becomes armed again.
 */
static uint8_t joystick_armed = 1U;

static uint16_t adc_read(uint8_t channel)
{
    /*
     * REFS0 = 1:
     * Use AVCC as the ADC reference voltage.
     *
     * ADLAR = 0:
     * Use the normal 10-bit ADC result.
     */
    ADMUX = (1U << REFS0) | (channel & 0x0FU);

    /*
     * Start ADC conversion.
     */
    ADCSRA |= (1U << ADSC);

    /*
     * Wait until the conversion is complete.
     * One conversion takes roughly 104 us with a 125 kHz ADC clock.
     */
    while (ADCSRA & (1U << ADSC)) {
    }

    return ADC;
}

static uint16_t absolute_difference(int16_t value)
{
    if (value < 0) {
        return (uint16_t)(-value);
    }

    return (uint16_t)value;
}

void joystick_init(void)
{
    /*
     * PC0 and PC1 are inputs.
     */
    DDRC &= (uint8_t)~(
        (1U << DDC0) |
        (1U << DDC1)
    );

    /*
     * Disable internal pull-up resistors because the joystick
     * provides analog voltages.
     */
    PORTC &= (uint8_t)~(
        (1U << PORTC0) |
        (1U << PORTC1)
    );

    /*
     * Disable the digital input buffers on ADC0 and ADC1.
     * This reduces power consumption and digital noise.
     */
    DIDR0 |=
        (1U << ADC0D) |
        (1U << ADC1D);

    /*
     * Enable the ADC.
     *
     * Prescaler = 128:
     * 16 MHz / 128 = 125 kHz ADC clock.
     */
    ADCSRA =
        (1U << ADEN)  |
        (1U << ADPS2) |
        (1U << ADPS1) |
        (1U << ADPS0);

    /*
     * Perform initial conversions so the ADC settles.
     */
    (void)adc_read(JOYSTICK_X_CHANNEL);
    (void)adc_read(JOYSTICK_Y_CHANNEL);

    joystick_armed = 1U;
}

uint16_t joystick_read_x(void)
{
    return adc_read(JOYSTICK_X_CHANNEL);
}

uint16_t joystick_read_y(void)
{
    return adc_read(JOYSTICK_Y_CHANNEL);
}

joystick_event_t joystick_poll(void)
{
    uint16_t x;
    uint16_t y;

    int16_t x_difference;
    int16_t y_difference;

    uint16_t x_distance;
    uint16_t y_distance;

    joystick_event_t event = JOYSTICK_NONE;

    x = joystick_read_x();
    y = joystick_read_y();

    /*
     * Check whether the joystick has returned to the center.
     */
    if ((x >= JOYSTICK_NEUTRAL_LOW)  &&
        (x <= JOYSTICK_NEUTRAL_HIGH) &&
        (y >= JOYSTICK_NEUTRAL_LOW)  &&
        (y <= JOYSTICK_NEUTRAL_HIGH)) {

        joystick_armed = 1U;
        return JOYSTICK_NONE;
    }

    /*
     * Do not generate repeated events while the joystick
     * remains held in one direction.
     */
    if (!joystick_armed) {
        return JOYSTICK_NONE;
    }

    x_difference = (int16_t)x - JOYSTICK_CENTER;
    y_difference = (int16_t)y - JOYSTICK_CENTER;

    x_distance = absolute_difference(x_difference);
    y_distance = absolute_difference(y_difference);

    /*
     * If the joystick is moved diagonally, select the axis
     * that is farther away from the center.
     */
    if (x_distance >= y_distance) {
        if (x <= JOYSTICK_LOW_THRESHOLD) {
            event = X_LOW_EVENT;
        } else if (x >= JOYSTICK_HIGH_THRESHOLD) {
            event = X_HIGH_EVENT;
        }
    } else {
        if (y <= JOYSTICK_LOW_THRESHOLD) {
            event = Y_LOW_EVENT;
        } else if (y >= JOYSTICK_HIGH_THRESHOLD) {
            event = Y_HIGH_EVENT;
        }
    }

    if (event != JOYSTICK_NONE) {
        joystick_armed = 0U;
    }

    return event;
}