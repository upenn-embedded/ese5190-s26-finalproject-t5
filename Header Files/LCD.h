#ifndef COFFEE_UI_H_
#define COFFEE_UI_H_

#include <stdint.h>

/* =========================================================
 * Coffee-machine operating stages
 * ========================================================= */

typedef enum {
    COFFEE_TARE = 0,
    COFFEE_WAIT_CUP,
    COFFEE_CONFIGURE,
    COFFEE_BASELINE,
    COFFEE_BREWING,
    COFFEE_READY,
    COFFEE_ERROR
} CoffeeStage;

/* =========================================================
 * Selectable screen items
 * ========================================================= */

typedef enum {
    COFFEE_ITEM_WATER = 0,
    COFFEE_ITEM_COFFEE,
    COFFEE_ITEM_MILK,
    COFFEE_ITEM_BREW
} CoffeeUIItem;

/* =========================================================
 * Recipe confirmation bits
 * ========================================================= */

#define COFFEE_CONFIRMED_WATER  (1U << 0)
#define COFFEE_CONFIRMED_COFFEE (1U << 1)
#define COFFEE_CONFIRMED_MILK   (1U << 2)

#define COFFEE_CONFIRMED_ALL                \
    (COFFEE_CONFIRMED_WATER  |              \
     COFFEE_CONFIRMED_COFFEE |              \
     COFFEE_CONFIRMED_MILK)

/* =========================================================
 * Data supplied to the LCD module
 * ========================================================= */

typedef struct {
    /*
     * Current coffee-machine operating stage.
     */
    CoffeeStage stage;

    /*
     * Selected recipe values.
     */
    uint16_t water_g;
    uint16_t coffee_g;
    uint16_t milk_g;

    /*
     * Milk temperature multiplied by 10.
     * Example: 720 represents 72.0 degrees Fahrenheit.
     */
    int16_t milk_temp_f10;

    /*
     * Dispensing progress.
     */
    uint16_t dispensed_g;
    uint16_t target_g;

    /*
     * Optional short status or error message. The string must remain
     * valid until the next CoffeeUI_Update() call.
     */
    const char *message;

    /*
     * Item currently selected using the joystick.
     */
    CoffeeUIItem selected_item;

    /*
     * Bit mask indicating which recipe values have
     * been confirmed using the rotary encoder button.
     */
    uint8_t confirmed_mask;

    /*
     * 0: Navigation mode
     * 1: Editing the currently selected recipe value
     */
    uint8_t editing;

} CoffeeUIData;

/* =========================================================
 * LCD interface functions
 * ========================================================= */

/*
 * Call once after lcd_init().
 * Draws the static screen layout.
 */
void CoffeeUI_Init(void);

/*
 * Call whenever CoffeeUIData changes.
 * Only the affected screen regions should be redrawn.
 */
void CoffeeUI_Update(const CoffeeUIData *data);

#endif /* COFFEE_UI_H_ */
