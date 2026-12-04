#include "Config.h"
#include "Coffee_Machine.h"
#include "LCD.h"
#include "Joystick.h"
#include "Rotary_Encoder.h"
#include "HX711.h"
#include "Pump.h"
#include "Buzzer.h"
#include "Ultrasonic.h"
#include "Timebase.h"
#include "uart.h"
#include <stdbool.h>
#include <stdint.h>

/* Application state. Only this file decides when a pump is allowed ON. */
static CoffeeUIData ui;
static uint32_t stage_at, sample_at, sonar_at, pump_at, settle_at, display_at;
static uint32_t check_at, presence_at;
static int32_t raw, zero_raw, cup_raw, pump_raw, check_raw;
static int64_t sample_sum;
static int32_t tare_min, tare_max;
static uint8_t average_count, cup_count, removed_count, pump_index;
static uint8_t near_count, far_count;
static bool scale_ready, tare_started, settling, sonar_near, screen_off;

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
    case COFFEE_EMPTY:     return "EMPTY\r\n";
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

/* Prompt shown in TARE; restored after the sonar "remove cup" warning. */
static const char *tare_prompt;

static void new_cycle(uint32_t now)
{
    pump_set_mask(PUMP_NONE);
    ui.water_g = DEFAULT_WATER_G;
    ui.coffee_g = DEFAULT_COFFEE_G;
    ui.milk_g = DEFAULT_MILK_G;
    ui.target_g = 0;
    ui.dispensed_g = 0;
    ui.selected_item = COFFEE_ITEM_WATER;
    ui.empty_item = COFFEE_NO_EMPTY;
    tare_started = false;
    average_count = 0;
    settling = false;
    set_stage(COFFEE_TARE, now);
    tare_prompt = "Empty scale + press";
    ui.message = tare_prompt;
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
        buzzer_play(now, READY_BEEP_COUNT, READY_BEEP_MS, READY_GAP_MS,
                    BUZZER_HIGH_HALF_TICKS);
        return;
    }
    pump_raw = raw;          /* Each ingredient has its own starting weight. */
    pump_at = now;
    check_raw = raw;         /* Start of the first empty-reservoir window. */
    check_at = now;
    settling = false;
    pump_set_mask((uint8_t)(1U << pump_index));
}

/* Pump ran EMPTY_CHECK_MS with < EMPTY_MIN_GAIN_G: that container is dry.
 * The interrupted brew is abandoned; knob press goes back to TARE. */
static void reservoir_empty(uint32_t now)
{
    static const char *const refill[] = {
        "Refill water + press", "Refill coffee + press", "Refill milk + press"
    };
    pump_set_mask(PUMP_NONE);
    settling = false;
    set_stage(COFFEE_EMPTY, now);
    ui.empty_item = pump_index;
    ui.message = refill[pump_index];
    buzzer_play(now, 1, EMPTY_BEEP_MS, 0, BUZZER_LOW_HALF_TICKS);
}

static void scan_sonar(uint32_t now)
{
    uint16_t mm = ultrasonic_distance_mm();
    /* 0 = nothing within 1 m: counts as "far", otherwise sonar_near could
     * stay stuck after the cup is lifted and block the tare forever. */
    if (mm != 0) presence_at = now;  /* Something within 1 m: screen stays on. */
    if (mm != 0 && mm <= (sonar_near ? CUP_RELEASE_MM : CUP_DISTANCE_MM)) {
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
/* Lifting the cup at any stage means "start over": pumps off (first, inside
 * new_cycle), recipe cleared, back to the empty-scale tare page. */
static void cup_lifted(uint32_t now)
{
    (void)uart_write_line("CUP_REMOVED\r\n");
    new_cycle(now);
    tare_prompt = "Cup removed + press";
    ui.message = tare_prompt;
}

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

static const char REMOVE_CUP_MSG[] = "Remove cup + press";

static void update_tare(uint32_t now, bool new_sample, rotary_event_t key)
{
    /* Zeroing with a cup on the platform would hide the cup's weight, so the
     * sonar blocks (and aborts) the tare while it sees a cup. */
    if (sonar_near) {
        tare_started = false;
        ui.message = REMOVE_CUP_MSG;
        return;              /* Knob press is ignored until the cup is gone. */
    }
    if (ui.message == REMOVE_CUP_MSG) ui.message = tare_prompt;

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

/* 【待机管理】每轮主循环调用一次，决定屏幕该亮还是该灭。
 *
 * 核心就是一个时间戳 presence_at =“最近一次确认有人/有事的时刻”：
 *   - scan_sonar() 测到 1 m 内有东西时会把它刷新成 now；
 *   - 本函数在“不该待机”的情况下也把它刷新成 now。
 * 只要 now - presence_at 超过 STANDBY_TIMEOUT_MS（10 s）就熄屏，
 * presence_at 一被刷新（时间差变回 < 10 s）就自动亮屏。
 *
 * 只有两个“台上没杯、机器在闲等”的阶段允许待机：
 *   TARE（还没按旋钮开始归零时）和 WAIT_CUP。
 * 其它阶段（调配方、注液、完成、报错、缺液）一律保持亮屏。
 *
 * key、joy 传的是指针：熄屏期间把本轮的按键和摇杆事件清掉（“吞掉”），
 * 这样用户按旋钮只会点亮屏幕，不会顺带触发归零之类的操作。 */
static void update_standby(uint32_t now, rotary_event_t *key, joystick_event_t *joy)
{
    /* 当前是不是允许待机的“闲等”阶段（归零已开始时不算，避免采样中途熄屏）。 */
    bool idle_stage = (ui.stage == COFFEE_TARE && !tare_started) ||
                      ui.stage == COFFEE_WAIT_CUP;
    /* 不在闲等阶段：一直刷新时间戳，所以永远不会熄屏；
     * 熄屏时因放杯等原因离开闲等阶段，也会因此立刻亮屏。 */
    if (!idle_stage) presence_at = now;
    if (screen_off) {
        /* 熄屏时按旋钮 = 唤醒（防止超声波坏了屏幕再也亮不起来）。 */
        if (*key == ROTARY_EVENT_PRESS) presence_at = now;
        /* 熄屏期间的输入全部作废，只用来唤醒。 */
        *key = ROTARY_EVENT_NONE;
        *joy = JOYSTICK_NONE;
    }
    /* 距上次有人/有事已满 10 s → 应该熄屏。 */
    bool sleep = expired(now, presence_at, STANDBY_TIMEOUT_MS);
    /* 只在“亮→灭”或“灭→亮”的那一刻真正操作屏幕，平时什么都不发。 */
    if (sleep != screen_off) {
        screen_off = sleep;
        CoffeeUI_SetScreen(!sleep);   /* 关/开背光和显示，显存内容保留，亮屏不用重画 */
        (void)uart_write_line(sleep ? "STANDBY\r\n" : "WAKE\r\n");   /* 串口打印，方便调试 */
    }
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
    presence_at = now;
    screen_off = false;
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
        scan_sonar(now);
    }
    buzzer_update(now);
    update_standby(now, &key, &joy);

    /* Fail-safe: pump can never run indefinitely after the scale disconnects. */
    if (ui.stage != COFFEE_TARE && ui.stage != COFFEE_ERROR &&
        ui.stage != COFFEE_EMPTY &&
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
            cup_lifted(now);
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
            cup_lifted(now);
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
            cup_lifted(now);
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
        } else if (new_sample && expired(now, check_at, EMPTY_CHECK_MS)) {
            /* Every 5 s of pumping must add at least 1 g. */
            if (grams_from(check_raw) < EMPTY_MIN_GAIN_G) {
                reservoir_empty(now);
            } else {
                check_raw = raw;
                check_at = now;
            }
        } else if (expired(now, pump_at, PUMP_TIMEOUT_MS)) {
            fail("Pump timeout", now);
        }
        break;

    case COFFEE_READY:
        /* Normal end of a drink: plain tare prompt, not "Cup removed". */
        if (cup_removed_on_sample(new_sample)) new_cycle(now);
        break;

    case COFFEE_ERROR:
        if (key == ROTARY_EVENT_PRESS) new_cycle(now);
        break;

    case COFFEE_EMPTY:
        /* User refilled the container: back to the start page, brew dropped. */
        if (key == ROTARY_EVENT_PRESS) {
            buzzer_off();
            new_cycle(now);
        }
        break;
    }

    if (expired(now, display_at, UI_REFRESH_MS)) {
        display_at = now;
        CoffeeUI_Update(&ui);   /* Only redraw changed fields. */
    }
}
