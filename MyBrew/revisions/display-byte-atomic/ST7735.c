/* Screen transport copied from lcd-test/main.c after the user confirmed
 * visible solid colors. Keep slow software SPI and GPIO backlight.
 * Changes from test: landscape for UI; RGB instead of BGR (red/blue reversed).
 * Legacy ST7735 API below lets the existing LCD_GFX/UI remain unchanged.
 */
#include "Config.h"
#include "ST7735.h"
#include <util/delay.h>
#include <avr/interrupt.h>
#define DC _BV(LCD_DC)
#define RST _BV(LCD_RST)
#define CS _BV(LCD_TFT_CS)
#define MOSI _BV(LCD_MOSI)
#define SCK _BV(LCD_SCK)
#define LCD_PINS (DC | RST | CS | MOSI | SCK)
#define LCD_POWER_PARAMETER 0xA2

/* MOSI is stable before each rising SCK edge; MSB is sent first. */
static void spi_byte(uint8_t value)
{
    /* Match the uninterrupted waveform of the successful standalone test.
     * Restore interrupts between bytes; never mask them for a frame. */
    uint8_t saved_sreg = SREG;
    cli();
    for (uint8_t bit = 0; bit < 8; ++bit) {
        if (value & 0x80) LCD_PORT |= MOSI;
        else LCD_PORT &= (uint8_t)~MOSI;
        _delay_us(2);
        LCD_PORT |= SCK;
        _delay_us(2);
        LCD_PORT &= (uint8_t)~SCK;
        value <<= 1;
    }
    SREG = saved_sreg;
}

static void command(uint8_t cmd, const uint8_t *data, uint8_t length)
{
    LCD_PORT &= (uint8_t)~(CS | DC);
    spi_byte(cmd);
    LCD_PORT |= DC;
    while (length--) spi_byte(*data++);
    LCD_PORT |= CS;
}

void lcd_init(void)
{
    /* Same GPIO/software-SPI path as the user-confirmed color test. */
    SPCR0 = 0;
    TCCR0A = 0;
    TCCR0B = 0;
    LCD_DDR |= LCD_PINS;
    LCD_LITE_DDR |= _BV(LCD_LITE);
    LCD_LITE_PORT |= _BV(LCD_LITE);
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
        {0x36, 1, {MADCTL_MY | MADCTL_MV | MADCTL_RGB}}, /* 160x128 UI, rotated 180 degrees; retain RGB. */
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


void Delay_ms(unsigned int n)
{
    while (n--) _delay_ms(1);
}
void SPI_ControllerTx_stream(uint8_t value)
{
    spi_byte(value);
}
void SPI_ControllerTx(uint8_t value)
{
    LCD_PORT &= (uint8_t)~CS;
    spi_byte(value);
    LCD_PORT |= CS;
}
void SPI_ControllerTx_16bit_stream(uint16_t value)
{
    spi_byte((uint8_t)(value >> 8));
    spi_byte((uint8_t)value);
}
void SPI_ControllerTx_16bit(uint16_t value)
{
    LCD_PORT &= (uint8_t)~CS;
    SPI_ControllerTx_16bit_stream(value);
    LCD_PORT |= CS;
}
void sendCommands(const uint8_t *cmds, uint8_t count)
{
    while (count--) {
        uint8_t cmd = *cmds++;
        uint8_t length = *cmds++;
        command(cmd, cmds, length);
        cmds += length;
        uint8_t wait = *cmds++;
        Delay_ms(wait == 255 ? 500 : wait);
    }
}
void LCD_setAddr(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1)
{
    const uint8_t columns[] = {0, x0, 0, x1};
    const uint8_t rows[] = {0, y0, 0, y1};
    command(0x2A, columns, sizeof(columns));
    command(0x2B, rows, sizeof(rows));
    command(0x2C, 0, 0);
}
void LCD_brightness(uint8_t intensity)
{
    if (intensity) LCD_LITE_PORT |= _BV(LCD_LITE);
    else LCD_LITE_PORT &= (uint8_t)~_BV(LCD_LITE);
}
void LCD_rotate(uint8_t rotation)
{
    const uint8_t modes[] = {
        MADCTL_MX | MADCTL_MY | MADCTL_RGB,
        MADCTL_MY | MADCTL_MV | MADCTL_RGB,
        MADCTL_RGB,
        MADCTL_MX | MADCTL_MV | MADCTL_RGB
    };
    uint8_t mode = modes[rotation % 4];
    command(0x36, &mode, 1);
}
