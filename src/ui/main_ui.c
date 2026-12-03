#include "main_ui.h"
#include "include_screen.h"
#include "assets/include_theme.h"
#include "screens/initializing/initializing_screen.h"
#include "../core/application_manager/application_manager.h"
#include "../core/screen_manager/screen_manager.h"

lv_obj_t * ui_lock_screen;
lv_obj_t * ui_start_screen;
lv_obj_t * ui_initializing_screen;
ui_theme_type_t ui_theme_current_type = UI_THEME_LIGHT;


void ui_init(void)
{
    application_manager_init();
    lv_disp_t * dispp = lv_disp_get_default();
    lv_theme_t * theme = lv_theme_default_init(
        dispp, COLOR_PRIMARY, COLOR_SECONDARY,
        ui_theme_get_current_palette()->dark_mode, &lv_font_montserrat_14);
    lv_disp_set_theme(dispp, theme);

    ui_initializing_screen_init();
    ui_lock_screen_screen_init();
    ui_start_screen_screen_init();
    screen_manager_show_initializing();
}
