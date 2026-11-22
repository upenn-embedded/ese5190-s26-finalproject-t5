/* Integrates the actual menu handlers from Test Files/Main_UI.c. */
#include "Config.h"
#include "Coffee_Machine.h"
#include "LCD.h"
#include "Joystick.h"
#include "Rotary_Encoder.h"
#include "HX711.h"
#include "Pump.h"
#include "Ultrasonic.h"
#include "Timebase.h"
#include <stdbool.h>
#include <stdio.h>
#include "uart.h"

static CoffeeUIData screen;
static uint32_t state_at, last_sample_at, sonar_at, empty_at, pump_at, settle_at;
static int32_t raw, zero_raw, brew_raw, ingredient_raw, average_sum;
static uint8_t average_count, near_count, far_count, ingredient;
static bool cup_present, near_now, empty_tracking, settling;
static uint32_t report_at;
static uint16_t distance_mm;
static bool have_raw;
static uint16_t rotary_count, press_count, joystick_count;

static const char *stage_name(CoffeeStage stage)
{
    switch (stage) {
    case COFFEE_TARE: return "TARE";
    case COFFEE_WAIT_CUP: return "WAIT_CUP";
    case COFFEE_CONFIGURE: return "CONFIGURE";
    case COFFEE_BASELINE: return "BASELINE";
    case COFFEE_BREWING: return "BREWING";
    case COFFEE_READY: return "READY";
    case COFFEE_ERROR: return "ERROR";
    default: return "UNKNOWN";
    }
}

static void report_status(void)
{
    uint32_t now = millis();
    if (now - report_at < SERIAL_REPORT_MS) return;
    char raw_text[12], distance_text[8], line[192];
    if (have_raw) snprintf(raw_text, sizeof(raw_text), "%ld", (long)raw);
    else snprintf(raw_text, sizeof(raw_text), "NA");
    if (distance_mm) snprintf(distance_text, sizeof(distance_text), "%u", (unsigned)distance_mm);
    else snprintf(distance_text, sizeof(distance_text), "NA");
    snprintf(line, sizeof(line),
             "state=%s raw=%s hx=%s distance_mm=%s rot=%u key=%u joy=%u ui=%u lcd=%u sw=%u recipe=%u/%u/%u\r\n",
             stage_name(screen.stage), raw_text,
             !have_raw ? "NO_DATA" : (now - last_sample_at > SCALE_TIMEOUT_MS ? "STALE" : "OK"),
             distance_text, rotary_count, press_count, joystick_count,
             CoffeeUI_StatusDraws(), (unsigned)CoffeeUI_LastStage(),
             (unsigned)!!(ENCODER_INPUT & (1 << ENCODER_SW_PIN)),
             screen.water_g, screen.coffee_g, screen.milk_g);
    if (uart_write_line(line)) report_at = now;
}

static void enter_stage(CoffeeStage stage)
{
    screen.stage = stage;
    screen.message = 0;
    state_at = millis();
}
static void stop_error(const char *message)
{
    pump_set_mask(PUMP_NONE);
    enter_stage(COFFEE_ERROR);
    screen.message = message;
}
static void reset_cycle(void)
{
    pump_set_mask(PUMP_NONE);
    screen = (CoffeeUIData){ .water_g = 20, .coffee_g = 10, .milk_g = 20,
                            .selected_item = COFFEE_ITEM_WATER, .milk_temp_f10 = MILK_TEMP_F10 };
    average_count = 0;
    average_sum = 0;
    empty_tracking = false;
    enter_stage(COFFEE_TARE);
}
static void begin_baseline(void)
{
    if (!cup_present || !near_now) return;
    pump_set_mask(PUMP_NONE);
    average_count = 0;
    average_sum = 0;
    enter_stage(COFFEE_BASELINE);
}
static uint16_t grams_since(int32_t baseline)
{
    float grams = (raw - baseline) / SCALE_COUNTS_PER_GRAM;
    if (grams <= 0) return 0;
    if (grams > 65535) return 65535;
    return (uint16_t)grams;
}
static uint16_t ingredient_target(void)
{
    if (ingredient == 0) return screen.water_g;
    if (ingredient == 1) return screen.coffee_g;
    if (ingredient == 2) return screen.milk_g;
    return 0;
}
static void start_ingredient(void)
{
    while (ingredient < 3 && !ingredient_target()) ++ingredient;
    if (ingredient >= 3) {
        pump_set_mask(PUMP_NONE);
        enter_stage(COFFEE_READY);
        return;
    }
    ingredient_raw = raw;
    pump_at = millis();
    settling = false;
    pump_set_mask((uint8_t)(1U << ingredient));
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
            if (screen.target_g == 0 || screen.target_g > RECIPE_MAX_G) {
                screen.message = "Set a nonzero recipe";
                return;
            }
            screen.confirmed_mask = COFFEE_CONFIRMED_ALL;
            screen.editing = 0;
            screen.dispensed_g = 0;
            begin_baseline();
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
    screen.message = 0;
}


void CoffeeMachine_Init(void)
{
    sonar_at = millis() - SONAR_PERIOD_MS;
    last_sample_at = millis();
    report_at = millis();
    reset_cycle();
    CoffeeUI_Update(&screen);
}

void CoffeeMachine_Update(void)
{
    rotary_event_t rotary = rotary_encoder_poll();
    joystick_event_t joystick = joystick_poll();
    if (rotary == ROTARY_EVENT_PRESS) ++press_count;
    else if (rotary != ROTARY_EVENT_NONE) ++rotary_count;
    if (joystick != JOYSTICK_NONE) ++joystick_count;
    uint32_t now = millis();
    bool sample = HX711_read(&raw);
    if (sample) { last_sample_at = now; have_raw = true; }

    if (now - sonar_at >= SONAR_PERIOD_MS) {
        sonar_at = now;
        uint16_t mm = ultrasonic_distance_mm();
        distance_mm = mm;
        near_now = mm > 0 && mm <= (cup_present ? CUP_RELEASE_MM : CUP_DISTANCE_MM);
        if (near_now) {
            far_count = 0;
            if (near_count < CUP_CONFIRM_SAMPLES) ++near_count;
            if (near_count >= CUP_CONFIRM_SAMPLES) cup_present = true;
        } else {
            near_count = 0;
            if (far_count < CUP_CONFIRM_SAMPLES) ++far_count;
            if (far_count >= CUP_CONFIRM_SAMPLES) cup_present = false;
        }
        /* While dispensing, even one missed/too-far echo stops all pumps.
         * Require user acknowledgement; never auto-resume a partial drink. */
        if ((screen.stage == COFFEE_BREWING || screen.stage == COFFEE_BASELINE)
                && !near_now) stop_error("Cup lost: remove/press");
    }

    switch (screen.stage) {
    case COFFEE_TARE:
        if (near_now || cup_present) {
            screen.message = "Remove cup to zero";
            empty_tracking = false;
            average_count = 0;
            average_sum = 0;
        } else if (far_count >= CUP_CONFIRM_SAMPLES) {
            screen.message = 0;
            if (!empty_tracking) { empty_at = now; empty_tracking = true; }
            if (now - empty_at >= 1000 && sample) {
                average_sum += raw;
                if (++average_count >= SCALE_AVERAGE_SAMPLES) {
                    zero_raw = average_sum / SCALE_AVERAGE_SAMPLES;
                    enter_stage(COFFEE_WAIT_CUP);
                }
            }
            if (now - empty_at > TARE_TIMEOUT_MS)
                stop_error("HX711: check + press");
        }
        break;
    case COFFEE_WAIT_CUP:
        if (now - last_sample_at > SCALE_TIMEOUT_MS)
            stop_error("HX711: check + press");
        else if (cup_present) enter_stage(COFFEE_CONFIGURE);
        break;
    case COFFEE_CONFIGURE:
        if (!cup_present) { reset_cycle(); break; }
        if (now - last_sample_at > SCALE_TIMEOUT_MS) {
            stop_error("HX711: check + press"); break;
        }
        handle_joystick(joystick);
        handle_encoder(rotary);
        break;
    case COFFEE_BASELINE:
        if (rotary == ROTARY_EVENT_PRESS) {
            stop_error("Cancelled: remove/press"); break;
        }
        if (now - last_sample_at > SCALE_TIMEOUT_MS || now - state_at > TARE_TIMEOUT_MS) {
            stop_error("HX711: check + press"); break;
        }
        /* Discard the first 500 ms after the button press, then average.
         * This subtracts the cup AND anything already inside it. */
        if (now - state_at >= 500 && sample) {
            average_sum += raw - zero_raw;
            if (++average_count >= SCALE_AVERAGE_SAMPLES) {
                brew_raw = zero_raw + average_sum / SCALE_AVERAGE_SAMPLES;
                ingredient = 0;
                enter_stage(COFFEE_BREWING);
                start_ingredient();
            }
        }
        break;
    case COFFEE_BREWING:
        if (rotary == ROTARY_EVENT_PRESS) {
            stop_error("Cancelled: remove/press"); break;
        }
        if (now - last_sample_at > SCALE_TIMEOUT_MS) {
            stop_error("HX711: check + press"); break;
        }
        if (sample) screen.dispensed_g = grams_since(brew_raw);
        if (settling) {
            /* Only start the next pump on a fresh, settled sample. */
            if (now - settle_at >= PUMP_SETTLE_MS && sample) {
                ++ingredient;
                start_ingredient();
            }
        } else if (sample && grams_since(ingredient_raw) >= ingredient_target()) {
            pump_set_mask(PUMP_NONE);
            settling = true;
            settle_at = now;
        } else if (now - pump_at >= PUMP_TIMEOUT_MS) {
            stop_error("Pump timeout: press");
        }
        break;
    case COFFEE_READY:
        if (!cup_present) reset_cycle();
        break;
    case COFFEE_ERROR:
        /* Remove the cup and press once to retry initialization. */
        if (!cup_present && !near_now && rotary == ROTARY_EVENT_PRESS) reset_cycle();
        break;
    }
    CoffeeUI_Update(&screen); /* Existing renderer updates changed regions only. */
    report_status();
}
