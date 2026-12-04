#include "Config.h"
#include <avr/interrupt.h>
#include "Pump.h"
#include "Buzzer.h"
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
    pump_init();              /* Pumps OFF before anything else. */
    buzzer_init();
    uart_init();
    HX711_init();
    ultrasonic_init();
    joystick_init();          /* Do not touch joystick during calibration. */
    rotary_encoder_init();
    lcd_init();
    LCD_brightness(LCD_ON_BRIGHTNESS);
    timebase_init();
    sei();

    CoffeeMachine_Init();
    for (;;) {
        CoffeeMachine_Update();
    }
}
