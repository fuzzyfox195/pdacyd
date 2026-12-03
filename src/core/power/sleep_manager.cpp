#include "sleep_manager.h"

#include "../display/display_manager.h"
#include "../../../include/input_pins.h"
#include "../../ui/main_ui.h"

#include <Arduino.h>
#include <driver/gpio.h>
#include <esp_err.h>
#include <esp_sleep.h>

namespace {
bool sleep_button_wakeup;

bool prepareSleepButtonWake(void)
{
    pinMode(SLEEP_BUTTON_GPIO, INPUT_PULLUP);
    esp_err_t result = gpio_wakeup_enable(static_cast<gpio_num_t>(SLEEP_BUTTON_GPIO),
                                          GPIO_INTR_LOW_LEVEL);
    if (result == ESP_OK) result = esp_sleep_enable_gpio_wakeup();
    if (result != ESP_OK) {
        Serial.printf("[POWER] GPIO light-sleep wake setup failed: %s\n",
                      esp_err_to_name(result));
        return false;
    }
    return true;
}

bool waitForSleepButtonRelease(const char *mode_name)
{
    const uint32_t release_wait_started = millis();
    while (digitalRead(SLEEP_BUTTON_GPIO) == LOW &&
           static_cast<uint32_t>(millis() - release_wait_started) < SLEEP_RELEASE_TIMEOUT_MS) {
        delay(10);
    }
    if (digitalRead(SLEEP_BUTTON_GPIO) == LOW) {
        Serial.printf("[POWER] Sleep button stayed held; %s cancelled to prevent wake loop\n",
                      mode_name);
        return false;
    }
    return true;
}
} // namespace

extern "C" void sleep_manager_initialize(void)
{
    const esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
    sleep_button_wakeup = cause == ESP_SLEEP_WAKEUP_EXT1;
    Serial.printf("[POWER] boot wake cause=%d%s\n", static_cast<int>(cause),
                  sleep_button_wakeup ? " (Sleep button)" : "");
    pinMode(SLEEP_BUTTON_GPIO, INPUT_PULLUP);
}

extern "C" bool sleep_manager_woke_from_sleep_button(void)
{
    return sleep_button_wakeup;
}

extern "C" bool sleep_manager_enter_light_sleep(void)
{
    pinMode(SLEEP_BUTTON_GPIO, INPUT_PULLUP);
    if (!waitForSleepButtonRelease("Light sleep")) return false;
    if (!prepareSleepButtonWake()) return false;
    display_manager_sleep();
    delay(20);
    const esp_err_t result = esp_light_sleep_start();
    gpio_wakeup_disable(static_cast<gpio_num_t>(SLEEP_BUTTON_GPIO));
    display_manager_wake();
    if (result != ESP_OK) {
        Serial.printf("[POWER] light sleep failed: %s\n", esp_err_to_name(result));
        return false;
    }
    return true;
}

extern "C" bool sleep_manager_enter_deep_sleep(void)
{
    display_manager_sleep();
    Serial.println("[POWER] deep sleep entered; press Reset to restart");
    Serial.flush();
    esp_deep_sleep_start();
    return true;
}
