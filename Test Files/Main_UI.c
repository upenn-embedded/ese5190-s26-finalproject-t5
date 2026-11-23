/* LCD + joystick + rotary encoder integration test (ATmega328PB, 16 MHz).
 * Build with LCD.c, Joystick.c, Rotary_Encoder.c, ST7735.c and LCD_GFX.c.
 * Add Header Files/ and Lib/ to the include paths. This is the only main();
 * exclude Coffee_Machine.c, Joystick_test.c and the other Main_*.c files.
 * No pumps or sensors are needed. Keep the joystick centered at startup.
 *
 * Joystick: LEFT/RIGHT selects Water/Coffee/Milk; DOWN selects Brew;
 *           UP returns from Brew to Water, or highlights a value for editing.
 *           Return to center after each movement to generate an event.
 * Encoder:  CW/CCW increases/decreases the selected value (also enters edit).
 *           PRESS confirms a value; on Brew, confirms the recipe and starts.
 *           Individual value confirmations are optional; zero total cannot brew.
 * Recipe:   1 g per step; Water + Coffee + Milk must not exceed 100 g.
 *
 * Cycle: Place the Cup (1 s) -> configure -> Brewing (2 s)
 *        -> Take your cup (2 s) -> reset recipe and repeat.
 */
#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include <avr/io.h>
#include "ST7735.h"
#include "LCD.h"
#include "Joystick.h"
#include "Rotary_Encoder.h"

/* Timer1 runs freely at 15625 ticks/s; LCD backlight uses steady GPIO.
 * Each timed stage is shorter than Timer1's 4.19 s overflow period.
 */
#define TICKS_PER_SECOND (F_CPU / 1024UL)
#define BREW_TICKS       (2UL * TICKS_PER_SECOND)
#define RECIPE_MAX_G     100U

static CoffeeUIData screen;

static void enter_stage(CoffeeStage stage)
{
    screen.stage = stage;
    CoffeeUI_Update(&screen);
    TCNT1 = 0; /* Start timing once the new stage is visible. */
}

static void reset_cycle(void)
{
    screen = (CoffeeUIData){
        .water_g = 40,
        .coffee_g = 10,
        .milk_g = 30,        /* Initial recipe: 80 g, leaving 20 g to adjust. */
        .milk_temp_f10 = 720, /* Fixed test temperature: 72.0 F. */
        .selected_item = COFFEE_ITEM_WATER
    };
    enter_stage(COFFEE_WAIT_CUP);
}

static void handle_joystick(joystick_event_t event)
{
    switch (event) {
    case JOYSTICK_LEFT:
        if (screen.selected_item > COFFEE_ITEM_WATER &&
            screen.selected_item < COFFEE_ITEM_BREW) {
            screen.selected_item--;
            screen.editing = 0;
        }
        break;
    case JOYSTICK_RIGHT:
        if (screen.selected_item < COFFEE_ITEM_MILK) {
            screen.selected_item++;
            screen.editing = 0;
        }
        break;
    case JOYSTICK_UP:
        if (screen.selected_item == COFFEE_ITEM_BREW) {
            screen.selected_item = COFFEE_ITEM_WATER;
            screen.editing = 0;
        } else {
            screen.editing = 1;
        }
        break;
    case JOYSTICK_DOWN:
        screen.selected_item = COFFEE_ITEM_BREW;
        screen.editing = 0;
        break;
    default:
        break;
    }
}

static void handle_encoder(rotary_event_t event)
{
    if (event == ROTARY_EVENT_NONE) return;

    if (screen.selected_item == COFFEE_ITEM_BREW) {
        if (event == ROTARY_EVENT_PRESS) {
            screen.target_g = screen.water_g + screen.coffee_g + screen.milk_g;
            if (screen.target_g == 0 || screen.target_g > RECIPE_MAX_G) return;
            screen.confirmed_mask = COFFEE_CONFIRMED_ALL;
            screen.editing = 0;
            screen.dispensed_g = 0;
            enter_stage(COFFEE_BREWING);
        }
        return; /* Rotation on Brew does nothing. */
    }

    /* Item enum order matches the confirmation bits in LCD.h. */
    uint8_t bit = (uint8_t)(1U << screen.selected_item);
    if (event == ROTARY_EVENT_PRESS) {
        screen.confirmed_mask |= bit;
        screen.editing = 0;
        return;
    }

    uint16_t *value;
    switch (screen.selected_item) {
    case COFFEE_ITEM_WATER:
        value = &screen.water_g;
        break;
    case COFFEE_ITEM_COFFEE:
        value = &screen.coffee_g;
        break;
    case COFFEE_ITEM_MILK:
        value = &screen.milk_g;
        break;
    default:
        return;
    }

    /* All ingredients share the same capacity; each turn changes only 1 g. */
    uint16_t total = screen.water_g + screen.coffee_g + screen.milk_g;
    if (event == ROTARY_EVENT_CW) {
        if (total >= RECIPE_MAX_G) return;
        ++*value;
    } else if (event == ROTARY_EVENT_CCW) {
        if (*value == 0) return;
        --*value;
    } else {
        return;
    }
    screen.confirmed_mask &= (uint8_t)~bit;
    screen.editing = 1;
}

int main(void)
{
    lcd_init();
    LCD_brightness(220);
    CoffeeUI_Init();
    joystick_init();
    rotary_encoder_init();

    TCCR1A = 0;
    TCCR1B = (1 << CS12) | (1 << CS10); /* Normal mode, clock / 1024. */
    TIMSK1 = 0;                       /* No interrupts needed. */
    reset_cycle();

    while (1) {
        /* Poll even outside configuration, discarding inactive-stage inputs. */
        rotary_event_t rotary = rotary_encoder_poll();
        joystick_event_t joystick = joystick_poll();
        uint16_t elapsed = TCNT1;

        switch (screen.stage) {
        case COFFEE_WAIT_CUP:
            if (elapsed >= TICKS_PER_SECOND) {
                enter_stage(COFFEE_CONFIGURE); /* Simulate cup detected. */
            }
            break;
        case COFFEE_CONFIGURE:
            handle_joystick(joystick);
            handle_encoder(rotary);
            if (joystick != JOYSTICK_NONE || rotary != ROTARY_EVENT_NONE) {
                CoffeeUI_Update(&screen);
            }
            break;
        case COFFEE_BREWING:
            if (elapsed >= BREW_TICKS) {
                screen.dispensed_g = screen.target_g;
                enter_stage(COFFEE_READY);
            } else {
                /* Twenty progress steps over two seconds; no blocking delays. */
                uint8_t step = (uint8_t)((uint32_t)elapsed * 20UL / BREW_TICKS);
                uint16_t grams = (uint16_t)((uint32_t)screen.target_g * step / 20U);
                if (grams != screen.dispensed_g) {
                    screen.dispensed_g = grams;
                    CoffeeUI_Update(&screen);
                }
            }
            break;
        case COFFEE_READY:
            if (elapsed >= 2UL * TICKS_PER_SECOND) reset_cycle();
            break;
        default:
            /* This legacy UI-only test does not simulate the new
             * TARE, BASELINE, or ERROR hardware states. */
            reset_cycle();
            break;
        }
    }
}
