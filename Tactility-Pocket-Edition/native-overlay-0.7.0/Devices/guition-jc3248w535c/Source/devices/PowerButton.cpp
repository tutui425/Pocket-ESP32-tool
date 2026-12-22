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
    // Recreate the launcher instance so its in-memory unlocked state is reset.
    tt::app::stopAll("PocketLauncher");
    tt::app::start("PocketLauncher");
}

void powerKeyTask(void*) {
    bool wasPressed = false;
    TickType_t pressedAt = 0;
    TickType_t changedAt = xTaskGetTickCount();
    bool longPressHandled = false;

    for (;;) {
        const bool pressed = gpio_get_level(POWER_KEY_GPIO) == 0;
        const TickType_t now = xTaskGetTickCount();

        if (pressed != wasPressed) {
            if ((now - changedAt) >= DEBOUNCE_TICKS) {
                wasPressed = pressed;
                changedAt = now;
                if (pressed) {
                    pressedAt = now;
                    longPressHandled = false;
                } else if (!longPressHandled) {
                    // LVGL/app-stack operations must run on the UI task.
                    lv_async_call(lockPocketUi, nullptr);
                }
            }
        } else {
            changedAt = now;
        }

        if (wasPressed && !longPressHandled && (now - pressedAt) >= LONG_PRESS_TICKS) {
            longPressHandled = true;
            // Require release before entering deep sleep to prevent immediate wake.
            while (gpio_get_level(POWER_KEY_GPIO) == 0) {
                vTaskDelay(POLL_TICKS);
            }
            esp_sleep_enable_ext0_wakeup(POWER_KEY_GPIO, 0);
            esp_deep_sleep_start();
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
    return xTaskCreate(powerKeyTask, "pocket_power_key", 3072, nullptr,
        tskIDLE_PRIORITY + 1, &task) == pdPASS;
}
