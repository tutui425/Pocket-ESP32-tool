// SPDX-License-Identifier: Apache-2.0
// Pocket Edition launcher for the Tactility 0.7.0 App API.
#include <Tactility/app/App.h>
#include <Tactility/app/AppManifest.h>
#include <Tactility/app/AppRegistration.h>
#include <Tactility/lvgl_module.h>
#include <lvgl.h>
#include <memory>
#include <vector>

namespace tt::app::pocketlauncher {

class PocketLauncherApp final : public App {
    static void onAppPressed(lv_event_t* event) {
        const auto* appId = static_cast<const char*>(lv_event_get_user_data(event));
        if (appId != nullptr) app::start(appId);
    }

public:
    void onShow(AppContext&, lv_obj_t* parent) override {
        lv_obj_set_flex_flow(parent, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_all(parent, 12, LV_STATE_DEFAULT);
        lv_obj_set_style_pad_row(parent, 8, LV_STATE_DEFAULT);

        auto* title = lv_label_create(parent);
        lv_label_set_text(title, "POCKET");
        lv_obj_set_style_text_font(title, lvgl_get_text_font(FONT_SIZE_LARGE), LV_STATE_DEFAULT);
        auto* subtitle = lv_label_create(parent);
        lv_label_set_text(subtitle, "Aplicativos");

        // Keep the manifest snapshot alive while button callbacks use appId strings.
        static std::vector<std::shared_ptr<AppManifest>> manifests;
        manifests = getAppManifests();

        auto* grid = lv_obj_create(parent);
        lv_obj_set_width(grid, LV_PCT(100));
        lv_obj_set_flex_grow(grid, 1);
        lv_obj_set_flex_flow(grid, LV_FLEX_FLOW_ROW_WRAP);
        lv_obj_set_style_pad_all(grid, 0, LV_STATE_DEFAULT);
        lv_obj_set_style_pad_row(grid, 8, LV_STATE_DEFAULT);
        lv_obj_set_style_pad_column(grid, 8, LV_STATE_DEFAULT);

        for (const auto& manifest : manifests) {
            if (!manifest || manifest->appId.empty() || manifest->appId == "PocketLauncher") continue;
            if ((manifest->appFlags & AppManifest::Flags::Hidden) != 0) continue;
            auto* tile = lv_btn_create(grid);
            lv_obj_set_size(tile, 136, 76);
            lv_obj_set_style_radius(tile, 2, LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(tile, lv_color_hex(0x0078D7), LV_STATE_DEFAULT);
            lv_obj_add_event_cb(tile, onAppPressed, LV_EVENT_SHORT_CLICKED,
                const_cast<char*>(manifest->appId.c_str()));
            auto* label = lv_label_create(tile);
            lv_label_set_text(label, manifest->appName.c_str());
            lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_DOT);
            lv_obj_set_width(label, LV_PCT(100));
            lv_obj_center(label);
        }
    }
};

extern const AppManifest manifest = {
    .appId = "PocketLauncher",
    .appName = "Pocket Launcher",
    .appCategory = Category::System,
    .appFlags = AppManifest::Flags::Hidden,
    .createApp = create<PocketLauncherApp>
};

} // namespace tt::app::pocketlauncher
