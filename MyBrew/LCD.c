#include "LCD.h"
#include "LCD_GFX.h"
#include "ST7735.h"
#include "Config.h"
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* 160 x 128 ST7735. Every drawing region has one clear owner. */
#define BG       0x0843u
#define PANEL    0x10C5u
#define TEXT     0xFFFFu
#define MUTED    0xB596u
#define DIM      0x39A7u
#define UI_CYAN  0x05FBu
#define UI_YELLOW 0xFD20u
#define UI_GREEN 0x46E8u
#define BAR_BG   0x2105u
#define UI_RED   0xF800u

#define BAR_X 8
#define BAR_Y 18
#define BAR_W 144
#define BAR_H 7
#define STATUS_CHARS 24

static CoffeeUIData previous;
static uint8_t initialized, have_previous;
static uint8_t old_percent;

static void border(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1, uint16_t color)
{
    LCD_drawBlock(x0, y0, x1, y0, color);
    LCD_drawBlock(x0, y1, x1, y1, color);
    LCD_drawBlock(x0, y0, x0, y1, color);
    LCD_drawBlock(x1, y0, x1, y1, color);
}

static void centered(uint8_t center, uint8_t y, const char *label,
                     uint16_t foreground, uint16_t background)
{
    uint16_t width = (uint16_t)strlen(label) * 6u;
    uint8_t left = width < (uint16_t)center * 2u ?
                   (uint8_t)(center - width / 2u) : 0;
    LCD_drawString(left, y, label, foreground, background);
}

static uint16_t recipe_total(const CoffeeUIData *ui)
{
    return ui->water_g + ui->coffee_g + ui->milk_g;
}

static uint8_t percent(const CoffeeUIData *ui)
{
    if (ui->stage == COFFEE_READY) return 100;
    if (ui->stage != COFFEE_BREWING || ui->target_g == 0) return 0;
    if (ui->dispensed_g >= ui->target_g) return 100;
    return (uint8_t)(((uint32_t)ui->dispensed_g * 100u) / ui->target_g);
}

static void draw_progress(uint8_t pct)
{
    uint8_t previous_fill = old_percent == 255 ? 0 :
                            (uint8_t)((uint16_t)BAR_W * old_percent / 100u);
    uint8_t fill = (uint8_t)((uint16_t)BAR_W * pct / 100u);
    char label[6];

    /* Change only the portion whose color actually changed. */
    if (fill > previous_fill) {
        LCD_drawBlock(BAR_X + previous_fill, BAR_Y,
                      BAR_X + fill - 1, BAR_Y + BAR_H - 1, UI_CYAN);
    } else if (fill < previous_fill) {
        LCD_drawBlock(BAR_X + fill, BAR_Y,
                      BAR_X + previous_fill - 1, BAR_Y + BAR_H - 1, BAR_BG);
    }
    snprintf(label, sizeof(label), "%u%%", (unsigned)pct);
    LCD_drawBlock(122, 3, 154, 12, BG);
    LCD_drawString((uint8_t)(154u - strlen(label) * 6u), 4, label, TEXT, BG);
    old_percent = pct;
}

static void draw_mass(uint8_t index, uint16_t grams, uint8_t empty)
{
    static const uint8_t center[] = {28, 80, 132};
    static const uint8_t left[] = {7, 56, 109};
    static const uint8_t right[] = {51, 105, 155};
    char value[9];

    LCD_drawBlock(left[index], 53, right[index], 62, BG);
    if (empty) {
        centered(center[index], 54, "EMPTY", UI_RED, BG);
        return;
    }
    snprintf(value, sizeof(value), "%ug", (unsigned)grams);
    centered(center[index], 54, value, TEXT, BG);
}

static void draw_value(uint8_t y, uint16_t grams)
{
    char value[9];
    snprintf(value, sizeof(value), "%ug", (unsigned)grams);
    LCD_drawBlock(66, y, 154, y + 8, BG);
    LCD_drawString(69, y, value, TEXT, BG);
}

static void draw_menu(const CoffeeUIData *ui)
{
    static const uint8_t left[] = {4, 54, 108};
    static const uint8_t right[] = {52, 106, 157};
    uint8_t active = ui->stage == COFFEE_CONFIGURE;
    for (uint8_t i = 0; i < 3; ++i) {
        uint16_t color = ui->empty_item == i ? UI_RED :
                         active && ui->selected_item == (CoffeeUIItem)i ? UI_CYAN : DIM;
        border(left[i], 35, right[i], 65, color);
    }
}

static const char *status_message(const CoffeeUIData *ui)
{
    if (ui->message != 0) return ui->message;
    switch (ui->stage) {
    case COFFEE_TARE:      return "Empty scale + press";
    case COFFEE_WAIT_CUP:  return "Place cup on scale";
    case COFFEE_CONFIGURE: return ui->selected_item == COFFEE_ITEM_BREW ?
                                  "Press knob to brew" : "Adjust recipe";
    case COFFEE_BASELINE:  return "Measuring cup...";
    case COFFEE_BREWING:   return "Brewing...";
    case COFFEE_READY:     return "Ready - remove cup";
    case COFFEE_ERROR:     return "Stopped - press reset";
    case COFFEE_EMPTY:     return "Refill + press knob";
    default:               return "Unknown state";
    }
}

static void draw_status(const CoffeeUIData *ui)
{
    const char *message = status_message(ui);
    uint16_t color = DIM;
    char line[STATUS_CHARS + 1];
    size_t len = strlen(message);
    if (len > STATUS_CHARS) len = STATUS_CHARS;

    if (ui->stage == COFFEE_EMPTY) color = UI_RED;
    else if (ui->stage == COFFEE_ERROR) color = UI_YELLOW;
    else if (ui->stage == COFFEE_READY) color = UI_GREEN;
    else if (ui->stage == COFFEE_CONFIGURE &&
             ui->selected_item == COFFEE_ITEM_BREW) color = UI_CYAN;
    else if (ui->stage == COFFEE_BASELINE || ui->stage == COFFEE_BREWING)
        color = UI_YELLOW;

    border(6, 101, 153, 124, color);
    memset(line, ' ', STATUS_CHARS);
    memcpy(line + (STATUS_CHARS - len) / 2, message, len);
    line[STATUS_CHARS] = 0;
    LCD_drawString(8, 110, line, TEXT, PANEL);
}

void CoffeeUI_Init(void)
{
    LCD_setScreen(BG);            /* Full clear exactly once at startup. */
    LCD_drawString(8, 4, "MYBREW", MUTED, BG);
    LCD_drawBlock(6, 16, 153, 26, DIM);
    LCD_drawBlock(7, 17, 152, 25, BAR_BG);
    LCD_drawBlock(8, 34, 152, 34, DIM);

    centered(28, 42, "Water", TEXT, BG);
    centered(80, 42, "Coffee", TEXT, BG);
    centered(132, 42, "Milk", TEXT, BG);
    LCD_drawBlock(6, 69, 153, 69, DIM);
    LCD_drawString(8, 76, "Total:", MUTED, BG);
    LCD_drawString(8, 90, "Poured:", MUTED, BG);
    LCD_drawBlock(7, 102, 152, 123, PANEL);

    old_percent = 255;
    have_previous = 0;
    initialized = 1;
}

void CoffeeUI_Update(const CoffeeUIData *ui)
{
    if (ui == 0) return;
    if (!initialized) CoffeeUI_Init();

    uint8_t pct = percent(ui);
    bool stage_changed = !have_previous || ui->stage != previous.stage;
    bool selection_changed = !have_previous ||
                             ui->selected_item != previous.selected_item;
    bool empty_changed = !have_previous || ui->empty_item != previous.empty_item;

    if (pct != old_percent) draw_progress(pct);
    if (empty_changed || ui->water_g != previous.water_g)
        draw_mass(0, ui->water_g, ui->empty_item == 0);
    if (empty_changed || ui->coffee_g != previous.coffee_g)
        draw_mass(1, ui->coffee_g, ui->empty_item == 1);
    if (empty_changed || ui->milk_g != previous.milk_g)
        draw_mass(2, ui->milk_g, ui->empty_item == 2);
    if (!have_previous || recipe_total(ui) != recipe_total(&previous))
        draw_value(76, recipe_total(ui));
    if (!have_previous || ui->dispensed_g != previous.dispensed_g)
        draw_value(90, ui->dispensed_g);
    if (stage_changed || selection_changed || empty_changed) draw_menu(ui);
    if (stage_changed || selection_changed || ui->message != previous.message)
        draw_status(ui);

    previous = *ui;
    have_previous = 1;
}

void CoffeeUI_SetScreen(uint8_t on)
{
    static const uint8_t display_off[] = {ST7735_DISPOFF, 0, 0};
    static const uint8_t display_on[]  = {ST7735_DISPON, 0, 0};
    if (on) {
        sendCommands(display_on, 1);
        LCD_brightness(LCD_ON_BRIGHTNESS);
    } else {
        LCD_brightness(0);
        sendCommands(display_off, 1);
    }
}
