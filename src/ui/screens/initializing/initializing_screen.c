#include "initializing_screen.h"

#include "../../assets/include_theme.h"
#include "../../../core/screen_manager/screen_manager.h"
#include "../../main_ui.h"
#include "../../../../include/lcd_pins.h"

#define INITIALIZING_EXIT_DELAY_MS 900U

typedef struct {
    lv_obj_t *spinner;
    lv_obj_t *complete_icon;
    lv_obj_t *failed_icon;
} init_indicator_t;

static init_indicator_t indicators[3];
static init_indicator_t i2c_indicators[4];
static lv_obj_t *wifi_bars[4];
static lv_obj_t *failure_label;
static lv_obj_t *i2c_screen;
static bool terminal_state;
static bool terminal_timer_started;
static bool first_page_complete_timer_started;
static bool first_page_i2c_ready;
static uint32_t terminal_started_at;
static uint32_t first_page_complete_at;

static lv_obj_t *create_indicator(lv_obj_t *parent, lv_coord_t y,
                                  init_indicator_t *indicator)
{
    lv_obj_t *spinner = lv_spinner_create(parent, 850, 65);
    lv_obj_set_size(spinner, 20, 20);
    lv_obj_align(spinner, LV_ALIGN_TOP_LEFT, 20, y);
    lv_obj_set_style_bg_opa(spinner, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_arc_width(spinner, 2, LV_PART_MAIN);
    lv_obj_set_style_arc_color(spinner, lv_color_hex(0xD9D9D9), LV_PART_MAIN);
    lv_obj_set_style_arc_width(spinner, 2, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(spinner, lv_color_hex(0x159150), LV_PART_INDICATOR);

    lv_obj_t *complete = lv_obj_create(parent);
    lv_obj_remove_style_all(complete);
    lv_obj_set_size(complete, 20, 20);
    lv_obj_align(complete, LV_ALIGN_TOP_LEFT, 20, y);
    lv_obj_set_style_bg_color(complete, lv_color_hex(0x159150), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(complete, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(complete, 4, LV_PART_MAIN);
    lv_obj_clear_flag(complete, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *check = lv_label_create(complete);
    lv_label_set_text(check, LV_SYMBOL_OK);
    lv_obj_set_style_text_color(check, lv_color_white(), LV_PART_MAIN);
    lv_obj_center(check);
    lv_obj_add_flag(complete, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *failed = lv_obj_create(parent);
    lv_obj_remove_style_all(failed);
    lv_obj_set_size(failed, 20, 20);
    lv_obj_align(failed, LV_ALIGN_TOP_LEFT, 20, y);
    lv_obj_set_style_bg_color(failed, lv_palette_main(LV_PALETTE_RED), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(failed, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(failed, 4, LV_PART_MAIN);
    lv_obj_clear_flag(failed, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *error = lv_label_create(failed);
    lv_label_set_text(error, "!");
    lv_obj_set_style_text_color(error, lv_color_white(), LV_PART_MAIN);
    lv_obj_center(error);
    lv_obj_add_flag(failed, LV_OBJ_FLAG_HIDDEN);

    indicator->spinner = spinner;
    indicator->complete_icon = complete;
    indicator->failed_icon = failed;
    return spinner;
}

static void update_indicator_slot(init_indicator_t *indicator,
                                  ui_init_step_state_t state)
{
    if (indicator->spinner == NULL) return;

    if (state == UI_INIT_STEP_COMPLETE) {
        lv_obj_add_flag(indicator->spinner, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(indicator->complete_icon, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(indicator->failed_icon, LV_OBJ_FLAG_HIDDEN);
    } else if (state == UI_INIT_STEP_FAILED) {
        lv_obj_add_flag(indicator->spinner, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(indicator->complete_icon, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(indicator->failed_icon, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_clear_flag(indicator->spinner, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(indicator->complete_icon, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(indicator->failed_icon, LV_OBJ_FLAG_HIDDEN);
    }
}

static void update_indicator(uint8_t index, ui_init_step_state_t state)
{
    if (index < 3) update_indicator_slot(&indicators[index], state);
}

static void update_wifi_bars(bool connected, uint8_t signal_level)
{
    if (signal_level > 4) signal_level = 4;
    for (uint8_t i = 0; i < 4; ++i) {
        lv_obj_set_style_bg_color(wifi_bars[i],
                                  connected && i < signal_level
                                      ? lv_color_hex(0x159150)
                                      : lv_color_hex(0xD9D9D9),
                                  LV_PART_MAIN);
    }
}

void ui_initializing_screen_init(void)
{
    terminal_state = false;
    terminal_timer_started = false;
    first_page_complete_timer_started = false;
    first_page_i2c_ready = false;
    terminal_started_at = 0;
    first_page_complete_at = 0;
    failure_label = NULL;
    for (uint8_t i = 0; i < 3; ++i) indicators[i] = (init_indicator_t){0};
    for (uint8_t i = 0; i < 4; ++i) i2c_indicators[i] = (init_indicator_t){0};
    i2c_screen = NULL;

    ui_initializing_screen = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_initializing_screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(ui_initializing_screen, COLOR_BACKGROUND, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(ui_initializing_screen, LV_OPA_COVER, LV_PART_MAIN);

    lv_obj_t *title = lv_label_create(ui_initializing_screen);
    lv_label_set_text(title, "Booting and Initializing ...");
    lv_obj_set_width(title, SCREEN_WIDTH - 36);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, COLOR_MAIN_CONTENT, LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, 18, 30);

    const char *step_names[] = {
        "Connecting to Wi-Fi",
        "Getting time",
        "Starting battery service",
    };
    const lv_coord_t row_y[] = {72, 108, 144};
    for (uint8_t i = 0; i < 3; ++i) {
        (void)create_indicator(ui_initializing_screen, row_y[i], &indicators[i]);
        lv_obj_t *label = lv_label_create(ui_initializing_screen);
        lv_label_set_text(label, step_names[i]);
        lv_obj_set_style_text_font(label, &lv_font_montserrat_18, LV_PART_MAIN);
        lv_obj_set_style_text_color(label, COLOR_MAIN_CONTENT, LV_PART_MAIN);
        lv_obj_align(label, LV_ALIGN_TOP_LEFT, 50, row_y[i] - 1);
    }

    const lv_coord_t heights[] = {6, 10, 14, 18};
    for (uint8_t i = 0; i < 4; ++i) {
        wifi_bars[i] = lv_obj_create(ui_initializing_screen);
        lv_obj_remove_style_all(wifi_bars[i]);
        lv_obj_set_size(wifi_bars[i], 5, heights[i]);
        lv_obj_align(wifi_bars[i], LV_ALIGN_TOP_RIGHT, -24 + i * 7, 74 + 18 - heights[i]);
        lv_obj_set_style_bg_color(wifi_bars[i], lv_color_hex(0xD9D9D9), LV_PART_MAIN);
        lv_obj_set_style_bg_opa(wifi_bars[i], LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_set_style_radius(wifi_bars[i], 1, LV_PART_MAIN);
        lv_obj_clear_flag(wifi_bars[i], LV_OBJ_FLAG_SCROLLABLE);
    }

    failure_label = lv_label_create(ui_initializing_screen);
    lv_obj_set_width(failure_label, SCREEN_WIDTH - 36);
    lv_label_set_long_mode(failure_label, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(failure_label, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(failure_label, lv_palette_main(LV_PALETTE_RED), LV_PART_MAIN);
    lv_obj_align(failure_label, LV_ALIGN_BOTTOM_LEFT, 18, -28);
    lv_obj_add_flag(failure_label, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *footer = lv_label_create(ui_initializing_screen);
    lv_label_set_text(footer, "Logs: Start menu > System log");
    lv_obj_set_style_text_font(footer, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(footer, COLOR_HINT_GRAY, LV_PART_MAIN);
    lv_obj_align(footer, LV_ALIGN_BOTTOM_LEFT, 18, -7);

    i2c_screen = lv_obj_create(NULL);
    lv_obj_clear_flag(i2c_screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(i2c_screen, COLOR_BACKGROUND, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(i2c_screen, LV_OPA_COVER, LV_PART_MAIN);

    title = lv_label_create(i2c_screen);
    lv_label_set_text(title, "Checking I2C devices");
    lv_obj_set_width(title, SCREEN_WIDTH - 36);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, COLOR_MAIN_CONTENT, LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, 18, 30);

    const char *i2c_names[] = {
        "PCF8575  0x20", "INA219   0x40", "FT6336G  0x38", "ES8311   0x18",
    };
    const lv_coord_t i2c_row_y[] = {72, 108, 144, 180};
    for (uint8_t i = 0; i < 4; ++i) {
        (void)create_indicator(i2c_screen, i2c_row_y[i], &i2c_indicators[i]);
        lv_obj_t *label = lv_label_create(i2c_screen);
        lv_label_set_text(label, i2c_names[i]);
        lv_obj_set_style_text_font(label, &lv_font_montserrat_18, LV_PART_MAIN);
        lv_obj_set_style_text_color(label, COLOR_MAIN_CONTENT, LV_PART_MAIN);
        lv_obj_align(label, LV_ALIGN_TOP_LEFT, 50, i2c_row_y[i] - 1);
    }

    footer = lv_label_create(i2c_screen);
    lv_label_set_text(footer, "Logs: Start menu > System log");
    lv_obj_set_style_text_font(footer, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(footer, COLOR_HINT_GRAY, LV_PART_MAIN);
    lv_obj_align(footer, LV_ALIGN_BOTTOM_LEFT, 18, -7);
}

void ui_initializing_screen_update(ui_init_step_state_t wifi_state,
                                  uint8_t wifi_signal_level,
                                  ui_init_step_state_t time_state,
                                  ui_init_step_state_t battery_state)
{
    if (ui_initializing_screen == NULL ||
        (lv_scr_act() != ui_initializing_screen && lv_scr_act() != i2c_screen)) return;
    if (terminal_state) {
        if (terminal_timer_started &&
            (uint32_t)(lv_tick_get() - terminal_started_at) >= INITIALIZING_EXIT_DELAY_MS) {
            if (lv_scr_act() == ui_initializing_screen) {
                first_page_i2c_ready = true;
            } else {
                screen_manager_show_boot_lock();
            }
        }
        return;
    }

    update_indicator(0, wifi_state);
    update_indicator(1, time_state);
    update_indicator(2, battery_state);
    update_wifi_bars(wifi_state == UI_INIT_STEP_COMPLETE, wifi_signal_level);

    const bool failed = wifi_state == UI_INIT_STEP_FAILED ||
                        time_state == UI_INIT_STEP_FAILED ||
                        battery_state == UI_INIT_STEP_FAILED;
    const bool complete = wifi_state == UI_INIT_STEP_COMPLETE &&
                          time_state == UI_INIT_STEP_COMPLETE &&
                          battery_state == UI_INIT_STEP_COMPLETE;
    if (failed) {
        terminal_state = true;
        terminal_timer_started = true;
        terminal_started_at = lv_tick_get();
        lv_label_set_text(failure_label, "A service failed. Checking I2C...");
        lv_obj_clear_flag(failure_label, LV_OBJ_FLAG_HIDDEN);
    } else if (complete) {
        if (!first_page_complete_timer_started) {
            first_page_complete_timer_started = true;
            first_page_complete_at = lv_tick_get();
        } else if ((uint32_t)(lv_tick_get() - first_page_complete_at) >=
                   INITIALIZING_EXIT_DELAY_MS) {
            first_page_i2c_ready = true;
        }
    } else {
        first_page_complete_timer_started = false;
    }
}

bool ui_initializing_screen_i2c_ready(void)
{
    return first_page_i2c_ready;
}

void ui_initializing_screen_show_i2c(bool pcf8575_found, bool ina219_found,
                                     bool ft6336g_found, bool es8311_found)
{
    if (i2c_screen == NULL || lv_scr_act() == i2c_screen) return;
    const bool found[] = {pcf8575_found, ina219_found, ft6336g_found, es8311_found};
    for (uint8_t i = 0; i < 4; ++i) {
        update_indicator_slot(&i2c_indicators[i],
                              found[i] ? UI_INIT_STEP_COMPLETE : UI_INIT_STEP_FAILED);
    }
    terminal_state = true;
    terminal_timer_started = true;
    terminal_started_at = lv_tick_get();
    screen_manager_show(i2c_screen);
}

void ui_initializing_screen_fail(const char *message)
{
    if (ui_initializing_screen == NULL || terminal_state) return;
    terminal_state = true;
    terminal_timer_started = true;
    terminal_started_at = lv_tick_get();
    lv_label_set_text(failure_label, message != NULL
        ? message : "System startup failed. Checking I2C...");
    lv_obj_clear_flag(failure_label, LV_OBJ_FLAG_HIDDEN);
    for (uint8_t i = 0; i < 3; ++i) update_indicator(i, UI_INIT_STEP_FAILED);
}
