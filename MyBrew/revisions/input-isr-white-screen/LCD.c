#include "LCD.h"
#include "LCD_GFX.h"
#include "ST7735.h"

#include <stdint.h>
#include <string.h>
#include "Timebase.h"

/* RGB565 palette. The module expects the existing 160 x 128 landscape setup. */
#define UI_BG         0x0843u  /* navy */
#define UI_PANEL      0x10C5u
#define UI_TEXT       0xFFFFu
#define UI_MUTED      0xB596u
#define UI_DIVIDER    0x39A7u
#define UI_BAR_EMPTY  0x2105u
#define UI_BAR_FILL   0x05FBu  /* cyan */
#define UI_CYAN       0x05FBu
#define UI_YELLOW     0xFD20u
#define UI_GREEN      0x46E8u

#define BAR_X  8
#define BAR_Y  19
#define BAR_W  144
#define BAR_H  7

static CoffeeUIData s_old;
static uint8_t s_has_old = 0;
static uint8_t s_initialized = 0;
static uint8_t s_old_pct = 255;
static uint32_t s_status_at;
static uint16_t s_status_draws;

uint16_t CoffeeUI_StatusDraws(void) { return s_status_draws; }
uint8_t CoffeeUI_LastStage(void) { return s_has_old ? (uint8_t)s_old.stage : 255; }

static void ui_draw_menu_frames(
    const CoffeeUIData *data);

static uint32_t ui_recipe_total(const CoffeeUIData *d)
{
    return (uint32_t)d->water_g + d->coffee_g + d->milk_g;
}

static uint8_t ui_progress_percent(const CoffeeUIData *d)
{
    if (d->stage == COFFEE_READY) return 100;
    if (d->stage != COFFEE_BREWING || d->target_g == 0) return 0;
    if (d->dispensed_g >= d->target_g) return 100;

    /* Wider arithmetic prevents overflow at large mass values. */
    return (uint8_t)(((uint32_t)d->dispensed_g * 100u) / d->target_g);
}

/* 6 pixels per character in the existing ASCII font. */
static void ui_centered(uint8_t center_x, uint8_t y,
                        const char *str, uint16_t fg, uint16_t bg)
{
    uint8_t width = (uint8_t)(strlen(str) * 6u);
    uint8_t x = (width < center_x * 2u) ? (uint8_t)(center_x - width / 2u) : 0u;
    LCD_drawString(x, y, str, fg, bg);
}

/*
 * number to string
 */
static void ui_u32_to_decimal(uint32_t value, char *buf)
{
    char reverse[10];
    uint8_t n = 0;

    do {
        reverse[n++] = (char)('0' + (value % 10u));
        value /= 10u;
    } while (value != 0u);

    while (n != 0u) {
        *buf++ = reverse[--n];
    }
    *buf = '\0';
}

static void ui_mass_string(uint16_t grams, char *buf)
{
    ui_u32_to_decimal(grams, buf);
    strcat(buf, "g");
}

static void ui_draw_progress(uint8_t percent)
{
    char label[6]; /* "100%" plus NUL. */
    uint8_t fill = (uint8_t)(((uint16_t)BAR_W * percent) / 100u);

    LCD_drawBlock(BAR_X, BAR_Y, BAR_X + BAR_W - 1,
                  BAR_Y + BAR_H - 1, UI_BAR_EMPTY);
    if (fill > 0) {
        LCD_drawBlock(BAR_X, BAR_Y, BAR_X + fill - 1,
                      BAR_Y + BAR_H - 1, UI_BAR_FILL);
    }

    ui_u32_to_decimal(percent, label);
    strcat(label, "%");
    LCD_drawBlock(121, 4, 153, 12, UI_BG);
    LCD_drawString((uint8_t)(153u - strlen(label) * 6u), 4,
                   label, UI_TEXT, UI_BG);
}

static void ui_draw_mass(uint8_t column, uint16_t grams)
{
    static const uint8_t centers[] = {28, 79, 132};
    static const uint8_t left[] = {6, 55, 108};
    static const uint8_t right[] = {51, 105, 155};
    char buf[8]; /* max "65535g" */

    if (column >= 3) return;
    ui_mass_string(grams, buf);
    LCD_drawBlock(left[column], 55, right[column], 63, UI_BG);
    ui_centered(centers[column], 55, buf, UI_TEXT, UI_BG);
}

static void ui_draw_total(uint32_t total_g)
{
    char buf[12];
    ui_u32_to_decimal(total_g, buf);
    strcat(buf, "g");
    LCD_drawBlock(61, 73, 154, 82, UI_BG);
    LCD_drawString(65, 74, buf, UI_TEXT, UI_BG);
}

static void ui_draw_temperature(int16_t f10)
{
    char buf[14];
    uint16_t magnitude = f10 < 0 ? (uint16_t)(-(int32_t)f10) : (uint16_t)f10;
    char *p = buf;
    if (f10 < 0) *p++ = '-';
    ui_u32_to_decimal(magnitude / 10, p);
    p += strlen(p);
    *p++ = '.';
    *p++ = '0' + magnitude % 10;
    *p++ = 'F';
    *p = 0;
    LCD_drawBlock(78, 86, 154, 96, UI_BG);
    LCD_drawString(80, 88, buf, UI_TEXT, UI_BG);
}

static void ui_draw_status(CoffeeStage stage, const char *custom, uint8_t full_box)
{
    const char *message;
    uint16_t border;
    uint16_t fill = UI_PANEL;

    switch (stage) {
        case COFFEE_WAIT_CUP:
            message = "Place the Cup";
            border = UI_YELLOW;
            break;
        case COFFEE_CONFIGURE:
            message = "Cup detected - Brew";
            border = UI_CYAN;
            break;
        case COFFEE_BREWING:
            message = "Brewing";
            border = UI_YELLOW;
            break;
        case COFFEE_READY:
            message = "Take your cup";
            border = UI_GREEN;
            break;
        case COFFEE_TARE:
            message = "Zeroing: empty scale"; border = UI_YELLOW; break;
        case COFFEE_BASELINE:
            message = "Measuring cup"; border = UI_YELLOW; break;
        case COFFEE_ERROR:
            message = "Stopped: remove cup"; border = UI_YELLOW; break;
        default:
            message = "Unknown state";
            border = UI_MUTED;
            break;
    }

    if (custom) message = custom;
    if (full_box) {
        LCD_drawBlock(6, 102, 153, 125, border);
        LCD_drawBlock(8, 104, 151, 123, fill);
    } else {
        /* Retry only the small text strip, never a full-screen redraw. */
        LCD_drawBlock(8, 110, 151, 117, fill);
    }
    ui_centered(80, 110, message, UI_TEXT, fill);
    ++s_status_draws;
    s_status_at = millis();
}

void CoffeeUI_Init(void)
{
    LCD_setScreen(UI_BG);
    LCD_drawString(8, 4, "BREW PROGRESS", UI_MUTED, UI_BG);

    /* Bar border (its interior is drawn by CoffeeUI_Update). */
    LCD_drawBlock(6, 17, 153, 27, UI_DIVIDER);
    LCD_drawBlock(7, 18, 152, 26, UI_BG);

    LCD_drawString(8, 33, "RECIPE", UI_MUTED, UI_BG);
    ui_centered(28, 44, "Water", UI_TEXT, UI_BG);
    ui_centered(79, 44, "Coffee", UI_TEXT, UI_BG);
    ui_centered(132, 44, "Milk", UI_TEXT, UI_BG);

    LCD_drawBlock(6, 67, 153, 67, UI_DIVIDER);
    LCD_drawString(8, 74, "Total:", UI_MUTED, UI_BG);
    LCD_drawString(8, 88, "Milk Temp:", UI_MUTED, UI_BG);

    s_has_old = 0;
    s_old_pct = 255;
    s_initialized = 1;
}

void CoffeeUI_Update(const CoffeeUIData *data)
{
    uint8_t pct;
    uint8_t menu_changed;
    uint8_t stage_changed;

    if (data == 0) {
        return;
    }

    if (!s_initialized) {
        CoffeeUI_Init();
    }

    pct = ui_progress_percent(data);

    stage_changed =
        !s_has_old ||
        data->stage != s_old.stage ||
        data->message != s_old.message;

    menu_changed =
        !s_has_old ||
        data->selected_item != s_old.selected_item ||
        data->confirmed_mask != s_old.confirmed_mask ||
        data->editing != s_old.editing ||
        stage_changed;

    if (pct != s_old_pct) {
        ui_draw_progress(pct);
        s_old_pct = pct;
    }

    if (!s_has_old ||
        data->water_g != s_old.water_g) {
        ui_draw_mass(0, data->water_g);
    }

    if (!s_has_old ||
        data->coffee_g != s_old.coffee_g) {
        ui_draw_mass(1, data->coffee_g);
    }

    if (!s_has_old ||
        data->milk_g != s_old.milk_g) {
        ui_draw_mass(2, data->milk_g);
    }

    if (!s_has_old ||
        ui_recipe_total(data) !=
        ui_recipe_total(&s_old)) {
        ui_draw_total(ui_recipe_total(data));
    }

    if (!s_has_old ||
        data->milk_temp_f10 !=
        s_old.milk_temp_f10) {
        ui_draw_temperature(
            data->milk_temp_f10
        );
    }

    if (stage_changed) {
        ui_draw_status(data->stage, data->message, 1);
    } else if (data->stage != COFFEE_BREWING && data->stage != COFFEE_BASELINE &&
               millis() - s_status_at >= 1000UL) {
        ui_draw_status(data->stage, data->message, 0);
    }

    /*
     * Draw menu frames after the status box because
     * ui_draw_status() redraws the Brew border.
     */
    if (menu_changed) {
        ui_draw_menu_frames(data);
    }

    s_old = *data;
    s_has_old = 1U;
}

static void ui_draw_frame(
    uint8_t x0,
    uint8_t y0,
    uint8_t x1,
    uint8_t y1,
    uint16_t color)
{
    /* Top border */
    LCD_drawBlock(x0, y0, x1, y0, color);

    /* Bottom border */
    LCD_drawBlock(x0, y1, x1, y1, color);

    /* Left border */
    LCD_drawBlock(x0, y0, x0, y1, color);

    /* Right border */
    LCD_drawBlock(x1, y0, x1, y1, color);
}

static uint8_t ui_confirmation_bit(CoffeeUIItem item)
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

static uint16_t ui_item_color(
    const CoffeeUIData *data,
    CoffeeUIItem item)
{
    /*
     * Yellow means the selected value is being edited.
     */
    if ((data->selected_item == item) &&
        data->editing) {
        return UI_YELLOW;
    }

    /*
     * Cyan means the item is selected but is not
     * currently being edited.
     */
    if (data->selected_item == item) {
        return UI_CYAN;
    }

    /*
     * Green means the recipe value has been confirmed.
     */
    if (data->confirmed_mask &
        ui_confirmation_bit(item)) {
        return UI_GREEN;
    }

    /*
     * Gray means the item is not selected or confirmed.
     */
    return UI_DIVIDER;
}

static void ui_draw_menu_frames(
    const CoffeeUIData *data)
{
    /*
     * Water frame
     */
    ui_draw_frame(
        4,
        40,
        52,
        65,
        ui_item_color(data, COFFEE_ITEM_WATER)
    );

    /*
     * Coffee frame
     */
    ui_draw_frame(
        54,
        40,
        106,
        65,
        ui_item_color(data, COFFEE_ITEM_COFFEE)
    );

    /*
     * Milk frame
     */
    ui_draw_frame(
        108,
        40,
        157,
        65,
        ui_item_color(data, COFFEE_ITEM_MILK)
    );

    /*
     * Brew frame is used as a selectable button only
     * during recipe configuration.
     */
    if (data->stage == COFFEE_CONFIGURE) {
        ui_draw_frame(
            6,
            102,
            153,
            125,
            data->selected_item == COFFEE_ITEM_BREW
                ? UI_CYAN
                : UI_DIVIDER
        );
    }
}
