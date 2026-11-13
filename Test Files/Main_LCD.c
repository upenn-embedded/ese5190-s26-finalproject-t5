/*
 * ISOLATED SCREEN TEST ONLY: No real sensors, pumps, switches, or brewing
 * control. Use this as a hardware display check; it is NOT final project firmware.
 * Build this as the only main() in your MPLAB X test configuration.
 */
#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include <stdint.h>
#include <util/delay.h>
#include "ST7735.h"
#include "coffee_ui.h"

static void pause_ms(uint16_t ms)
{
    while (ms >= 10) {
        _delay_ms(10);
        ms -= 10;
    }
    while (ms--) _delay_ms(1);
}

int main(void)
{
    CoffeeUIData screen = {0};
    static const uint16_t progress_points[] = {0, 1, 25, 80, 104, 156, 207, 208, 225};
    uint8_t i;

    lcd_init();                  /* init() already selects landscape rotation 3 */
    LCD_brightness(220);        /* PB/SPI pins are handled by existing driver */
    CoffeeUI_Init();

    for (;;) {
        /* STAGE 1: Await cup. Temperature updates even in this stage. */
        screen.stage = COFFEE_WAIT_CUP;
        screen.water_g = 0;
        screen.coffee_g = 0;
        screen.milk_g = 0;
        screen.milk_temp_f10 = 720;  /* 72.0 F */
        screen.dispensed_g = 0;
        screen.target_g = 0;
        CoffeeUI_Update(&screen);
        pause_ms(1300);
        screen.milk_temp_f10 = 735;
        CoffeeUI_Update(&screen);
        pause_ms(700);

        /* STAGE 2: Configure recipe, including live updates from a knob. */
        screen.stage = COFFEE_CONFIGURE;
        CoffeeUI_Update(&screen);
        pause_ms(700);
        screen.water_g = 120;
        CoffeeUI_Update(&screen);
        pause_ms(650);
        screen.coffee_g = 18;
        CoffeeUI_Update(&screen);
        pause_ms(650);
        screen.milk_g = 70;
        screen.milk_temp_f10 = 760;
        CoffeeUI_Update(&screen);  /* Total automatically becomes 208 g */
        pause_ms(1100);

        /* STAGE 3: Simulate dispensing. 0%, partial, 100%, and >100%. */
        screen.stage = COFFEE_BREWING;
        screen.target_g = 208;
        for (i = 0; i < sizeof(progress_points)/sizeof(progress_points[0]); ++i) {
            screen.dispensed_g = progress_points[i];
            screen.milk_temp_f10 = (int16_t)(820 + 70 * i);
            CoffeeUI_Update(&screen);
            pause_ms(520);
        }

        /* Edge case: bad/missing target mass; should show 0%, not divide by 0. */
        screen.target_g = 0;
        CoffeeUI_Update(&screen);
        pause_ms(900);

        /* STAGE 4: Complete. Progress fixed at 100%, show collection prompt. */
        screen.stage = COFFEE_READY;
        screen.target_g = 208;
        screen.dispensed_g = 208;
        screen.milk_temp_f10 = 1445; /* 144.5 F */
        CoffeeUI_Update(&screen);
        pause_ms(2200);

        /* Return to STAGE 1 to repeat the full demonstration. */
    }
}
