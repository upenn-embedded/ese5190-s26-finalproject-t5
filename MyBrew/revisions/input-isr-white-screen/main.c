#include "Config.h"
#include <avr/interrupt.h>
#include "Pump.h"
#include "HX711.h"
#include "ST7735.h"
#include "Joystick.h"
#include "Rotary_Encoder.h"
#include "Ultrasonic.h"
#include "Timebase.h"
#include "Coffee_Machine.h"
#include "uart.h"

int main(void)
{
    pump_init(); /* Gates LOW before any lengthy LCD initialization. */
    uart_init();
    HX711_init();
    lcd_init();
    LCD_brightness(255); /* GPIO backlight on; no PWM. */
    timebase_init();
    ultrasonic_init();
    sei();
    joystick_init(); /* Leave joystick centered during startup. */
    rotary_encoder_init();
    CoffeeMachine_Init();
    for (;;) CoffeeMachine_Update();
}
