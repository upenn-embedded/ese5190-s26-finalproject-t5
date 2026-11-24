/**************************************************************************//**
* @file        ST7735.c
* @brief       ST7735R LCD driver for MyBrew
*****************************************************************************/

#include "Config.h"
#include <util/delay.h>
#include "ST7735.h"

#define LCD_PINS (_BV(LCD_DC) | _BV(LCD_RST) | _BV(LCD_TFT_CS) | \
	_BV(LCD_MOSI) | _BV(LCD_SCK))

#ifndef LCD_POWER_PARAMETER
#define LCD_POWER_PARAMETER 0xA2
#endif

/******************************************************************************
* Local Functions
******************************************************************************/

/**************************************************************************//**
* @brief       Set up LCD GPIO, backlight PWM and hardware reset
*****************************************************************************/
static void lcd_pin_init(void)
{
	set(LCD_PORT, LCD_TFT_CS);
	clear(LCD_PORT, LCD_RST);
	clear(LCD_PORT, LCD_SCK);
	LCD_DDR |= LCD_PINS;

	// Fast PWM on OC0A (PD6), 244 Hz with the 16 MHz clock and prescaler 256.
	clear(LCD_LITE_PORT, LCD_LITE);
	set(LCD_LITE_DDR, LCD_LITE);
	TCCR0A = _BV(COM0A1) | _BV(WGM01) | _BV(WGM00);
	OCR0A = 127;
	TCCR0B = _BV(CS02);

	_delay_ms(50);
	set(LCD_PORT, LCD_RST);
}

/**************************************************************************//**
* @brief       Initialize SPI0 as a mode 0 controller at F_CPU / 2
*****************************************************************************/
static void SPI_Controller_Init(void)
{
	SPCR0 = _BV(SPE) | _BV(MSTR);
	SPSR0 = _BV(SPI2X);
}

/******************************************************************************
* Global Functions
******************************************************************************/

void Delay_ms(unsigned int n)
{
	while (n--) {
		_delay_ms(1);
	}
}

void SPI_ControllerTx(uint8_t data)
{
	clear(LCD_PORT, LCD_TFT_CS);
	SPI_ControllerTx_stream(data);
	set(LCD_PORT, LCD_TFT_CS);
}

/**************************************************************************//**
* @brief       Send a byte without changing CS or D/C
*****************************************************************************/
void SPI_ControllerTx_stream(uint8_t data)
{
	SPDR0 = data;
	while (!(SPSR0 & _BV(SPIF))) {
	}
	(void)SPDR0; // Discard the received byte and clear the completion flag.
}

void SPI_ControllerTx_16bit(uint16_t data)
{
	clear(LCD_PORT, LCD_TFT_CS);
	SPI_ControllerTx_16bit_stream(data);
	set(LCD_PORT, LCD_TFT_CS);
}

void SPI_ControllerTx_16bit_stream(uint16_t data)
{
	SPI_ControllerTx_stream((uint8_t)(data >> 8));
	SPI_ControllerTx_stream((uint8_t)data);
}

/**************************************************************************//**
* @brief       Initialize the display in MyBrew's mounted landscape orientation
*****************************************************************************/
void lcd_init(void)
{
	static const uint8_t ST7735_cmds[] =
	{
		ST7735_SWRESET, 0, 150,
		ST7735_SLPOUT, 0, 255,
		ST7735_FRMCTR1, 3, 0x01, 0x2C, 0x2D, 0,
		ST7735_FRMCTR2, 3, 0x01, 0x2C, 0x2D, 0,
		ST7735_FRMCTR3, 6, 0x01, 0x2C, 0x2D, 0x01, 0x2C, 0x2D, 0,
		ST7735_INVCTR, 1, 0x07, 0,
		ST7735_PWCTR1, 3, LCD_POWER_PARAMETER, 0x02, 0x84, 0,
		ST7735_PWCTR2, 1, 0xC5, 0,
		ST7735_PWCTR3, 2, 0x0A, 0x00, 0,
		ST7735_PWCTR4, 2, 0x8A, 0x2A, 0,
		ST7735_PWCTR5, 2, 0x8A, 0xEE, 0,
		ST7735_VMCTR1, 1, 0x0E, 0,
		ST7735_GMCTRP1, 16, 0x02, 0x1C, 0x07, 0x12, 0x37, 0x32, 0x29, 0x2D,
			0x29, 0x25, 0x2B, 0x39, 0x00, 0x01, 0x03, 0x10, 0,
		ST7735_GMCTRN1, 16, 0x03, 0x1D, 0x07, 0x06, 0x2E, 0x2C, 0x29, 0x2D,
			0x2E, 0x2E, 0x37, 0x3F, 0x00, 0x00, 0x02, 0x10, 0,
		ST7735_MADCTL, 1, MADCTL_MY | MADCTL_MV | MADCTL_RGB, 0,
		ST7735_COLMOD, 1, 0x05, 0,
		ST7735_INVOFF, 0, 0,
		ST7735_NORON, 0, 10,
		ST7735_DISPON, 0, 100
	};

	SPCR0 = 0;
	lcd_pin_init();
	SPI_Controller_Init();
	_delay_ms(5);
	sendCommands(ST7735_cmds, 19);
}

/**************************************************************************//**
* @brief       Send commands and their parameters with one CS pulse per command
*****************************************************************************/
void sendCommands(const uint8_t *cmds, uint8_t length)
{
	// Each entry contains the command, data count, data and delay in ms.
	while (length--) {
		clear(LCD_PORT, LCD_TFT_CS);
		clear(LCD_PORT, LCD_DC);
		SPI_ControllerTx_stream(*cmds++);

		uint8_t numData = *cmds++;
		set(LCD_PORT, LCD_DC);
		while (numData--) {
			SPI_ControllerTx_stream(*cmds++);
		}
		set(LCD_PORT, LCD_TFT_CS);

		uint8_t waitTime = *cmds++;
		if (waitTime) {
			Delay_ms(waitTime == 255 ? 500 : waitTime);
		}
	}
}

void LCD_setAddr(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1)
{
	const uint8_t ST7735_cmds[] =
	{
		ST7735_CASET, 4, 0, x0, 0, x1, 0,
		ST7735_RASET, 4, 0, y0, 0, y1, 0,
		ST7735_RAMWR, 0, 0
	};

	sendCommands(ST7735_cmds, 3);
}

void LCD_brightness(uint8_t intensity)
{
	OCR0A = intensity;
	// Disconnect OC0A at zero to keep the backlight fully off.
	if (intensity == 0) {
		clear(TCCR0A, COM0A1);
	} else {
		set(TCCR0A, COM0A1);
	}
}

void LCD_rotate(uint8_t r)
{
	const uint8_t modes[] =
	{
		MADCTL_MX | MADCTL_MY | MADCTL_RGB,
		MADCTL_MY | MADCTL_MV | MADCTL_RGB,
		MADCTL_RGB,
		MADCTL_MX | MADCTL_MV | MADCTL_RGB
	};
	const uint8_t ST7735_cmds[] = {ST7735_MADCTL, 1, modes[r % 4], 0};

	sendCommands(ST7735_cmds, 1);
}
