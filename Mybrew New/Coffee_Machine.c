#include "Config.h"
#include "Coffee_Machine.h"
#include "LCD.h"
#include "Joystick.h"
#include "Rotary_Encoder.h"
#include "HX711.h"
#include "Pump.h"
#include "Ultrasonic.h"
#include "Timebase.h"
#include "uart.h"
#include <stdbool.h>
#include <stdint.h>

/* Application state. Only this file decides when a pump is allowed ON. */
static CoffeeUIData ui;
static uint32_t stage_at, sample_at, sonar_at, pump_at, settle_at, display_at;
static int32_t raw, zero_raw, cup_raw, pump_raw;
static int64_t sample_sum;
static int32_t tare_min, tare_max;
static uint8_t average_count, cup_count, removed_count, pump_index;
static uint8_t near_count, far_count;
static bool scale_ready, tare_started, settling, sonar_near;

static bool expired(uint32_t now, uint32_t since, uint32_t delay)
{
    return (uint32_t)(now - since) >= delay;
}

static const char *stage_name(CoffeeStage stage)
{
    switch (stage) {
    case COFFEE_TARE:      return "TARE\r\n";
    case COFFEE_WAIT_CUP:  return "WAIT_CUP\r\n";
    case COFFEE_CONFIGURE: return "CONFIGURE\r\n";
    case COFFEE_BASELINE:  return "BASELINE\r\n";
    case COFFEE_BREWING:   return "BREWING\r\n";
    case COFFEE_READY:     return "READY\r\n";
    case COFFEE_ERROR:     return "ERROR\r\n";
    default:               return "UNKNOWN\r\n";
    }
}

static void set_stage(CoffeeStage stage, uint32_t now)
{
    if (ui.stage != stage) {
        ui.stage = stage;
        /* Debug logging must never delay the safety state machine. */
        (void)uart_write_line(stage_name(stage));
    }
    ui.message = 0;
    stage_at = now;
    cup_count = 0;
    removed_count = 0;
}

static void fail(const char *reason, uint32_t now)
{
    pump_set_mask(PUMP_NONE);  /* This is deliberately the first operation. */
    set_stage(COFFEE_ERROR, now);
    ui.message = reason;
}

static void new_cycle(uint32_t now)
{
    pump_set_mask(PUMP_NONE);
    ui.water_g = DEFAULT_WATER_G;
    ui.coffee_g = DEFAULT_COFFEE_G;
    ui.milk_g = DEFAULT_MILK_G;
    ui.target_g = 0;
    ui.dispensed_g = 0;
    ui.selected_item = COFFEE_ITEM_WATER;
    tare_started = false;
    average_count = 0;
    settling = false;
    set_stage(COFFEE_TARE, now);
    ui.message = "Empty scale + press";
}

/* Current weight, signed, rounded toward zero. Negative indicates unloading. */
static int32_t grams_from(int32_t baseline)
{
    return (raw - baseline) / SCALE_COUNTS_PER_GRAM;
}

static bool cup_on_scale(void)
{
    return scale_ready && grams_from(zero_raw) >= (int32_t)CUP_MIN_WEIGHT_G;
}

static uint16_t positive_grams_from(int32_t baseline)
{
    int32_t grams = grams_from(baseline);
    if (grams <= 0) return 0;
    return grams > 65535L ? 65535U : (uint16_t)grams;
}

static uint16_t target_for(uint8_t index)
{
    if (index == 0) return ui.water_g;
    if (index == 1) return ui.coffee_g;
    if (index == 2) return ui.milk_g;
    return 0;
}

static void start_next_pump(uint32_t now)
{
    while (pump_index < 3 && target_for(pump_index) == 0) {
        ++pump_index;
    }
    if (pump_index == 3) {
        pump_set_mask(PUMP_NONE);
        ui.dispensed_g = positive_grams_from(cup_raw);
        set_stage(COFFEE_READY, now);
        return;
    }
    pump_raw = raw;          /* Each ingredient has its own starting weight. */
    pump_at = now;
    settling = false;
    pump_set_mask((uint8_t)(1U << pump_index));
}

static void scan_sonar(void)
{
    uint16_t mm = ultrasonic_distance_mm();
    if (mm == 0) return;    /* Invalid echo is UNKNOWN, not "cup missing". */
    if (mm <= (sonar_near ? CUP_RELEASE_MM : CUP_DISTANCE_MM)) {
        far_count = 0;
        if (near_count < SONAR_CONFIRM_SAMPLES) ++near_count;
        if (near_count == SONAR_CONFIRM_SAMPLES) sonar_near = true;
    } else {
        near_count = 0;
        if (far_count < SONAR_CONFIRM_SAMPLES) ++far_count;
        if (far_count == SONAR_CONFIRM_SAMPLES) sonar_near = false;
    }
}

/* Only used after tare. One bad sample cannot remove a cup. */
static bool cup_removed_on_sample(bool new_sample)
{
    if (new_sample) {
        if (cup_on_scale()) {
            removed_count = 0;
        } else if (removed_count < CUP_REMOVE_SAMPLES) {
            ++removed_count;
        }
    }
    return removed_count >= CUP_REMOVE_SAMPLES;
}

static void update_tare(uint32_t now, bool new_sample, rotary_event_t key)
{
    if (!tare_started) {
        if (key != ROTARY_EVENT_PRESS) return;
        if (!scale_ready || expired(now, sample_at, SCALE_TIMEOUT_MS)) {
            fail("HX711 not responding", now);
            return;
        }
        tare_started = true;
        stage_at = now;
        average_count = 0;
        sample_sum = 0;
        tare_min = INT32_MAX;
        tare_max = INT32_MIN;
        ui.message = "Zeroing scale...";
        return;
    }

    if (expired(now, sample_at, SCALE_TIMEOUT_MS) ||
        expired(now, stage_at, TARE_TIMEOUT_MS)) {
        fail("HX711 check wiring", now);
        return;
    }
    if (!new_sample) return;

    sample_sum += raw;
    if (raw < tare_min) tare_min = raw;
    if (raw > tare_max) tare_max = raw;
    ++average_count;
    if (average_count < SCALE_AVERAGE_SAMPLES) return;

    tare_started = false;
    if ((int64_t)tare_max - tare_min > SCALE_TARE_SPAN_COUNTS) {
        ui.message = "Scale moving; press";
        return;
    }
    zero_raw = (int32_t)(sample_sum / SCALE_AVERAGE_SAMPLES);
    set_stage(COFFEE_WAIT_CUP, now);
}

static void handle_joystick(joystick_event_t key)
{
    switch (key) {
    case JOYSTICK_LEFT:
        if (ui.selected_item > COFFEE_ITEM_WATER &&
            ui.selected_item < COFFEE_ITEM_BREW) --ui.selected_item;
        break;
    case JOYSTICK_RIGHT:
        if (ui.selected_item < COFFEE_ITEM_MILK) ++ui.selected_item;
        break;
    case JOYSTICK_DOWN:
        ui.selected_item = COFFEE_ITEM_BREW;
        break;
    case JOYSTICK_UP:
        if (ui.selected_item == COFFEE_ITEM_BREW)
            ui.selected_item = COFFEE_ITEM_WATER;
        break;
    default:
        break;
    }
}

static void handle_encoder(rotary_event_t key, uint32_t now)
{
    if (ui.selected_item == COFFEE_ITEM_BREW) {
        if (key != ROTARY_EVENT_PRESS) return;
        ui.target_g = ui.water_g + ui.coffee_g + ui.milk_g;
        if (ui.target_g == 0) {
            ui.message = "Recipe is empty";
            return;
        }
        if (!cup_on_scale()) {
            ui.message = "Put cup on scale";
            return;
        }
        average_count = 0;
        sample_sum = 0;
        set_stage(COFFEE_BASELINE, now);
        return;
    }

    if (key != ROTARY_EVENT_CW && key != ROTARY_EVENT_CCW) return;
    uint16_t *value = ui.selected_item == COFFEE_ITEM_WATER  ? &ui.water_g :
                      ui.selected_item == COFFEE_ITEM_COFFEE ? &ui.coffee_g : &ui.milk_g;
    uint16_t total = ui.water_g + ui.coffee_g + ui.milk_g;
    if (key == ROTARY_EVENT_CW && total < RECIPE_MAX_G) ++*value;
    if (key == ROTARY_EVENT_CCW && *value > 0) --*value;
    ui.message = 0;
}

void CoffeeMachine_Init(void)
{
    uint32_t now = millis();
    ui.stage = COFFEE_ERROR; /* Ensure the first state is logged. */
    sonar_at = now - SONAR_PERIOD_MS;
    display_at = now - UI_REFRESH_MS;
    sample_at = now;
    scale_ready = false;
    sonar_near = false;
    near_count = far_count = 0;
    new_cycle(now);
    CoffeeUI_Init();
    CoffeeUI_Update(&ui);
}

void CoffeeMachine_Update(void)
{
    uint32_t now = millis();
    rotary_event_t key = rotary_encoder_poll();
    joystick_event_t joy = joystick_poll();
    bool new_sample = HX711_read(&raw);
    if (new_sample) {
        sample_at = now;
        scale_ready = true;
    }
    if (expired(now, sonar_at, SONAR_PERIOD_MS)) {
        sonar_at = now;
        scan_sonar();
    }

    /* Fail-safe: pump can never run indefinitely after the scale disconnects. */
    if (ui.stage != COFFEE_TARE && ui.stage != COFFEE_ERROR &&
        expired(now, sample_at, SCALE_TIMEOUT_MS)) {
        fail("HX711 not responding", now);
    }

    switch (ui.stage) {
    case COFFEE_TARE:
        update_tare(now, new_sample, key);
        break;

    case COFFEE_WAIT_CUP:
        if (new_sample) {
            if (cup_on_scale()) {
                /* Sonar can speed confirmation up, but cannot veto weight. */
                uint8_t required = sonar_near ? 2U : CUP_CONFIRM_SAMPLES;
                if (++cup_count >= required)
                    set_stage(COFFEE_CONFIGURE, now);
            } else {
                cup_count = 0;
            }
        }
        break;

    case COFFEE_CONFIGURE:
        if (cup_removed_on_sample(new_sample)) {
            set_stage(COFFEE_WAIT_CUP, now);
            break;
        }
        handle_joystick(joy);
        handle_encoder(key, now);
        break;

    case COFFEE_BASELINE:
        if (key == ROTARY_EVENT_PRESS) {
            fail("Cancelled - press reset", now);
            break;
        }
        if (cup_removed_on_sample(new_sample)) {
            fail("Cup removed", now);
            break;
        }
        if (expired(now, stage_at, TARE_TIMEOUT_MS)) {
            fail("Cup weight unstable", now);
            break;
        }
        if (!expired(now, stage_at, BASELINE_WAIT_MS) || !new_sample) break;
        sample_sum += raw;
        if (++average_count == SCALE_AVERAGE_SAMPLES) {
            cup_raw = (int32_t)(sample_sum / SCALE_AVERAGE_SAMPLES);
            ui.dispensed_g = 0;
            pump_index = 0;
            set_stage(COFFEE_BREWING, now);
            start_next_pump(now);
        }
        break;

    case COFFEE_BREWING:
        if (key == ROTARY_EVENT_PRESS) {
            fail("Cancelled - press reset", now);
            break;
        }
        if (cup_removed_on_sample(new_sample)) {
            fail("Cup removed", now);
            break;
        }
        if (new_sample) ui.dispensed_g = positive_grams_from(cup_raw);
        if (settling) {
            if (new_sample && expired(now, settle_at, PUMP_SETTLE_MS)) {
                ++pump_index;
                start_next_pump(now);
            }
        } else if (new_sample &&
                   positive_grams_from(pump_raw) >= target_for(pump_index)) {
            pump_set_mask(PUMP_NONE);
            settling = true;
            settle_at = now;
        } else if (expired(now, pump_at, PUMP_TIMEOUT_MS)) {
            fail("Pump timeout", now);
        }
        break;

    case COFFEE_READY:
        if (cup_removed_on_sample(new_sample)) new_cycle(now);
        break;

    case COFFEE_ERROR:
        if (key == ROTARY_EVENT_PRESS) new_cycle(now);
        break;
    }

    if (expired(now, display_at, UI_REFRESH_MS)) {
        display_at = now;
        CoffeeUI_Update(&ui);   /* Only redraw changed fields. */
    }
}
