#ifndef MYBREW_LCD_H
#define MYBREW_LCD_H
#include <stdint.h>

typedef enum {
    COFFEE_TARE = 0,
    COFFEE_WAIT_CUP,
    COFFEE_CONFIGURE,
    COFFEE_BASELINE,
    COFFEE_BREWING,
    COFFEE_READY,
    COFFEE_ERROR
} CoffeeStage;

typedef enum {
    COFFEE_ITEM_WATER = 0,
    COFFEE_ITEM_COFFEE,
    COFFEE_ITEM_MILK,
    COFFEE_ITEM_BREW
} CoffeeUIItem;

typedef struct {
    CoffeeStage stage;
    uint16_t water_g, coffee_g, milk_g;
    uint16_t dispensed_g, target_g;
    CoffeeUIItem selected_item;
    const char *message;           /* Static string; NULL selects default. */
} CoffeeUIData;

void CoffeeUI_Init(void);
void CoffeeUI_Update(const CoffeeUIData *data);

#endif
