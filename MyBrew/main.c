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
    pump_init();
    uart_init();
    HX711_init();
    ultrasonic_init();
    joystick_init(); /* Leave centered during startup. */
    rotary_encoder_init();
    /* Finish all peripheral pin setup before the verified screen sequence. */
    lcd_init();
    LCD_brightness(255);
    timebase_init();
    sei();
    CoffeeMachine_Init();
    for (;;) CoffeeMachine_Update();
}
