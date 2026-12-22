// SPDX-License-Identifier: Apache-2.0
// Pocket Edition launcher and pattern lock screen for Tactility 0.7.0.
#include <Tactility/Preferences.h>
#include <Tactility/app/App.h>
#include <Tactility/app/AppContext.h>
#include <Tactility/app/AppManifest.h>
#include <Tactility/app/AppRegistration.h>
#include <Tactility/app/setup/Setup.h>
#include <tactility/lvgl_fonts.h>
#include <tactility/lvgl_module.h>

#include <lvgl.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <ctime>
#include <memory>
#include <string>
#include <vector>

namespace tt::app::pocketlauncher {

namespace {
constexpr const char* PREF_NAMESPACE = "pocket_lock";
constexpr const char* PREF_PATTERN_HASH = "pattern";
constexpr size_t MAX_PATTERN_POINTS = 9;

struct TileContext {
    std::shared_ptr<AppManifest> manifest;
};

uint32_t patternHash(const std::vector<uint8_t>& pattern) {
    // FNV-1a over the ordered point sequence; the pattern itself is never stored.
    uint32_t hash = 2166136261u;
    for (const auto point : pattern) {
        hash ^= static_cast<uint32_t>(point + 1u);
        hash *= 16777619u;
    }
    return hash;
}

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
    lv_obj_t* patternArea = nullptr;
    lv_obj_t* patternLine = nullptr;
    std::array<lv_obj_t*, 9> dots{};
    std::array<lv_point_t, 9> linePoints{};
    std::vector<uint8_t> currentPattern;
    std::vector<uint8_t> firstPattern;
    uint32_t savedPatternHash = 0;
    uint8_t failedAttempts = 0;
    bool unlocked = false;
    bool trackingPattern = false;
    bool setupMode = false;
    bool confirmMode = false;
    bool hasSavedPattern = false;
    std::string statusText;

    void clearPattern() {
        currentPattern.clear();
        linePoints.fill(lv_point_t{0, 0});
        if (patternLine != nullptr) {
            lv_line_set_points(patternLine, linePoints.data(), 0);
        }
        for (auto* dot : dots) {
            if (dot != nullptr) {
                lv_obj_set_style_bg_color(dot, lv_color_hex(0xD7E7F5), LV_STATE_DEFAULT);
            }
        }
    }

    void appendPatternPoint(uint8_t index) {
        if (index >= dots.size() || currentPattern.size() >= MAX_PATTERN_POINTS) return;
        if (std::find(currentPattern.begin(), currentPattern.end(), index) != currentPattern.end()) return;
        currentPattern.push_back(index);
        lv_obj_set_style_bg_color(dots[index], lv_color_hex(0x35B8FF), LV_STATE_DEFAULT);
        lv_area_t dotArea{};
        lv_obj_get_coords(dots[index], &dotArea);
        lv_point_t point{
            static_cast<lv_coord_t>((dotArea.x1 + dotArea.x2) / 2),
            static_cast<lv_coord_t>((dotArea.y1 + dotArea.y2) / 2)
        };
        lv_area_t area{};
        lv_obj_get_coords(patternArea, &area);
        linePoints[currentPattern.size() - 1] = {
            static_cast<lv_coord_t>(point.x - area.x1),
            static_cast<lv_coord_t>(point.y - area.y1)
        };
        lv_line_set_points(patternLine, linePoints.data(), static_cast<uint16_t>(currentPattern.size()));
    }

    void collectPointFromTouch() {
        if (patternArea == nullptr) return;
        auto* indev = lv_indev_get_act();
        if (indev == nullptr) return;
        lv_point_t point{};
        lv_indev_get_point(indev, &point);
        lv_area_t area{};
        lv_obj_get_coords(patternArea, &area);
        const int32_t width = area.x2 - area.x1 + 1;
        const int32_t height = area.y2 - area.y1 + 1;
        if (point.x < area.x1 || point.x > area.x2 || point.y < area.y1 || point.y > area.y2) return;
        const int32_t col = std::clamp((point.x - area.x1) * 3 / width, 0, 2);
        const int32_t row = std::clamp((point.y - area.y1) * 3 / height, 0, 2);
        appendPatternPoint(static_cast<uint8_t>(row * 3 + col));
    }

    static void onPatternTouch(lv_event_t* event) {
        auto* self = static_cast<PocketLauncherApp*>(lv_event_get_user_data(event));
        if (self == nullptr) return;
        const auto code = lv_event_get_code(event);
        if (code == LV_EVENT_PRESSED) {
            self->trackingPattern = true;
            self->clearPattern();
            self->collectPointFromTouch();
        } else if (code == LV_EVENT_PRESSING && self->trackingPattern) {
            self->collectPointFromTouch();
        } else if (code == LV_EVENT_RELEASED && self->trackingPattern) {
            self->trackingPattern = false;
            self->finishPattern();
        }
    }

    void finishPattern() {
        if (currentPattern.size() < 4) {
            statusText = "Use pelo menos 4 pontos";
            clearPattern();
            buildLockScreen();
            return;
        }
        const uint32_t candidate = patternHash(currentPattern);
        if (setupMode) {
            if (!confirmMode) {
                firstPattern = currentPattern;
                confirmMode = true;
                statusText = "Desenhe novamente para confirmar";
                buildLockScreen();
                return;
            }
            if (currentPattern == firstPattern) {
                tt::Preferences preferences(PREF_NAMESPACE);
                preferences.putInt32(PREF_PATTERN_HASH, static_cast<int32_t>(candidate));
                savedPatternHash = candidate;
                hasSavedPattern = true;
                setupMode = false;
                confirmMode = false;
                firstPattern.clear();
                statusText = "Padrao configurado";
                buildLockScreen();
            } else {
                confirmMode = false;
                firstPattern.clear();
                statusText = "Os padroes nao coincidem. Tente novamente";
                buildLockScreen();
            }
            return;
        }
        if (hasSavedPattern && candidate == savedPatternHash) {
            unlocked = true;
            failedAttempts = 0;
            buildHome();
        } else {
            ++failedAttempts;
            statusText = failedAttempts >= 5
                ? "Muitas tentativas. Aguarde e tente novamente"
                : "Padrao incorreto";
            if (failedAttempts >= 5) failedAttempts = 0;
            buildLockScreen();
        }
    }

    void addPatternInput() {
        auto* prompt = lv_label_create(root);
        lv_label_set_text(prompt, setupMode
            ? (confirmMode ? "Confirme seu padrao" : "Crie um padrao de desbloqueio")
            : "Desenhe seu padrao");
        lv_obj_set_style_text_color(prompt, lv_color_white(), LV_STATE_DEFAULT);

        patternArea = lv_obj_create(root);
        lv_obj_set_size(patternArea, 228, 228);
        lv_obj_clear_flag(patternArea, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_bg_opa(patternArea, LV_OPA_TRANSP, LV_STATE_DEFAULT);
        lv_obj_set_style_border_width(patternArea, 0, LV_STATE_DEFAULT);
        lv_obj_set_style_pad_all(patternArea, 0, LV_STATE_DEFAULT);

        patternLine = lv_line_create(patternArea);
        lv_obj_set_size(patternLine, LV_PCT(100), LV_PCT(100));
        lv_obj_set_style_line_width(patternLine, 5, LV_STATE_DEFAULT);
        lv_obj_set_style_line_color(patternLine, lv_color_hex(0x35B8FF), LV_STATE_DEFAULT);
        lv_obj_set_style_line_rounded(patternLine, true, LV_STATE_DEFAULT);
        lv_obj_add_flag(patternLine, LV_OBJ_FLAG_IGNORE_LAYOUT);
        lv_obj_move_background(patternLine);

        for (uint8_t index = 0; index < 9; ++index) {
            auto* dot = lv_obj_create(patternArea);
            dots[index] = dot;
            lv_obj_set_size(dot, 22, 22);
            lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(dot, lv_color_hex(0xD7E7F5), LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(dot, 2, LV_STATE_DEFAULT);
            lv_obj_set_style_border_color(dot, lv_color_hex(0x50B8FF), LV_STATE_DEFAULT);
            lv_obj_set_pos(dot, 25 + (index % 3) * 78, 25 + (index / 3) * 78);
            lv_obj_clear_flag(dot, LV_OBJ_FLAG_CLICKABLE);
        }
        lv_obj_add_flag(patternArea, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(patternArea, onPatternTouch, LV_EVENT_PRESSED, this);
        lv_obj_add_event_cb(patternArea, onPatternTouch, LV_EVENT_PRESSING, this);
        lv_obj_add_event_cb(patternArea, onPatternTouch, LV_EVENT_RELEASED, this);

        auto* status = lv_label_create(root);
        lv_label_set_text(status, statusText.empty() ? "Conecte pelo menos 4 pontos" : statusText.c_str());
        lv_obj_set_style_text_color(status, lv_color_hex(0xD5DEE7), LV_STATE_DEFAULT);
    }

    void buildLockScreen() {
        lv_obj_clean(root);
        patternArea = nullptr;
        patternLine = nullptr;
        dots.fill(nullptr);
        lv_obj_set_flex_flow(root, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_flex_align(root, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_all(root, 12, LV_STATE_DEFAULT);
        lv_obj_set_style_pad_row(root, 8, LV_STATE_DEFAULT);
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
            std::strftime(dateText, sizeof(dateText), "%d/%m/%Y", &localTime);
        }
        auto* clock = lv_label_create(root);
        lv_label_set_text(clock, clockText);
        lv_obj_set_style_text_font(clock, lvgl_get_text_font(FONT_SIZE_LARGE), LV_STATE_DEFAULT);
        lv_obj_set_style_text_color(clock, lv_color_white(), LV_STATE_DEFAULT);
        auto* date = lv_label_create(root);
        lv_label_set_text(date, dateText);
        lv_obj_set_style_text_color(date, lv_color_hex(0xD5DEE7), LV_STATE_DEFAULT);

        if (!hasSavedPattern) {
            setupMode = true;
            confirmMode = false;
            if (statusText.empty()) statusText = "Configure um padrao para proteger o aparelho";
        }
        addPatternInput();

        auto* reset = lv_btn_create(root);
        lv_obj_set_size(reset, 180, 34);
        lv_obj_set_style_bg_color(reset, lv_color_hex(0x0078D7), LV_STATE_DEFAULT);
        auto* resetLabel = lv_label_create(reset);
        lv_label_set_text(resetLabel, "Limpar desenho");
        lv_obj_center(resetLabel);
        lv_obj_add_event_cb(reset, [](lv_event_t* event) {
            auto* self = static_cast<PocketLauncherApp*>(lv_event_get_user_data(event));
            if (self != nullptr) self->clearPattern();
        }, LV_EVENT_CLICKED, this);
    }

    void buildHome() {
        lv_obj_clean(root);
        patternArea = nullptr;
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
        manifests.erase(std::remove(manifests.begin(), manifests.end(), nullptr), manifests.end());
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
        if (!setup::isCompleted()) setup::start();
        tt::Preferences preferences(PREF_NAMESPACE);
        int32_t storedHash = 0;
        hasSavedPattern = preferences.optInt32(PREF_PATTERN_HASH, storedHash);
        if (hasSavedPattern) savedPatternHash = static_cast<uint32_t>(storedHash);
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
