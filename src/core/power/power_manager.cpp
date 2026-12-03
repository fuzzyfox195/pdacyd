#include "power_manager.h"

#include "sleep_manager.h"
#include "../application_manager/application_manager.h"

#include <Arduino.h>
#include <esp_err.h>
#include <esp_wifi.h>

namespace {
bool modem_sleep_active;
}

extern "C" bool power_manager_request_sleep(power_sleep_mode_t mode)
{
    if (mode == POWER_MODEM_SLEEP) {
        const esp_err_t result = esp_wifi_set_ps(WIFI_PS_MIN_MODEM);
        if (result != ESP_OK && result != ESP_ERR_WIFI_NOT_INIT) {
            Serial.printf("[POWER] modem sleep failed: %s\n", esp_err_to_name(result));
            return false;
        }
        modem_sleep_active = result == ESP_OK;
        application_manager_prepare_sleep();
        return true;
    }

    if (mode != POWER_LIGHT_SLEEP && mode != POWER_DEEP_SLEEP) return false;
    if (mode == POWER_LIGHT_SLEEP && modem_sleep_active) {
        const esp_err_t result = esp_wifi_set_ps(WIFI_PS_NONE);
        if (result != ESP_OK) {
            Serial.printf("[POWER] could not disable modem sleep: %s\n",
                          esp_err_to_name(result));
            return false;
        }
        modem_sleep_active = false;
    }

    application_manager_prepare_sleep();
    if (mode == POWER_LIGHT_SLEEP) {
        const bool slept = sleep_manager_enter_light_sleep();
        if (!slept) application_manager_resume_after_sleep();
        return slept;
    }
    if (mode == POWER_DEEP_SLEEP) {
        const bool entered = sleep_manager_enter_deep_sleep();
        if (!entered) application_manager_resume_after_sleep();
        return entered;
    }
    return false;
}

extern "C" bool power_manager_resume_from_lock(void)
{
    if (!modem_sleep_active) return true;
    const esp_err_t result = esp_wifi_set_ps(WIFI_PS_NONE);
    if (result != ESP_OK) {
        Serial.printf("[POWER] could not resume Wi-Fi from modem sleep: %s\n",
                      esp_err_to_name(result));
        return false;
    }
    modem_sleep_active = false;
    return true;
}

extern "C" void power_manager_request_deep_sleep(void)
{
    (void)power_manager_request_sleep(POWER_DEEP_SLEEP);
}
