/* Minimal LCD usage example: fixed sample data, no state cycling.
 * Build this as the only main() in the LCD test project.
 */
#include "ST7735.h"
#include "LCD.h"

int main(void)
{
    CoffeeUIData screen = {0}; // struct, see LCD.h

    /* 1. Initialize the display and draw the fixed layout. */
    lcd_init();
    LCD_brightness(220);             /* Backlight: 0 = off, nonzero = on. */
    CoffeeUI_Init();

    /* 2. Fill in the values to display. Examples below. */
    screen.stage = COFFEE_BREWING;   /* Keep one state: "Brewing". */
    screen.water_g = 120;
    screen.coffee_g = 18;
    screen.milk_g = 70;              /* Recipe total: 208 g. */
    screen.milk_temp_f10 = 720;      /* 720 means 72.0 degrees F. */
    screen.dispensed_g = 104;
    screen.target_g = 208;           /* Progress: 104 / 208 = 50%. */

    /* 3. Pass the structure's address to refresh the display. */
    CoffeeUI_Update(&screen);

    while (1) {
        /* To refresh later, change screen fields and call
         * CoffeeUI_Update(&screen) again. This example holds the display.
         */
    }
}
