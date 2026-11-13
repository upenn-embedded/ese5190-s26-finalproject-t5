/*
 * LCD_GFX.h
 *
 * Created: 9/20/2021 6:54:37 PM
 *  Author: You
 */ 

#include <avr/io.h>
#include "ASCII_LUT.h"

#ifndef LCD_GFX_H_
#define LCD_GFX_H_

// colors
#define	BLACK     0x0000
#define WHITE     0xFFFF
#define	BLUE      0x001F
#define	RED       0xF800
#define	GREEN     0x07E0
#define CYAN      0x07FF
#define MAGENTA   0xF81F
#define YELLOW    0xFFE0


uint16_t rgb565(uint8_t red, uint8_t green, uint8_t blue);

// draw one pixel
void LCD_drawPixel(uint8_t x, uint8_t y, uint16_t color);

void LCD_drawChar(uint8_t x, uint8_t y, uint16_t character, uint16_t fColor, uint16_t bColor);

void LCD_drawCircle(int16_t x0, int16_t y0, uint8_t radius,uint16_t color);

void LCD_drawLine(short x0,short y0,short x1,short y1,uint16_t c);

void LCD_drawBlock(int16_t x0, int16_t y0, int16_t x1, int16_t y1,uint16_t color);

// fill the screen with one color
void LCD_setScreen(uint16_t color);

void LCD_drawString(uint8_t x, uint8_t y, const char* str, uint16_t fg, uint16_t bg);

/* Move shapes on a SOLID background; overlapping other objects need restoration.
 * Shared old/new pixels keep their color, but are still transmitted.
 * Equal circle centers draw the circle; equal block positions do no work.
 */
void LCD_moveCircle(int16_t old_x, int16_t old_y, int16_t new_x, int16_t new_y,
                    uint8_t radius, uint16_t color, uint16_t background);
void LCD_moveBlock(int16_t old_x, int16_t old_y, int16_t new_x, int16_t new_y,
                   uint8_t width, uint8_t height, uint16_t color, uint16_t background);

#endif /* LCD_GFX_H_ */