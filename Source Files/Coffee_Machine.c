#include "Config.h"
#include "Coffee_Machine.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "HX711.h"
#include "Joystick.h"
#include "LCD.h"
#include "Pump.h"
#include "Rotary_Encoder.h"
#include "Timebase.h"
#include "Ultrasonic.h"
#include "uart.h"

static CoffeeUIData screen_data;

static uint32_t state_at;
static uint32_t last_sample_at;
static uint32_t sonar_at;
static uint32_t empty_at;
static uint32_t pump_at;
static uint32_t settle_at;
static uint32_t report_at;

static int32_t raw;
static int32_t zero_raw;
static int32_t brew_raw;
static int32_t ingredient_raw;
static int32_t average_sum;

static uint8_t average_count;
static uint8_t ingredient;
static uint8_t near_count;
static uint8_t far_count;

static bool cup_present;
static bool near_now;
static bool empty_tracking;
static bool settling;
static bool have_raw;

static uint16_t distance_mm;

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
    char line[190];
    uint32_t now = millis();

    if (now - report_at < SERIAL_REPORT_MS) {
        return;
    }

    (void)snprintf(
        line,
        sizeof(line),
        "state=%s raw=%ld hx=%s distance_mm=%u cup=%u recipe=%u/%u/%u dispensed=%u target=%u\r\n",
        stage_name(screen_data.stage),
        (long)raw,
        !have_raw ? "NO_DATA" :
            (now - last_sample_at > SCALE_TIMEOUT_MS ? "STALE" : "OK"),
        (unsigned)distance_mm,
        (unsigned)cup_present,
        (unsigned)screen_data.water_g,
        (unsigned)screen_data.coffee_g,
        (unsigned)screen_data.milk_g,
        (unsigned)screen_data.dispensed_g,
        (unsigned)screen_data.target_g
    );

    if (uart_write_line(line)) {
        report_at = now;
    }
}

static void enter_stage(CoffeeStage stage)
{
    screen_data.stage = stage;
    screen_data.message = 0;
    state_at = millis();
}

static void stop_error(const char *message)
{
    pump_set_mask(PUMP_NONE);
    enter_stage(COFFEE_ERROR);
    screen_data.message = message;
}

static void reset_cycle(void)
{
    pump_set_mask(PUMP_NONE);

    screen_data = (CoffeeUIData) {
        .stage = COFFEE_TARE,
        .water_g = DEFAULT_WATER_G,
        .coffee_g = DEFAULT_COFFEE_G,
        .milk_g = DEFAULT_MILK_G,
        .milk_temp_f10 = MILK_TEMP_F10,
        .selected_item = COFFEE_ITEM_WATER
    };

    average_count = 0;
    average_sum = 0;
    ingredient = 0;
    empty_tracking = false;
    settling = false;
    cup_present = false;
    near_now = false;
    near_count = 0;
    far_count = 0;
    enter_stage(COFFEE_TARE);
}

static uint16_t recipe_total(void)
{
    return (uint16_t)(
        screen_data.water_g +
        screen_data.coffee_g +
        screen_data.milk_g
    );
}

static uint16_t grams_since(int32_t baseline)
{
    float grams = (raw - baseline) / SCALE_COUNTS_PER_GRAM;

    if (grams <= 0.0f) {
        return 0U;
    }
    if (grams >= 65535.0f) {
        return 65535U;
    }
    return (uint16_t)grams;
}

static uint16_t ingredient_target(void)
{
    switch (ingredient) {
        case 0: return screen_data.water_g;
        case 1: return screen_data.coffee_g;
        case 2: return screen_data.milk_g;
        default: return 0U;
    }
}

static uint8_t ingredient_pump(void)
{
    switch (ingredient) {
        case 0: return PUMP_WATER;
        case 1: return PUMP_COFFEE;
        case 2: return PUMP_MILK;
        default: return PUMP_NONE;
    }
}

static const char *ingredient_message(void)
{
    switch (ingredient) {
        case 0: return "Dispensing water";
        case 1: return "Dispensing coffee";
        case 2: return "Dispensing milk";
        default: return "Brewing";
    }
}

static void start_ingredient(void)
{
    while (ingredient < 3U && ingredient_target() == 0U) {
        ++ingredient;
    }

    if (ingredient >= 3U) {
        pump_set_mask(PUMP_NONE);
        screen_data.dispensed_g = screen_data.target_g;
        enter_stage(COFFEE_READY);
        return;
    }

    ingredient_raw = raw;
    pump_at = millis();
    settling = false;
    screen_data.message = ingredient_message();
    pump_set_mask(ingredient_pump());
}

static void begin_baseline(void)
{
    uint16_t total = recipe_total();

    if (!cup_present || !near_now) {
        screen_data.message = "Place cup first";
        return;
    }
    if (screen_data.confirmed_mask != COFFEE_CONFIRMED_ALL) {
        screen_data.message = "Confirm all values";
        return;
    }
    if (total == 0U || total > RECIPE_MAX_G) {
        screen_data.message = "Recipe must be 1-100g";
        return;
    }

    pump_set_mask(PUMP_NONE);
    screen_data.target_g = total;
    screen_data.dispensed_g = 0;
    screen_data.editing = 0;
    average_count = 0;
    average_sum = 0;
    enter_stage(COFFEE_BASELINE);
}

static void handle_joystick(joystick_event_t event)
{
    switch (event) {
        case JOYSTICK_LEFT:
            if (!screen_data.editing &&
                screen_data.selected_item > COFFEE_ITEM_WATER &&
                screen_data.selected_item < COFFEE_ITEM_BREW) {
                --screen_data.selected_item;
            }
            break;

        case JOYSTICK_RIGHT:
            if (!screen_data.editing &&
                screen_data.selected_item < COFFEE_ITEM_MILK) {
                ++screen_data.selected_item;
            }
            break;

        case JOYSTICK_UP:
            if (screen_data.selected_item == COFFEE_ITEM_BREW) {
                screen_data.selected_item = COFFEE_ITEM_WATER;
                screen_data.editing = 0;
            } else {
                screen_data.editing = 1;
            }
            break;

        case JOYSTICK_DOWN:
            screen_data.selected_item = COFFEE_ITEM_BREW;
            screen_data.editing = 0;
            break;

        case JOYSTICK_NONE:
        default:
            return;
    }

    screen_data.message = 0;
}

static void handle_encoder(rotary_event_t event)
{
    uint16_t *value;
    uint16_t total;
    uint8_t bit;

    if (event == ROTARY_EVENT_NONE) {
        return;
    }

    if (screen_data.selected_item == COFFEE_ITEM_BREW) {
        if (event == ROTARY_EVENT_PRESS) {
            begin_baseline();
        }
        return;
    }

    bit = (uint8_t)(1U << screen_data.selected_item);

    if (event == ROTARY_EVENT_PRESS) {
        screen_data.confirmed_mask |= bit;
        screen_data.editing = 0;
        screen_data.message = "Value confirmed";
        return;
    }

    if (!screen_data.editing) {
        return;
    }

    switch (screen_data.selected_item) {
        case COFFEE_ITEM_WATER:
            value = &screen_data.water_g;
            break;
        case COFFEE_ITEM_COFFEE:
            value = &screen_data.coffee_g;
            break;
        case COFFEE_ITEM_MILK:
            value = &screen_data.milk_g;
            break;
        default:
            return;
    }

    total = recipe_total();
    if (event == ROTARY_EVENT_CW) {
        if (total < RECIPE_MAX_G) {
            ++*value;
        }
    } else if (event == ROTARY_EVENT_CCW) {
        if (*value > 0U) {
            --*value;
        }
    }

    screen_data.confirmed_mask &= (uint8_t)~bit;
    screen_data.message = 0;
}

static void update_cup_detection(uint32_t now)
{
    uint16_t release_limit;

    if (now - sonar_at < SONAR_PERIOD_MS) {
        return;
    }

    sonar_at = now;
    distance_mm = ultrasonic_distance_mm();
    release_limit = cup_present ? CUP_RELEASE_MM : CUP_DISTANCE_MM;
    near_now = distance_mm > 0U && distance_mm <= release_limit;

    if (near_now) {
        far_count = 0;
        if (near_count < CUP_CONFIRM_SAMPLES) {
            ++near_count;
        }
        if (near_count >= CUP_CONFIRM_SAMPLES) {
            cup_present = true;
        }
    } else {
        near_count = 0;
        if (far_count < CUP_CONFIRM_SAMPLES) {
            ++far_count;
        }
        if (far_count >= CUP_CONFIRM_SAMPLES) {
            cup_present = false;
        }
    }

    /*
     * During baseline measurement or dispensing, one missing/too-far
     * echo immediately disables every pump. A partial drink never
     * resumes automatically.
     */
    if ((screen_data.stage == COFFEE_BASELINE ||
         screen_data.stage == COFFEE_BREWING) &&
        !near_now) {
        stop_error("Cup lost: remove/press");
    }
}

void CoffeeMachine_Init(void)
{
    uint32_t now = millis();

    last_sample_at = now;
    sonar_at = now - SONAR_PERIOD_MS;
    report_at = now;
    have_raw = false;
    reset_cycle();
    CoffeeUI_Update(&screen_data);
}

void CoffeeMachine_Update(void)
{
    rotary_event_t rotary_event = rotary_encoder_poll();
    joystick_event_t joystick_event = joystick_poll();
    uint32_t now = millis();
    bool sample = HX711_read(&raw);

    if (sample) {
        last_sample_at = now;
        have_raw = true;
    }

    update_cup_detection(now);

    switch (screen_data.stage) {
        case COFFEE_TARE:
            if (near_now || cup_present) {
                screen_data.message = "Remove cup to zero";
                empty_tracking = false;
                average_count = 0;
                average_sum = 0;
            } else if (far_count >= CUP_CONFIRM_SAMPLES) {
                screen_data.message = 0;
                if (!empty_tracking) {
                    empty_at = now;
                    empty_tracking = true;
                }

                if (now - empty_at >= TARE_EMPTY_DELAY_MS && sample) {
                    average_sum += raw;
                    ++average_count;
                    if (average_count >= SCALE_AVERAGE_SAMPLES) {
                        zero_raw = average_sum / SCALE_AVERAGE_SAMPLES;
                        enter_stage(COFFEE_WAIT_CUP);
                    }
                }

                if (now - empty_at > TARE_TIMEOUT_MS) {
                    stop_error("HX711 timeout: press");
                }
            }
            break;

        case COFFEE_WAIT_CUP:
            if (!have_raw ||
                now - last_sample_at > SCALE_TIMEOUT_MS) {
                stop_error("HX711 timeout: press");
            } else if (cup_present) {
                enter_stage(COFFEE_CONFIGURE);
            }
            break;

        case COFFEE_CONFIGURE:
            if (!cup_present) {
                reset_cycle();
                break;
            }
            if (now - last_sample_at > SCALE_TIMEOUT_MS) {
                stop_error("HX711 timeout: press");
                break;
            }
            handle_joystick(joystick_event);
            handle_encoder(rotary_event);
            break;

        case COFFEE_BASELINE:
            if (screen_data.stage == COFFEE_ERROR) {
                break;
            }
            if (rotary_event == ROTARY_EVENT_PRESS) {
                stop_error("Cancelled: remove/press");
                break;
            }
            if (now - last_sample_at > SCALE_TIMEOUT_MS ||
                now - state_at > TARE_TIMEOUT_MS) {
                stop_error("HX711 timeout: press");
                break;
            }

            if (now - state_at >= 500UL && sample) {
                average_sum += raw - zero_raw;
                ++average_count;
                if (average_count >= SCALE_AVERAGE_SAMPLES) {
                    brew_raw =
                        zero_raw + average_sum / SCALE_AVERAGE_SAMPLES;
                    ingredient = 0;
                    enter_stage(COFFEE_BREWING);
                    start_ingredient();
                }
            }
            break;

        case COFFEE_BREWING:
            if (rotary_event == ROTARY_EVENT_PRESS) {
                stop_error("Cancelled: remove/press");
                break;
            }
            if (now - last_sample_at > SCALE_TIMEOUT_MS) {
                stop_error("HX711 timeout: press");
                break;
            }

            if (sample) {
                screen_data.dispensed_g = grams_since(brew_raw);
            }

            if (settling) {
                if (now - settle_at >= PUMP_SETTLE_MS && sample) {
                    ++ingredient;
                    start_ingredient();
                }
            } else if (sample &&
                       grams_since(ingredient_raw) >= ingredient_target()) {
                pump_set_mask(PUMP_NONE);
                settling = true;
                settle_at = now;
                screen_data.message = "Settling scale";
            } else if (now - pump_at >= PUMP_TIMEOUT_MS) {
                stop_error("Pump timeout: press");
            }
            break;

        case COFFEE_READY:
            pump_set_mask(PUMP_NONE);
            if (!cup_present) {
                reset_cycle();
            }
            break;

        case COFFEE_ERROR:
            pump_set_mask(PUMP_NONE);
            if (!cup_present &&
                !near_now &&
                rotary_event == ROTARY_EVENT_PRESS) {
                reset_cycle();
            }
            break;

        default:
            stop_error("Invalid state: press");
            break;
    }

    CoffeeUI_Update(&screen_data);
    report_status();
}
