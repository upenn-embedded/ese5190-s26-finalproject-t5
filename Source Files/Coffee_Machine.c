#include "Coffee_Machine.h"

#include <stdbool.h>
#include <stdint.h>

#include "LCD.h"
#include "Joystick.h"
#include "Rotary_Encoder.h"

/* =========================================================
 * Recipe limits and adjustment steps
 * ========================================================= */

#define WATER_STEP_G    5U
#define COFFEE_STEP_G   1U
#define MILK_STEP_G     5U

#define WATER_MAX_G     300U
#define COFFEE_MAX_G    60U
#define MILK_MAX_G      300U

/* =========================================================
 * Private application data
 * ========================================================= */

/*
 * Only Coffee_Machine.c directly changes this structure.
 * LCD.c only receives a const pointer and displays it.
 */
static CoffeeUIData screen_data;

/* =========================================================
 * Confirmation functions
 * ========================================================= */

static uint8_t confirmation_bit(CoffeeUIItem item)
{
    switch (item) {
        case COFFEE_ITEM_WATER:
            return COFFEE_CONFIRMED_WATER;

        case COFFEE_ITEM_COFFEE:
            return COFFEE_CONFIRMED_COFFEE;

        case COFFEE_ITEM_MILK:
            return COFFEE_CONFIRMED_MILK;

        case COFFEE_ITEM_BREW:
        default:
            return 0U;
    }
}

static bool all_recipe_items_confirmed(void)
{
    return
        (screen_data.confirmed_mask & COFFEE_CONFIRMED_ALL)
        == COFFEE_CONFIRMED_ALL;
}

/* =========================================================
 * Recipe functions
 * ========================================================= */

static uint16_t recipe_total(void)
{
    return (uint16_t)(
        screen_data.water_g +
        screen_data.coffee_g +
        screen_data.milk_g
    );
}

static uint16_t increase_value(
    uint16_t value,
    uint16_t step,
    uint16_t maximum)
{
    if (value >= maximum) {
        return maximum;
    }

    if ((uint16_t)(maximum - value) < step) {
        return maximum;
    }

    return (uint16_t)(value + step);
}

static uint16_t decrease_value(
    uint16_t value,
    uint16_t step)
{
    if (value < step) {
        return 0U;
    }

    return (uint16_t)(value - step);
}

static void adjust_selected_value(bool increase)
{
    uint8_t bit;

    bit = confirmation_bit(screen_data.selected_item);

    switch (screen_data.selected_item) {
        case COFFEE_ITEM_WATER:
            if (increase) {
                screen_data.water_g =
                    increase_value(
                        screen_data.water_g,
                        WATER_STEP_G,
                        WATER_MAX_G
                    );
            } else {
                screen_data.water_g =
                    decrease_value(
                        screen_data.water_g,
                        WATER_STEP_G
                    );
            }
            break;

        case COFFEE_ITEM_COFFEE:
            if (increase) {
                screen_data.coffee_g =
                    increase_value(
                        screen_data.coffee_g,
                        COFFEE_STEP_G,
                        COFFEE_MAX_G
                    );
            } else {
                screen_data.coffee_g =
                    decrease_value(
                        screen_data.coffee_g,
                        COFFEE_STEP_G
                    );
            }
            break;

        case COFFEE_ITEM_MILK:
            if (increase) {
                screen_data.milk_g =
                    increase_value(
                        screen_data.milk_g,
                        MILK_STEP_G,
                        MILK_MAX_G
                    );
            } else {
                screen_data.milk_g =
                    decrease_value(
                        screen_data.milk_g,
                        MILK_STEP_G
                    );
            }
            break;

        case COFFEE_ITEM_BREW:
        default:
            return;
    }

    /*
     * Changing a confirmed value makes it unconfirmed.
     */
    screen_data.confirmed_mask &= (uint8_t)~bit;
}

static bool recipe_is_valid(void)
{
    if (!all_recipe_items_confirmed()) {
        return false;
    }

    if (recipe_total() == 0U) {
        return false;
    }

    /*
     * Add these checks later:
     *
     * if (!HX711_IsCupPresent()) {
     *     return false;
     * }
     *
     * if (!Temperature_IsSafe()) {
     *     return false;
     * }
     *
     * if (!Safety_SensorsValid()) {
     *     return false;
     * }
     */

    return true;
}

/* =========================================================
 * Menu navigation
 * ========================================================= */

static void move_selection_left(void)
{
    switch (screen_data.selected_item) {
        case COFFEE_ITEM_WATER:
            /* Water is the leftmost item. */
            break;

        case COFFEE_ITEM_COFFEE:
            screen_data.selected_item =
                COFFEE_ITEM_WATER;
            break;

        case COFFEE_ITEM_MILK:
            screen_data.selected_item =
                COFFEE_ITEM_COFFEE;
            break;

        case COFFEE_ITEM_BREW:
        default:
            /* LEFT does nothing on Brew. */
            break;
    }
}

static void move_selection_right(void)
{
    switch (screen_data.selected_item) {
        case COFFEE_ITEM_WATER:
            screen_data.selected_item =
                COFFEE_ITEM_COFFEE;
            break;

        case COFFEE_ITEM_COFFEE:
            screen_data.selected_item =
                COFFEE_ITEM_MILK;
            break;

        case COFFEE_ITEM_MILK:
            /* Milk is the rightmost item. */
            break;

        case COFFEE_ITEM_BREW:
        default:
            /* RIGHT does nothing on Brew. */
            break;
    }
}

static void enter_editing_mode(void)
{
    if (screen_data.selected_item != COFFEE_ITEM_BREW) {
        screen_data.editing = 1U;
    }
}

static void confirm_current_value(void)
{
    uint8_t bit;

    if (screen_data.selected_item == COFFEE_ITEM_BREW) {
        return;
    }

    bit = confirmation_bit(screen_data.selected_item);

    screen_data.confirmed_mask |= bit;
    screen_data.editing = 0U;
}

/* =========================================================
 * Brewing state
 * ========================================================= */

static void start_brewing(void)
{
    if (!recipe_is_valid()) {
        /*
         * Later, add an LCD error message or buzzer warning:
         *
         * Feedback_Error();
         * CoffeeUI_ShowError(UI_ERROR_RECIPE_NOT_CONFIRMED);
         */
        return;
    }

    screen_data.target_g = recipe_total();
    screen_data.dispensed_g = 0U;
    screen_data.editing = 0U;
    screen_data.stage = COFFEE_BREWING;

    /*
     * Pump control will be added later:
     *
     * Dispensing_Start(
     *     screen_data.coffee_g,
     *     screen_data.milk_g,
     *     screen_data.water_g
     * );
     */
}

/* =========================================================
 * Joystick input processing
 * ========================================================= */

static void process_joystick(
    joystick_event_t event)
{
    if (screen_data.stage != COFFEE_CONFIGURE) {
        return;
    }

    switch (event) {
        case JOYSTICK_LEFT:
            /*
             * LEFT and RIGHT are disabled while editing.
             * Press the rotary encoder to confirm and leave
             * editing mode.
             */
            if (!screen_data.editing) {
                move_selection_left();
            }
            break;

        case JOYSTICK_RIGHT:
            if (!screen_data.editing) {
                move_selection_right();
            }
            break;

        case JOYSTICK_UP:
            if (screen_data.selected_item ==
                COFFEE_ITEM_BREW) {

                /*
                 * Brew + UP returns to Water.
                 */
                screen_data.selected_item =
                    COFFEE_ITEM_WATER;

                screen_data.editing = 0U;
            } else {
                /*
                 * Water/Coffee/Milk + UP enters editing mode.
                 */
                enter_editing_mode();
            }
            break;

        case JOYSTICK_DOWN:
            if (screen_data.selected_item ==
                COFFEE_ITEM_BREW) {

                /*
                 * Brew + DOWN validates the recipe
                 * and starts preparation.
                 */
                start_brewing();
            } else {
                /*
                 * Water/Coffee/Milk + DOWN selects Brew.
                 */
                screen_data.selected_item =
                    COFFEE_ITEM_BREW;

                screen_data.editing = 0U;
            }
            break;

        case JOYSTICK_NONE:
        default:
            break;
    }
}

/* =========================================================
 * Rotary encoder input processing
 * ========================================================= */

static void process_rotary_encoder(
    rotary_event_t event)
{
    if (screen_data.stage != COFFEE_CONFIGURE) {
        return;
    }

    if (screen_data.selected_item == COFFEE_ITEM_BREW) {
        return;
    }

    /*
     * The joystick must first be moved UP to enter
     * editing mode.
     */
    if (!screen_data.editing) {
        return;
    }

    switch (event) {
        case ROTARY_EVENT_DIRECTION_A:
            adjust_selected_value(true);
            break;

        case ROTARY_EVENT_DIRECTION_B:
            adjust_selected_value(false);
            break;

        case ROTARY_EVENT_PRESS:
            confirm_current_value();
            break;

        case ROTARY_EVENT_NONE:
        default:
            break;
    }
}

/* =========================================================
 * Public application functions
 * ========================================================= */

void CoffeeMachine_Init(void)
{
    /*
     * Start directly in CONFIGURE while testing the LCD,
     * joystick, and rotary encoder.
     *
     * Change this to COFFEE_WAIT_CUP after integrating
     * the load cell.
     */
    screen_data.stage = COFFEE_CONFIGURE;

    screen_data.water_g = 0U;
    screen_data.coffee_g = 0U;
    screen_data.milk_g = 0U;

    /*
     * Temporary temperature value: 72.0 F.
     */
    screen_data.milk_temp_f10 = 720;

    screen_data.dispensed_g = 0U;
    screen_data.target_g = 0U;

    screen_data.selected_item =
        COFFEE_ITEM_WATER;

    screen_data.confirmed_mask = 0U;
    screen_data.editing = 0U;

    /*
     * Draw the initial application state.
     */
    CoffeeUI_Update(&screen_data);
}

void CoffeeMachine_Update(void)
{
    joystick_event_t joystick_event;
    rotary_event_t rotary_event;
    uint8_t screen_changed = 0U;

    joystick_event = joystick_poll();
    rotary_event = rotary_encoder_poll();

    /*
     * Process the joystick first so that a rotary event
     * acts on the most recently selected item.
     */
    if (joystick_event != JOYSTICK_NONE) {
        process_joystick(joystick_event);
        screen_changed = 1U;
    }

    if (rotary_event != ROTARY_EVENT_NONE) {
        process_rotary_encoder(rotary_event);
        screen_changed = 1U;
    }

    if (screen_changed) {
        CoffeeUI_Update(&screen_data);
    }

    /*
     * Add the remaining nonblocking modules here later:
     *
     * HX711_Update();
     * Temperature_Update();
     * Dispensing_Update();
     * Safety_Update();
     */
}