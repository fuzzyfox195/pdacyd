#include "sleep_options.h"

#include "../../../core/display/display_manager.h"
#include "../../../core/power/power_manager.h"
#include "../../../core/screen_manager/screen_manager.h"
#include "../../assets/include_theme.h"
#include "../../status_bar/status_bar.h"

namespace {
lv_obj_t *options_screen;
lv_obj_t *status_label;

void lockAfterSleepAsync(void *user_data);

void modeClicked(lv_event_t *event)
{
    const power_sleep_mode_t mode = static_cast<power_sleep_mode_t>(
        reinterpret_cast<uintptr_t>(lv_event_get_user_data(event)));
    const bool success = power_manager_request_sleep(mode);
    if (status_label == nullptr) return;
    if (success && (mode == POWER_MODEM_SLEEP || mode == POWER_LIGHT_SLEEP)) {
        sleep_options_lock_after_sleep(true);
        return;
    }
    if (!success) {
        lv_label_set_text(status_label, "Power mode failed. Check device state.");
    } else if (mode == POWER_MODEM_SLEEP) {
        lv_label_set_text(status_label, "Wi-Fi modem sleep enabled.");
    } else if (mode == POWER_LIGHT_SLEEP) {
        lv_label_set_text(status_label, "Awake. Sleep button woke the PDA.");
    }
}

void createButton(lv_obj_t *parent, const char *text, lv_coord_t y,
                  lv_event_cb_t callback, void *user_data)
{
    lv_obj_t *button = lv_btn_create(parent);
    lv_obj_set_size(button, 130, 40);
    lv_obj_align(button, LV_ALIGN_TOP_LEFT, 10, y);
    lv_obj_set_style_bg_color(button, lv_color_hex(0x008D34), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(button, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(button, 9, LV_PART_MAIN);
    lv_obj_add_event_cb(button, callback, LV_EVENT_CLICKED, user_data);
    lv_obj_t *label = lv_label_create(button);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_color(label, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_18, LV_PART_MAIN);
    lv_obj_center(label);
}

void lockAfterSleepAsync(void *user_data)
{
    const bool sleep_display = reinterpret_cast<uintptr_t>(user_data) != 0;
    options_screen = nullptr;
    status_label = nullptr;
    screen_manager_show_sleep_lock();
    if (sleep_display) display_manager_sleep();
}
} // namespace

extern "C" bool sleep_options_show(void)
{
    if (screen_manager_has_modal()) return false;
    options_screen = lv_obj_create(NULL);
    if (options_screen == nullptr) return false;
    lv_obj_clear_flag(options_screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(options_screen, COLOR_BACKGROUND, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(options_screen, LV_OPA_COVER, LV_PART_MAIN);
    ui_status_bar_create(options_screen);

    lv_obj_t *title = lv_label_create(options_screen);
    lv_label_set_text(title, "Sleep and Power off");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_22, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, COLOR_MAIN_CONTENT, LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, 12, 29);

    createButton(options_screen, "Lock screen", 69, modeClicked,
                 reinterpret_cast<void *>(static_cast<uintptr_t>(POWER_MODEM_SLEEP)));
    createButton(options_screen, "Sleep", 119, modeClicked,
                 reinterpret_cast<void *>(static_cast<uintptr_t>(POWER_LIGHT_SLEEP)));
    createButton(options_screen, "Power off", 169, modeClicked,
                 reinterpret_cast<void *>(static_cast<uintptr_t>(POWER_DEEP_SLEEP)));

    lv_obj_t *lock_help = lv_label_create(options_screen);
    lv_label_set_text(lock_help, "Wireless standby.\nHome opens Lock screen.");
    lv_obj_set_width(lock_help, 152);
    lv_obj_set_style_text_font(lock_help, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(lock_help, COLOR_MAIN_CONTENT, LV_PART_MAIN);
    lv_obj_align(lock_help, LV_ALIGN_TOP_LEFT, 157, 71);

    lv_obj_t *sleep_help = lv_label_create(options_screen);
    lv_label_set_text(sleep_help, "Hold Sleep for 3 seconds\nto sleep immediately.");
    lv_obj_set_width(sleep_help, 152);
    lv_obj_set_style_text_font(sleep_help, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(sleep_help, COLOR_MAIN_CONTENT, LV_PART_MAIN);
    lv_obj_align(sleep_help, LV_ALIGN_TOP_LEFT, 157, 121);

    lv_obj_t *power_help = lv_label_create(options_screen);
    lv_label_set_text(power_help, "Press Reset on the back\nto restart the device.");
    lv_obj_set_width(power_help, 152);
    lv_obj_set_style_text_font(power_help, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(power_help, COLOR_MAIN_CONTENT, LV_PART_MAIN);
    lv_obj_align(power_help, LV_ALIGN_TOP_LEFT, 157, 171);

    status_label = lv_label_create(options_screen);
    lv_label_set_text(status_label, "Back button returns to the previous screen.");
    lv_obj_set_width(status_label, 296);
    lv_obj_set_style_text_align(status_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_color(status_label, COLOR_HINT_GRAY, LV_PART_MAIN);
    lv_obj_set_style_text_font(status_label, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_align(status_label, LV_ALIGN_BOTTOM_MID, 0, -4);

    if (!screen_manager_push_modal(options_screen)) {
        lv_obj_del(options_screen);
        options_screen = nullptr;
        status_label = nullptr;
        return false;
    }
    return true;
}

extern "C" void sleep_options_close(void)
{
    if (!screen_manager_has_modal()) return;
    (void)screen_manager_pop_modal();
    options_screen = nullptr;
    status_label = nullptr;
}

extern "C" void sleep_options_lock_after_sleep(bool sleep_display)
{
    lv_async_call(lockAfterSleepAsync,
                  reinterpret_cast<void *>(static_cast<uintptr_t>(sleep_display)));
}
