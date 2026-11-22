/* Standalone diagnostic, adapted from the existing standalone-lcd-test/main.c.
 * Only slow software SPI, full-screen colors, GPIO backlight and blocking UART.
 * No LCD/GFX library, menu, sensor, timer or interrupt dependencies.
 * Physical pins come from ../Pins.h. Pump.c is only used to turn gates off.
 */
#define F_CPU 16000000UL
#include <avr/io.h>
#include <avr/wdt.h>
#include <util/delay.h>
#include <stdint.h>
#include "Pins.h"
#include "Pump.h"
#include "LCD.h"
#include "Timebase.h"
#include "uart.h"
#include <avr/interrupt.h>

#define DC   _BV(LCD_DC)
#define RST  _BV(LCD_RST)
#define CS   _BV(LCD_TFT_CS)
#define MOSI _BV(LCD_MOSI)
#define SCK  _BV(LCD_SCK)
#define LCD_PINS (DC | RST | CS | MOSI | SCK)
#ifndef LCD_POWER_PARAMETER
#define LCD_POWER_PARAMETER 0xA2
#endif

static void uart_char(char c)
{
    while (!(UCSR0A & _BV(UDRE0))) { }
    UDR0 = c;
}

static void uart_text(const char *s)
{
    while (*s) uart_char(*s++);
}

static void uart_hex(uint8_t value)
{
    const char digits[] = "0123456789ABCDEF";
    uart_char(digits[value >> 4]);
    uart_char(digits[value & 15]);
}
static void check_pins(void)
{
    const uint8_t masks[] = {DC, RST, CS, MOSI, SCK};
    /* All other signals become pulled-up inputs, so a short cannot cause
     * two output drivers to fight. Pull one signal LOW at a time. */
    LCD_DDR &= (uint8_t)~LCD_PINS;
    LCD_PORT |= LCD_PINS;
    _delay_ms(2);
    uart_text("PULLUP baseline="); uart_hex(LCD_INPUT & LCD_PINS);
    uart_text(" expected=2F\r\n");
    for (uint8_t i = 0; i < 5; ++i) {
        LCD_PORT &= (uint8_t)~masks[i];
        LCD_DDR |= masks[i];
        _delay_ms(2);
        uart_text("LOW mask="); uart_hex(masks[i]);
        uart_text(" read="); uart_hex(LCD_INPUT & LCD_PINS);
        uart_text(" expected="); uart_hex(LCD_PINS & (uint8_t)~masks[i]);
        uart_text("\r\n");
        LCD_DDR &= (uint8_t)~masks[i];
        LCD_PORT |= masks[i];
        _delay_ms(2);
    }
    LCD_DDR |= LCD_PINS;
}

/* MOSI is stable before each rising SCK edge; MSB is sent first. */
static void spi_byte(uint8_t value)
{
    for (uint8_t bit = 0; bit < 8; ++bit) {
        if (value & 0x80) LCD_PORT |= MOSI;
        else LCD_PORT &= (uint8_t)~MOSI;
        _delay_us(2);
        LCD_PORT |= SCK;
        _delay_us(2);
        LCD_PORT &= (uint8_t)~SCK;
        value <<= 1;
    }

}

static void command(uint8_t cmd, const uint8_t *data, uint8_t length)
{
    LCD_PORT &= (uint8_t)~(CS | DC);
    spi_byte(cmd);
    LCD_PORT |= DC;
    while (length--) spi_byte(*data++);
    LCD_PORT |= CS;
}

static void diagnostic_lcd_init(void)
{
    LCD_PORT |= CS | RST;
    LCD_PORT &= (uint8_t)~SCK;
    _delay_ms(20);
    LCD_PORT &= (uint8_t)~RST;
    _delay_ms(50);
    LCD_PORT |= RST;
    _delay_ms(150);
    command(0x01, 0, 0); /* Software reset. */
    _delay_ms(150);
    command(0x11, 0, 0); /* Exit sleep. */
    _delay_ms(500);

    /* ST7735R frame, power, gamma and RGB565 settings. */
    static const struct {
        uint8_t cmd, length, data[16];
    } settings[] = {
        {0xB1, 3, {0x01, 0x2C, 0x2D}},
        {0xB2, 3, {0x01, 0x2C, 0x2D}},
        {0xB3, 6, {0x01, 0x2C, 0x2D, 0x01, 0x2C, 0x2D}},
        {0xB4, 1, {0x07}},
        {0xC0, 3, {LCD_POWER_PARAMETER, 0x02, 0x84}},
        {0xC1, 1, {0xC5}},
        {0xC2, 2, {0x0A, 0x00}},
        {0xC3, 2, {0x8A, 0x2A}},
        {0xC4, 2, {0x8A, 0xEE}},
        {0xC5, 1, {0x0E}},
        {0xE0, 16, {0x02,0x1C,0x07,0x12,0x37,0x32,0x29,0x2D,
                     0x29,0x25,0x2B,0x39,0x00,0x01,0x03,0x10}},
        {0xE1, 16, {0x03,0x1D,0x07,0x06,0x2E,0x2C,0x29,0x2D,
                     0x2E,0x2E,0x37,0x3F,0x00,0x00,0x02,0x10}},
        {0x36, 1, {0xA0}}, /* MY|MV, RGB: flipped landscape. */
        {0x3A, 1, {0x05}}  /* 16-bit color. */
    };
    for (uint8_t i = 0; i < sizeof(settings) / sizeof(settings[0]); ++i) {
        command(settings[i].cmd, settings[i].data, settings[i].length);
    }
    command(0x20, 0, 0); /* Inversion off. */
    command(0x13, 0, 0); /* Normal display mode. */
    _delay_ms(10);
    command(0x29, 0, 0); /* Display on. */
    _delay_ms(100);
    LCD_PORT |= CS;
}


/* Existing UI uses these ST7735 API wrappers; transport above is unchanged. */
void SPI_ControllerTx_stream(uint8_t v) { spi_byte(v); }
void SPI_ControllerTx_16bit_stream(uint16_t v) { spi_byte(v >> 8); spi_byte(v); }
void SPI_ControllerTx_16bit(uint16_t v)
{
    LCD_PORT &= (uint8_t)~CS;
    SPI_ControllerTx_16bit_stream(v);
    LCD_PORT |= CS;
}
void LCD_setAddr(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1)
{
    const uint8_t columns[] = {0, x0, 0, x1};
    const uint8_t rows[] = {0, y0, 0, y1};
    command(0x2A, columns, 4);
    command(0x2B, rows, 4);
    command(0x2C, 0, 0);
}
static void wait_second(void) { _delay_ms(1000); }
int main(void)
{
    pump_init();
    MCUSR = 0;
    wdt_disable();
    UBRR0 = 103;
    UCSR0A = 0;
    UCSR0B = _BV(TXEN0);
    UCSR0C = _BV(UCSZ01) | _BV(UCSZ00);
    SPCR0 = 0;
    TCCR0A = TCCR0B = 0;
    LCD_DDR |= LCD_PINS;
    LCD_LITE_DDR |= _BV(LCD_LITE);
    LCD_LITE_PORT |= _BV(LCD_LITE);
    check_pins();
    diagnostic_lcd_init();
    uart_init();
    timebase_init();
    sei();
    uart_write_line("MENU TEST - TIMER2 + UART IRQ - PUMPS OFF\r\n");
    CoffeeUIData d = { .water_g=20, .coffee_g=10, .milk_g=20, .milk_temp_f10=720 };
    for (;;) {
        d.stage = COFFEE_WAIT_CUP;
        d.selected_item = COFFEE_ITEM_WATER;
        d.water_g = 20;
        uart_write_line("UI WAIT_CUP\r\n");
        CoffeeUI_Update(&d);
        for (uint8_t n=0;n<3;n++) wait_second();
        d.stage = COFFEE_CONFIGURE;
        d.editing = 1;
        uart_write_line("UI CONFIGURE water=21..25\r\n");
        for (uint8_t n=0;n<5;n++) {
            d.water_g++;
            CoffeeUI_Update(&d);
            wait_second();
        }
        d.stage = COFFEE_READY;
        d.editing = 0;
        uart_write_line("UI READY\r\n");
        CoffeeUI_Update(&d);
        for (uint8_t n=0;n<3;n++) wait_second();
    }
}
