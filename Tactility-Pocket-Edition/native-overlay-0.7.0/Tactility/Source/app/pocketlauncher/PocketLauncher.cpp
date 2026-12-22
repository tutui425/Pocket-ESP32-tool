// SPDX-License-Identifier: Apache-2.0
// Pocket Edition launcher and phone-style lock screen for Tactility 0.7.0.
#include <Tactility/app/App.h>
#include <Tactility/app/AppContext.h>
#include <Tactility/app/AppManifest.h>
#include <Tactility/app/AppRegistration.h>
#include <Tactility/app/setup/Setup.h>
#include <tactility/lvgl_fonts.h>
#include <tactility/lvgl_module.h>

#include <lvgl.h>
#include <algorithm>
#include <ctime>
#include <memory>
#include <string>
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
    lv_obj_t* root = nullptr;
    bool unlocked = false;
    bool trackingSwipe = false;
    lv_point_t swipeStart{0, 0};

    static void onLockGesture(lv_event_t* event) {
        auto* self = static_cast<PocketLauncherApp*>(lv_event_get_user_data(event));
        if (self == nullptr || self->root == nullptr || self->unlocked) return;
        const auto code = lv_event_get_code(event);
        auto* indev = lv_indev_get_act();
        if (indev == nullptr) return;
        lv_point_t point{};
        lv_indev_get_point(indev, &point);
        if (code == LV_EVENT_PRESSED) {
            self->trackingSwipe = true;
            self->swipeStart = point;
        } else if (code == LV_EVENT_RELEASED && self->trackingSwipe) {
            self->trackingSwipe = false;
            const lv_coord_t dx = point.x - self->swipeStart.x;
            const lv_coord_t dy = point.y - self->swipeStart.y;
            // Require a deliberate upward swipe; ignore ordinary taps.
            if (dy < -90 && LV_ABS(dy) > LV_ABS(dx)) {
                self->unlocked = true;
                self->buildHome();
            }
        }
    }

    void buildLockScreen() {
        lv_obj_clean(root);
        lv_obj_set_flex_flow(root, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_flex_align(root, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_all(root, 18, LV_STATE_DEFAULT);
        lv_obj_set_style_pad_row(root, 12, LV_STATE_DEFAULT);
        lv_obj_set_style_bg_color(root, lv_color_hex(0x08182E), LV_STATE_DEFAULT);
        lv_obj_set_style_bg_grad_color(root, lv_color_hex(0x102E49), LV_STATE_DEFAULT);
        lv_obj_set_style_bg_grad_dir(root, LV_GRAD_DIR_VER, LV_STATE_DEFAULT);

        std::time_t now = std::time(nullptr);
        std::tm localTime{};
        localtime_r(&now, &localTime);
        char clockText[8] = "--:--";
        char dateText[48] = "Bem-vindo";
        if (localTime.tm_year >= (2025 - 1900)) {
            std::strftime(clockText, sizeof(clockText), "%H:%M", &localTime);
            std::strftime(dateText, sizeof(dateText), "%A, %d de %B", &localTime);
        }

        auto* clock = lv_label_create(root);
        lv_label_set_text(clock, clockText);
        lv_obj_set_style_text_font(clock, lvgl_get_text_font(FONT_SIZE_LARGE), LV_STATE_DEFAULT);
        lv_obj_set_style_text_color(clock, lv_color_white(), LV_STATE_DEFAULT);

        auto* date = lv_label_create(root);
        lv_label_set_text(date, dateText);
        lv_obj_set_style_text_color(date, lv_color_hex(0xD5DEE7), LV_STATE_DEFAULT);

        auto* spacer = lv_obj_create(root);
        lv_obj_set_size(spacer, 1, 34);
        lv_obj_set_style_bg_opa(spacer, LV_OPA_TRANSP, LV_STATE_DEFAULT);
        lv_obj_set_style_border_width(spacer, 0, LV_STATE_DEFAULT);

        auto* brand = lv_label_create(root);
        lv_label_set_text(brand, "POCKET EDITION");
        lv_obj_set_style_text_color(brand, lv_color_hex(0x50B8FF), LV_STATE_DEFAULT);

        auto* arrow = lv_label_create(root);
        lv_label_set_text(arrow, "▲");
        lv_obj_set_style_text_font(arrow, lvgl_get_text_font(FONT_SIZE_LARGE), LV_STATE_DEFAULT);
        lv_obj_set_style_text_color(arrow, lv_color_hex(0x50B8FF), LV_STATE_DEFAULT);

        auto* unlock = lv_btn_create(root);
        lv_obj_set_width(unlock, LV_PCT(90));
        lv_obj_set_height(unlock, 52);
        lv_obj_set_style_radius(unlock, 26, LV_STATE_DEFAULT);
        lv_obj_set_style_bg_color(unlock, lv_color_hex(0x0078D7), LV_STATE_DEFAULT);
        lv_obj_add_flag(unlock, LV_OBJ_FLAG_CLICKABLE);
        auto* label = lv_label_create(unlock);
        lv_label_set_text(label, "Deslize para cima");
        lv_obj_center(label);

        // Transparent full-screen hit target captures the swipe anywhere.
        auto* gestureArea = lv_obj_create(root);
        lv_obj_set_size(gestureArea, LV_PCT(100), LV_PCT(100));
        lv_obj_set_style_bg_opa(gestureArea, LV_OPA_TRANSP, LV_STATE_DEFAULT);
        lv_obj_set_style_border_width(gestureArea, 0, LV_STATE_DEFAULT);
        lv_obj_set_style_pad_all(gestureArea, 0, LV_STATE_DEFAULT);
        lv_obj_clear_flag(gestureArea, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_add_flag(gestureArea, LV_OBJ_FLAG_CLICKABLE);
        // Keep the hit target out of the root flex layout; otherwise it is
        // placed after the clock and can end up below the visible screen.
        lv_obj_add_flag(gestureArea, LV_OBJ_FLAG_FLOATING);
        lv_obj_set_pos(gestureArea, 0, 0);
        lv_obj_move_foreground(gestureArea);
        lv_obj_add_event_cb(gestureArea, onLockGesture, LV_EVENT_PRESSED, this);
        lv_obj_add_event_cb(gestureArea, onLockGesture, LV_EVENT_RELEASED, this);
    }

    void buildHome() {
        lv_obj_clean(root);
        lv_obj_set_style_bg_color(root, lv_color_black(), LV_STATE_DEFAULT);
        lv_obj_set_flex_flow(root, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_all(root, 10, LV_STATE_DEFAULT);
        lv_obj_set_style_pad_row(root, 8, LV_STATE_DEFAULT);

        auto* title = lv_label_create(root);
        lv_label_set_text(title, "POCKET");
        lv_obj_set_style_text_font(title, lvgl_get_text_font(FONT_SIZE_LARGE), LV_STATE_DEFAULT);

        auto* subtitle = lv_label_create(root);
        lv_label_set_text(subtitle, "Aplicativos");

        auto* grid = lv_obj_create(root);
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
        for (const auto& appManifest : manifests) {
            if (appManifest->appId == "PocketLauncher") continue;
            const bool validCategory =
                appManifest->appCategory == Category::User ||
                appManifest->appCategory == Category::System ||
                appManifest->appCategory == Category::Settings;
            const bool visible = (appManifest->appFlags & AppManifest::Flags::Hidden) == 0u;
            if (validCategory && visible) addTile(grid, appManifest);
        }
    }

public:
    void onCreate(AppContext&) override {
        // Preserve the stock first-run setup experience.
        if (!setup::isCompleted()) setup::start();
    }

    void onShow(AppContext&, lv_obj_t* parent) override {
        root = parent;
        if (unlocked) buildHome();
        else buildLockScreen();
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
