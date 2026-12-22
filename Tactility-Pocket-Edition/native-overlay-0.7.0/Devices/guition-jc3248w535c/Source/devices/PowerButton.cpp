#include "PowerButton.h"

#include <Tactility/app/App.h>
#include <driver/gpio.h>
#include <esp_sleep.h>
#include <esp_system.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <lvgl.h>

namespace {
constexpr gpio_num_t POWER_KEY_GPIO = GPIO_NUM_6;
constexpr TickType_t POLL_TICKS = pdMS_TO_TICKS(25);
constexpr TickType_t DEBOUNCE_TICKS = pdMS_TO_TICKS(40);
constexpr TickType_t LONG_PRESS_TICKS = pdMS_TO_TICKS(1500);

void lockPocketUi(void*) {
    tt::app::stopAll("PocketLauncher");
    tt::app::start("PocketLauncher");
}

void enterDeepSleep(lv_event_t*) {
    // Wait for the physical key to be released before arming active-low wake.
    while (gpio_get_level(POWER_KEY_GPIO) == 0) {
        vTaskDelay(POLL_TICKS);
    }
    esp_sleep_enable_ext0_wakeup(POWER_KEY_GPIO, 0);
    esp_deep_sleep_start();
}

void restartDevice(lv_event_t*) {
    esp_restart();
}

void enterLightSleep(lv_event_t*) {
    // Do not arm a low-level wake source while the key is still held.
    while (gpio_get_level(POWER_KEY_GPIO) == 0) {
        vTaskDelay(POLL_TICKS);
    }
    esp_sleep_enable_ext0_wakeup(POWER_KEY_GPIO, 0);
    // Light sleep preserves RAM and resumes this callback after GPIO6 wakes it.
    esp_light_sleep_start();
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
}


void closePowerMenu(lv_event_t* event) {
    lv_obj_t* menu = static_cast<lv_obj_t*>(lv_event_get_user_data(event));
    if (menu != nullptr) lv_obj_delete(menu);
}

void showPowerMenu(void*) {
    lv_obj_t* screen = lv_screen_active();
    if (screen == nullptr) return;

    lv_obj_t* menu = lv_obj_create(screen);
    lv_obj_set_size(menu, 260, 220);
    lv_obj_center(menu);
    lv_obj_set_style_pad_all(menu, 16, 0);
    lv_obj_set_style_radius(menu, 14, 0);
    lv_obj_set_style_bg_opa(menu, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(menu, lv_color_hex(0x14243A), 0);
    lv_obj_set_style_border_width(menu, 1, 0);
    lv_obj_set_style_border_color(menu, lv_color_hex(0x3D668F), 0);
    lv_obj_set_flex_flow(menu, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(menu, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(menu, 10, 0);

    lv_obj_t* title = lv_label_create(menu);
    lv_label_set_text(title, "Energia");
    lv_obj_set_style_text_color(title, lv_color_white(), 0);

    lv_obj_t* restart = lv_button_create(menu);
    lv_obj_set_width(restart, LV_PCT(100));
    lv_obj_t* restart_label = lv_label_create(restart);
    lv_label_set_text(restart_label, "Reiniciar");
    lv_obj_center(restart_label);
    lv_obj_add_event_cb(restart, restartDevice, LV_EVENT_CLICKED, nullptr);

    lv_obj_t* sleep = lv_button_create(menu);
    lv_obj_set_width(sleep, LV_PCT(100));
    lv_obj_t* sleep_label = lv_label_create(sleep);
    lv_label_set_text(sleep_label, "Desligar / Deep Sleep");
    lv_obj_center(sleep_label);
    lv_obj_add_event_cb(sleep, enterDeepSleep, LV_EVENT_CLICKED, nullptr);

    lv_obj_t* lightSleep = lv_button_create(menu);
    lv_obj_set_width(lightSleep, LV_PCT(100));
    lv_obj_t* lightSleepLabel = lv_label_create(lightSleep);
    lv_label_set_text(lightSleepLabel, "Suspender (Light Sleep)");
    lv_obj_center(lightSleepLabel);
    lv_obj_add_event_cb(lightSleep, enterLightSleep, LV_EVENT_CLICKED, nullptr);

    lv_obj_t* cancel = lv_button_create(menu);
    lv_obj_set_width(cancel, LV_PCT(100));
    lv_obj_t* cancel_label = lv_label_create(cancel);
    lv_label_set_text(cancel_label, "Cancelar");
    lv_obj_center(cancel_label);
    lv_obj_add_event_cb(cancel, closePowerMenu, LV_EVENT_CLICKED, menu);
}

void powerKeyTask(void*) {
    bool stablePressed = false;
    bool candidatePressed = false;
    TickType_t candidateSince = xTaskGetTickCount();
    TickType_t pressedAt = 0;
    bool longPressHandled = false;

    for (;;) {
        const bool rawPressed = gpio_get_level(POWER_KEY_GPIO) == 0;
        const TickType_t now = xTaskGetTickCount();

        if (rawPressed != candidatePressed) {
            candidatePressed = rawPressed;
            candidateSince = now;
        }

        if (candidatePressed != stablePressed &&
            (now - candidateSince) >= DEBOUNCE_TICKS) {
            stablePressed = candidatePressed;
            if (stablePressed) {
                pressedAt = now;
                longPressHandled = false;
            } else if (!longPressHandled) {
                lv_async_call(lockPocketUi, nullptr);
            }
        }

        if (stablePressed && !longPressHandled &&
            (now - pressedAt) >= LONG_PRESS_TICKS) {
            longPressHandled = true;
            // The menu is created on the LVGL thread, never from this task.
            lv_async_call(showPowerMenu, nullptr);
        }
        vTaskDelay(POLL_TICKS);
    }
}
} // namespace

bool initPocketPowerButton() {
    gpio_config_t config{};
    config.pin_bit_mask = 1ULL << POWER_KEY_GPIO;
    config.mode = GPIO_MODE_INPUT;
    config.pull_up_en = GPIO_PULLUP_ENABLE;
    config.pull_down_en = GPIO_PULLDOWN_DISABLE;
    config.intr_type = GPIO_INTR_DISABLE;
    if (gpio_config(&config) != ESP_OK) return false;

    TaskHandle_t task = nullptr;
    return xTaskCreate(powerKeyTask, "pocket_power_key", 4096, nullptr,
        tskIDLE_PRIORITY + 1, &task) == pdPASS;
}
