#ifndef INITIALIZING_SCREEN_H
#define INITIALIZING_SCREEN_H

#include "lvgl.h"
#include <stdbool.h>
#include <stdint.h>

typedef enum {
    UI_INIT_STEP_PENDING,
    UI_INIT_STEP_COMPLETE,
    UI_INIT_STEP_FAILED,
} ui_init_step_state_t;

#ifdef __cplusplus
extern "C" {
#endif

void ui_initializing_screen_init(void);
void ui_initializing_screen_update(ui_init_step_state_t wifi_state,
                                  uint8_t wifi_signal_level,
                                  ui_init_step_state_t time_state,
                                  ui_init_step_state_t battery_state);
bool ui_initializing_screen_i2c_ready(void);
void ui_initializing_screen_show_i2c(bool pcf8575_found, bool ina219_found,
                                     bool ft6336g_found, bool es8311_found);
void ui_initializing_screen_fail(const char *message);

#ifdef __cplusplus
}
#endif

#endif /* INITIALIZING_SCREEN_H */
