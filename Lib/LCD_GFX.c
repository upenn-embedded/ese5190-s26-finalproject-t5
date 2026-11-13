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

/******************************************************************************
* LAB 4 TO DO. COMPLETE THE FUNCTIONS BELOW.
* You are free to create and add any additional files, libraries, and/or
*  helper function. All code must be authentically yours.
******************************************************************************/

/**************************************************************************//**
* @fn			void LCD_drawCircle(int16_t x0, int16_t y0, uint8_t radius,uint16_t color)
* @brief		Draw a filled colored circle of set radius at coordinates
* @note
*****************************************************************************/
void LCD_drawCircle(int16_t x0, int16_t y0, uint8_t radius,uint16_t color)
{
	int16_t dx = radius;
	int32_t radiusSquared = (int32_t)radius * radius;

	for (int16_t dy = 0; dy <= radius; dy++) {
		// x^2 + y^2 < r^2
		while ((int32_t)dx * dx + (int32_t)dy * dy > radiusSquared) {
			dx--;
		}
		LCD_drawBlock(x0 - dx,y0 + dy, x0 + dx, y0 + dy, color);
		if (dy != 0) {
		LCD_drawBlock(x0 - dx,y0 - dy, x0 + dx, y0 - dy, color);
		}
	}
}


/**************************************************************************//**
* @fn			void LCD_drawLine(short x0,short y0,short x1,short y1,uint16_t c)
* @brief		Draw a line from and to a point with a color
* @note
*****************************************************************************/
void LCD_drawLine(short x0,short y0,short x1,short y1,uint16_t c)
{
	int32_t dx = abs(x1-x0);			// x length
	int32_t dy = abs(y1-y0);			// y length
	int32_t step = dx >= dy ? dx:dy;	// max lenght as length

	if (step != 0)
	{
		int16_t error = 0;

		int16_t stepX = (x1-x0>=0)?1:-1;	// whether x y should increase or decrease
		int16_t stepY = (y1-y0>=0)?1:-1;	

		int16_t x = x0;	// initial value
		int16_t y = y0;

		for (uint8_t i = 0; i <= step; i++)	// for longer lenght
		{
			LCD_drawPixel(x, y, c);
			// dx larger
			if (dx>=dy){
				x = x + stepX;			// increase x by 1
				error = error + dy;
				if(error * 2 >= step){
					y = y + stepY;		// increase y by 1 if error is enough
					error = error - step;
				}
			}
			// dy larger
			else{
				y = y + stepY;
				error = error + dx;
				if(error * 2 >= step){
					x = x + stepX;
					error = error - step;
				}
			}
		}
	}
	else{
		LCD_drawPixel((uint8_t)x0, (uint8_t)y0, c);
	}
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

/* Move a circle on a solid background. Select one rectangle containing both
 * positions, then send its FINAL colors. Equal centers draw the initial circle.
 * Shared pixels are sent as color,
 * never erased first. Other objects inside this rectangle must be restored
 * by the caller. Signed centers allow clipping at the screen edges.
 */
void LCD_moveCircle(int16_t old_x, int16_t old_y, int16_t new_x, int16_t new_y,
                    uint8_t radius, uint16_t color, uint16_t background)
{
    int32_t left = (int32_t)(old_x < new_x ? old_x : new_x) - radius;
    int32_t right = (int32_t)(old_x > new_x ? old_x : new_x) + radius;
    int32_t top = (int32_t)(old_y < new_y ? old_y : new_y) - radius;
    int32_t bottom = (int32_t)(old_y > new_y ? old_y : new_y) + radius;
    if (left < 0) left = 0;
    if (top < 0) top = 0;
    if (right >= LCD_WIDTH) right = LCD_WIDTH - 1;
    if (bottom >= LCD_HEIGHT) bottom = LCD_HEIGHT - 1;
    if (left > right || top > bottom) return;

    LCD_setAddr(left, top, right, bottom);
    clear(LCD_PORT, LCD_TFT_CS);
    for (int16_t y = top; y <= bottom; y++) {
        for (int16_t x = left; x <= right; x++) {
            int32_t dx = (int32_t)x - new_x, dy = (int32_t)y - new_y;
            uint8_t inside = dx >= -(int16_t)radius && dx <= radius &&
                             dy >= -(int16_t)radius && dy <= radius &&
                             dx * dx + dy * dy <= (int32_t)radius * radius;
            SPI_ControllerTx_16bit_stream(inside ? color : background);
        }
    }
    set(LCD_PORT, LCD_TFT_CS);
}

/* Same-size rectangle at old/new positions, with one continuous transfer. */
void LCD_moveBlock(int16_t old_x, int16_t old_y, int16_t new_x, int16_t new_y,
                   uint8_t width, uint8_t height, uint16_t color, uint16_t background)
{
    if (!width || !height || (old_x == new_x && old_y == new_y)) return;
    int32_t left = old_x < new_x ? old_x : new_x;
    int32_t right = (int32_t)(old_x > new_x ? old_x : new_x) + width - 1;
    int32_t top = old_y < new_y ? old_y : new_y;
    int32_t bottom = (int32_t)(old_y > new_y ? old_y : new_y) + height - 1;
    if (left < 0) left = 0;
    if (top < 0) top = 0;
    if (right >= LCD_WIDTH) right = LCD_WIDTH - 1;
    if (bottom >= LCD_HEIGHT) bottom = LCD_HEIGHT - 1;
    if (left > right || top > bottom) return;

    LCD_setAddr(left, top, right, bottom);
    clear(LCD_PORT, LCD_TFT_CS);
    for (int16_t y = top; y <= bottom; y++) {
        for (int16_t x = left; x <= right; x++) {
            uint8_t inside = x >= new_x && x < (int32_t)new_x + width &&
                             y >= new_y && y < (int32_t)new_y + height;
            SPI_ControllerTx_16bit_stream(inside ? color : background);
        }
    }
    set(LCD_PORT, LCD_TFT_CS);
}
