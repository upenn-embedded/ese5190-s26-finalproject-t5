#include "Config.h"

#include <avr/interrupt.h>

#include "Coffee_Machine.h"
#include "HX711.h"
#include "Joystick.h"
#include "LCD.h"
#include "Pump.h"
#include "Rotary_Encoder.h"
#include "ST7735.h"
#include "Timebase.h"
#include "Ultrasonic.h"
#include "uart.h"

int main(void)
{
    pump_init();
    uart_init();
    HX711_init();
    ultrasonic_init();
    joystick_init();
    rotary_encoder_init();

    lcd_init();
    LCD_brightness(255U);
    CoffeeUI_Init();

    timebase_init();
    sei();

    CoffeeMachine_Init();

    for (;;) {
        CoffeeMachine_Update();
    }
}
