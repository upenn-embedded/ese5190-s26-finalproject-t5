#include <avr/interrupt.h>
#include <stdio.h>

#include "HX711.h"
#include "LCD_GFX.h"
#include "Pump.h"
#include "ST7735.h"
#include "Timebase.h"
#include "uart.h"

#define DISPLAY_PERIOD_MS 1000UL

/* HX711 的有符号 24 位原始值（含负号）最多占 8 格。 */
static void draw_raw_value(int32_t raw, bool have_sample)
{
    char value[9] = " NO DATA";
    if (have_sample) {
        snprintf(value, sizeof(value), "%8ld", (long)raw);
    }

    /* 固定宽度覆盖旧数字，长度变化时也不会留下旧字符。 */
    LCD_drawString(56, 64, value, WHITE, BLACK);
}

int main(void)
{
    pump_init();
    uart_init(); /* 当前 LCD 驱动的开机检查使用 UART。 */
    HX711_init();
    lcd_init();
    LCD_brightness(255);
    timebase_init();
    sei();

    LCD_setScreen(BLACK);
    LCD_drawString(53, 40, "HX711 RAW", WHITE, BLACK);

    int32_t raw = 0;
    bool have_sample = HX711_read(&raw);
    draw_raw_value(raw, have_sample);
    have_sample = false;
    uint32_t refreshed_at = millis();

    for (;;) {
        /* 随时读取准备好的新样本，每秒只显示最新的一笔。 */
        if (HX711_read(&raw)) {
            have_sample = true;
        }

        uint32_t now = millis();
        if (now - refreshed_at >= DISPLAY_PERIOD_MS) {
            refreshed_at = now;
            draw_raw_value(raw, have_sample);
            have_sample = false;
        }
    }
}
