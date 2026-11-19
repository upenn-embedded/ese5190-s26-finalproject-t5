/*
 * LCD_GFX.c
 *
 * Created: 9/20/2021 6:54:25 PM
 *  Author: You
 */ 

#include "LCD_GFX.h"
#include "ST7735.h"
#include <stdlib.h>

/******************************************************************************
* Local Functions
******************************************************************************/



/******************************************************************************
* Global Functions
******************************************************************************/

/**************************************************************************//**
* @fn			uint16_t rgb565(uint8_t red, uint8_t green, uint8_t blue)
* @brief		Convert RGB888 value to RGB565 16-bit color data
* @note
*****************************************************************************/
uint16_t rgb565(uint8_t red, uint8_t green, uint8_t blue)
{
	return ((((31*(red+4))/255)<<11) | (((63*(green+2))/255)<<5) | ((31*(blue+4))/255));
}

/**************************************************************************//**
* @fn			void LCD_drawPixel(uint8_t x, uint8_t y, uint16_t color)
* @brief		Draw a single pixel of 16-bit rgb565 color to the x & y coordinate
* @note
*****************************************************************************/
void LCD_drawPixel(uint8_t x, uint8_t y, uint16_t color) {
	LCD_setAddr(x,y,x,y);
	SPI_ControllerTx_16bit(color);
}

/**************************************************************************//**
* @fn			void LCD_drawChar(uint8_t x, uint8_t y, uint16_t character, uint16_t fColor, uint16_t bColor)
* @brief		Draw a character starting at the point with foreground and background colors
* @note
*****************************************************************************/
void LCD_drawChar(uint8_t x, uint8_t y, uint16_t character, uint16_t fColor, uint16_t bColor)
{
    if (x > LCD_WIDTH - 6 || y > LCD_HEIGHT - 8) return;
    if (character < 0x20 || character > 0x7f) character = '?';
    LCD_setAddr(x, y, x + 5, y + 7);
    clear(LCD_PORT, LCD_TFT_CS);
    for (uint8_t row = 0; row < 8; row++) {
        for (uint8_t col = 0; col < 6; col++) {
            uint8_t lit = col < 5 && ((uint8_t)ASCII[character - 0x20][col] & (1 << row));
            SPI_ControllerTx_16bit_stream(lit ? fColor : bColor);
        }
    }
    set(LCD_PORT, LCD_TFT_CS);
}


/**************************************************************************//**
* @fn			void LCD_drawBlock(int16_t x0, int16_t y0, int16_t x1, int16_t y1,uint16_t color)
* @brief		Draw a colored block at coordinates
* @note
*****************************************************************************/
void LCD_drawBlock(int16_t x0, int16_t y0, int16_t x1, int16_t y1,uint16_t color)
{
	x0 = x0 >= 0 ? x0 : 0;
	y0 = y0 >= 0 ? y0 : 0;
	x1 = x1 >= LCD_WIDTH ? LCD_WIDTH - 1 : x1;
	y1 = y1 >= LCD_HEIGHT ? LCD_HEIGHT - 1 : y1;

    /* Empty, reversed or completely off-screen rectangles write no pixels. */
    if (x0 > x1 || y0 > y1) {
        return;
    }

	uint16_t count = (uint16_t)(x1 - x0 + 1)* (y1 - y0 + 1);

    LCD_setAddr(x0, y0, x1, y1);
    clear(LCD_PORT, LCD_TFT_CS);
    while (count--) SPI_ControllerTx_16bit_stream(color);
    set(LCD_PORT, LCD_TFT_CS);
}

/**************************************************************************//**
* @fn			void LCD_setScreen(uint16_t color)
* @brief		Draw the entire screen to a color
* @note
*****************************************************************************/
void LCD_setScreen(uint16_t color) 
{
	LCD_drawBlock(0, 0, LCD_WIDTH - 1, LCD_HEIGHT - 1, color);
}

/**************************************************************************//**
* @fn			void LCD_drawString(uint8_t x, uint8_t y, const char* str, uint16_t fg, uint16_t bg)
* @brief		Draw a string starting at the point with foreground and background colors
* @note
*****************************************************************************/
void LCD_drawString(uint8_t x, uint8_t y, const char* str, uint16_t fg, uint16_t bg)
{
	while (*str != '\0' && x <= LCD_WIDTH - 6 && y <= LCD_HEIGHT - 8) {
		LCD_drawChar(x, y, *str, fg, bg);
		x += 6;  // 5 pixel columns plus 1 column of spacing
		str++;
	}
}


