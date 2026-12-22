// SPDX-License-Identifier: Apache-2.0
// Pocket Edition launcher targeting the Tactility 0.7.0 app API.
#include <Tactility/app/App.h>
#include <Tactility/app/AppContext.h>
#include <Tactility/app/AppManifest.h>
#include <Tactility/app/AppRegistration.h>
#include <tactility/lvgl_fonts.h>
#include <tactility/lvgl_module.h>

#include <lvgl.h>
#include <algorithm>
#include <memory>
#include <vector>

namespace tt::app::pocketlauncher {

namespace {
struct TileContext {
    std::shared_ptr<AppManifest> manifest;
};

void onAppPressed(lv_event_t* event) {
    const auto* context = static_cast<const TileContext*>(lv_event_get_user_data(event));
    if (context != nullptr && context->manifest && !context->manifest->appId.empty()) {
        start(context->manifest->appId);
    }
}

void onTileDeleted(lv_event_t* event) {
    delete static_cast<TileContext*>(lv_event_get_user_data(event));
}

void addTile(lv_obj_t* parent, const std::shared_ptr<AppManifest>& manifest) {
    auto* tile = lv_btn_create(parent);
    lv_obj_set_size(tile, 136, 76);
    lv_obj_set_style_radius(tile, 2, LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(tile, lv_color_hex(0x0078D7), LV_STATE_DEFAULT);
    auto* context = new TileContext{manifest};
    lv_obj_add_event_cb(tile, onTileDeleted, LV_EVENT_DELETE, context);
    lv_obj_add_event_cb(tile, onAppPressed, LV_EVENT_SHORT_CLICKED, context);

    auto* label = lv_label_create(tile);
    lv_label_set_text(label, manifest->appName.c_str());
    lv_label_set_long_mode(label, LV_LABEL_LONG_DOT);
    lv_obj_set_width(label, LV_PCT(100));
    lv_obj_center(label);
}
} // namespace

class PocketLauncherApp final : public App {
public:
    void onShow(AppContext&, lv_obj_t* parent) override {
        lv_obj_set_flex_flow(parent, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_all(parent, 10, LV_STATE_DEFAULT);
        lv_obj_set_style_pad_row(parent, 8, LV_STATE_DEFAULT);

        auto* title = lv_label_create(parent);
        lv_label_set_text(title, "POCKET");
        lv_obj_set_style_text_font(title, lvgl_get_text_font(FONT_SIZE_LARGE), LV_STATE_DEFAULT);

        auto* subtitle = lv_label_create(parent);
        lv_label_set_text(subtitle, "Aplicativos");

        auto* grid = lv_obj_create(parent);
        lv_obj_set_width(grid, LV_PCT(100));
        lv_obj_set_flex_grow(grid, 1);
        lv_obj_set_flex_flow(grid, LV_FLEX_FLOW_ROW_WRAP);
        lv_obj_set_style_pad_all(grid, 0, LV_STATE_DEFAULT);
        lv_obj_set_style_pad_row(grid, 8, LV_STATE_DEFAULT);
        lv_obj_set_style_pad_column(grid, 8, LV_STATE_DEFAULT);

        auto manifests = getAppManifests();
        manifests.erase(
            std::remove(manifests.begin(), manifests.end(), nullptr),
            manifests.end());
        std::ranges::sort(manifests, SortAppManifestByName);
        for (const auto& manifest : manifests) {
            if (manifest->appId == "PocketLauncher") continue;
            const bool validCategory =
                manifest->appCategory == Category::User ||
                manifest->appCategory == Category::System;
            const bool visible = (manifest->appFlags & AppManifest::Flags::Hidden) == 0u;
            if (validCategory && visible) addTile(grid, manifest);
        }
    }
};

extern const AppManifest manifest = {
    .appId = "PocketLauncher",
    .appName = "Pocket Launcher",
    .appCategory = Category::System,
    .appFlags = AppManifest::Flags::Hidden,
    .createApp = create<PocketLauncherApp>,
};

} // namespace tt::app::pocketlauncher
