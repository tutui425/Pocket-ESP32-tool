// SPDX-License-Identifier: Apache-2.0
// Native Tactility app. This file is intended for Tactility/Source/app/pocketlauncher/
// in the matching Tactility source revision. Tactility's Source/*.cpp glob picks it up.
#include <app/event.h>
#include <app/manifest.h>
#include <app/scheduler.h>
#include <app/start.h>

#include <lvgl_window_manager/window_manager.h>
#include <lvgl.h>
#include <tactility/check.h>
#include <tactility/log.h>

namespace tt::app::pocketlauncher {

namespace {
constexpr auto* TAG = "PocketLauncher";
constexpr const char* APP_NOTES = "tactility.notes";
constexpr const char* APP_FILES = "tactility.files";
constexpr const char* APP_CALCULATOR = "tactility.pocketcalculator";
constexpr const char* APP_CONVERTER = "tactility.pocketconverter";

struct Context {
    uint32_t appInstanceId = 0;
};

bool launch(const char* appId) {
    AppStartContext context {};
    if (app_start_context_from_id(appId, &context) != ERROR_NONE) {
        LOG_W(TAG, "App is not registered: %s", appId);
        return false;
    }
    AppInstanceId instanceId = 0;
    const error_t result = app_start_with_context(&context, &instanceId);
    if (result != ERROR_NONE) {
        LOG_E(TAG, "Could not start %s (%d)", appId, static_cast<int>(result));
        return false;
    }
    return true;
}

void onTileClicked(lv_event_t* event) {
    const auto* appId = static_cast<const char*>(lv_event_get_user_data(event));
    if (appId != nullptr) {
        launch(appId);
    }
}

lv_obj_t* addTile(lv_obj_t* parent, const char* title, const char* subtitle, const char* appId, lv_color_t color) {
    lv_obj_t* button = lv_btn_create(parent);
    lv_obj_set_width(button, LV_PCT(100));
    lv_obj_set_height(button, 76);
    lv_obj_set_style_radius(button, 4, LV_PART_MAIN);
    lv_obj_set_style_bg_color(button, color, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(button, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_pad_all(button, 12, LV_PART_MAIN);
    lv_obj_set_flex_flow(button, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(button, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);

    lv_obj_t* label = lv_label_create(button);
    lv_label_set_text(label, title);
    lv_obj_set_style_text_color(label, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_text_font(label, LV_FONT_DEFAULT, LV_PART_MAIN);

    lv_obj_t* hint = lv_label_create(button);
    lv_label_set_text(hint, subtitle);
    lv_obj_set_style_text_color(hint, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_text_opa(hint, LV_OPA_80, LV_PART_MAIN);

    lv_obj_add_event_cb(button, onTileClicked, LV_EVENT_CLICKED, const_cast<char*>(appId));
    return button;
}

void createWidgets(lv_obj_t* parent, void*) {
    lv_obj_set_scrollbar_mode(parent, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_flex_flow(parent, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(parent, 12, LV_PART_MAIN);
    lv_obj_set_style_pad_row(parent, 10, LV_PART_MAIN);
    lv_obj_set_style_bg_color(parent, lv_color_hex(0x101820), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(parent, LV_OPA_COVER, LV_PART_MAIN);

    lv_obj_t* heading = lv_label_create(parent);
    lv_label_set_text(heading, "POCKET");
    lv_obj_set_style_text_color(heading, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_text_font(heading, LV_FONT_DEFAULT, LV_PART_MAIN);

    lv_obj_t* caption = lv_label_create(parent);
    lv_label_set_text(caption, "Tactility Pocket Edition");
    lv_obj_set_style_text_color(caption, lv_color_hex(0xB8C7D1), LV_PART_MAIN);

    addTile(parent, "Notas", "Bloco de notas integrado", APP_NOTES, lv_color_hex(0x0078D7));
    addTile(parent, "Arquivos", "Armazenamento do sistema", APP_FILES, lv_color_hex(0x008272));
    addTile(parent, "Calculadora", "Operações básicas", APP_CALCULATOR, lv_color_hex(0x6B4E9B));
    addTile(parent, "Conversor", "Temperatura e distância", APP_CONVERTER, lv_color_hex(0xC6532D));
    lv_obj_t* gallery = lv_label_create(parent);
    lv_label_set_text(gallery, "Galeria • em desenvolvimento");
    lv_obj_set_style_text_color(gallery, lv_color_hex(0xB8C7D1), LV_PART_MAIN);

    lv_obj_t* footer = lv_label_create(parent);
    lv_label_set_text(footer, "Aplicativos nativos • Metro UI");
    lv_obj_set_style_text_color(footer, lv_color_hex(0x80909A), LV_PART_MAIN);
}

void destroyWidgets(void*) {
    // Widgets are owned by the window manager and are destroyed with the window.
}

int32_t appMain(int, char**) {
    Context context {};
    context.appInstanceId = app_scheduler_current_app_id();

    TaskEventGroup eventGroup {};
    task_event_group_construct(&eventGroup);
    AppEventSubscription subscription {};
    check(app_event_subscribe(&subscription, &eventGroup) == ERROR_NONE);

    const WindowId window = window_manager_create_ext(context.appInstanceId, createWidgets, destroyWidgets, &context);

    bool shouldClose = false;
    while (!shouldClose) {
        task_event_group_wait_any(&eventGroup, nullptr, portMAX_DELAY);
        AppEvent event {};
        while (app_event_poll(&subscription, &event) == ERROR_NONE) {
            if (event.type == APP_EVENT_CLOSE) {
                shouldClose = true;
                break;
            }
        }
    }

    window_manager_remove(window);
    check(app_event_unsubscribe(&subscription) == ERROR_NONE);
    task_event_group_destruct(&eventGroup);
    return 0;
}
} // namespace

extern const ::AppManifest manifest = {
    .id = "tactility.pocketlauncher",
    .name = "Pocket Launcher",
    .category = APP_CATEGORY_SYSTEM,
    .location = { APP_LOCATION_MEMORY, reinterpret_cast<void*>(appMain) },
    .flags = 0,
    .stack = {}
};

} // namespace tt::app::pocketlauncher
