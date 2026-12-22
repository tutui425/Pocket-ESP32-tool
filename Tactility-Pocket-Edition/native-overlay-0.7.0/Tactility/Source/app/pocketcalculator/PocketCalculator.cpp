// SPDX-License-Identifier: Apache-2.0
// Pocket Calculator — Tactility 0.7.0 native app.
#include <Tactility/app/App.h>
#include <Tactility/app/AppContext.h>
#include <Tactility/app/AppManifest.h>
#include <Tactility/lvgl/Toolbar.h>
#include <tactility/lvgl_module.h>
#include <lvgl.h>
#include <cstdlib>
#include <string>

namespace tt::app::pocketcalculator {
class PocketCalculatorApp final : public App {
    lv_obj_t* display = nullptr;
    double accumulator = 0.0;
    char pending = 0;
    bool replaceDisplay = true;

    void setDisplay(const std::string& value) { lv_textarea_set_text(display, value.c_str()); }
    double displayedValue() const {
        const char* text = lv_textarea_get_text(display);
        char* end = nullptr;
        const double value = std::strtod(text, &end);
        return end == text ? 0.0 : value;
    }
    void press(const char* key) {
        if (key[1] == '\0' && key[0] >= '0' && key[0] <= '9') {
            std::string value = lv_textarea_get_text(display);
            if (replaceDisplay || value == "0") value.clear();
            if (value.size() < 16) value += key;
            setDisplay(value.empty() ? "0" : value);
            replaceDisplay = false;
            return;
        }
        if (std::string(key) == "C") {
            accumulator = 0; pending = 0; replaceDisplay = true; setDisplay("0"); return;
        }
        if (std::string(key) == ".") {
            std::string value = lv_textarea_get_text(display);
            if (replaceDisplay) value = "0";
            if (value.find('.') == std::string::npos) value += '.';
            setDisplay(value); replaceDisplay = false; return;
        }
        if (std::string(key) == "=") {
            if (pending) {
                const double rhs = displayedValue();
                if (pending == '+') accumulator += rhs;
                else if (pending == '-') accumulator -= rhs;
                else if (pending == '*') accumulator *= rhs;
                else if (pending == '/' && rhs != 0.0) accumulator /= rhs;
                else if (pending == '/') { setDisplay("Erro: /0"); pending = 0; replaceDisplay = true; return; }
                setDisplay(std::to_string(accumulator));
                pending = 0; replaceDisplay = true;
            }
            return;
        }
        if (key[1] == '\0' && (key[0] == '+' || key[0] == '-' || key[0] == '*' || key[0] == '/')) {
            if (pending) press("=");
            accumulator = displayedValue();
            pending = key[0];
            replaceDisplay = true;
        }
    }
    static void onButton(lv_event_t* event) {
        auto* self = static_cast<PocketCalculatorApp*>(lv_event_get_user_data(event));
        auto* button = lv_event_get_target_obj(event);
        auto* label = lv_obj_get_child(button, 0);
        if (self && label) self->press(lv_label_get_text(label));
    }
    void addButton(lv_obj_t* parent, const char* text) {
        auto* button = lv_btn_create(parent);
        lv_obj_set_size(button, 65, 48);
        lv_obj_set_style_radius(button, 3, LV_STATE_DEFAULT);
        lv_obj_set_style_bg_color(button, lv_color_hex(0x0078D7), LV_STATE_DEFAULT);
        auto* label = lv_label_create(button);
        lv_label_set_text(label, text);
        lv_obj_center(label);
        lv_obj_add_event_cb(button, onButton, LV_EVENT_CLICKED, this);
    }
public:
    void onShow(AppContext&, lv_obj_t* parent) override {
        lv_obj_set_flex_flow(parent, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_all(parent, 10, LV_STATE_DEFAULT);
        lv_obj_set_style_pad_row(parent, 8, LV_STATE_DEFAULT);
        tt::lvgl::toolbar_create(parent, "Calculadora");
        display = lv_textarea_create(parent);
        lv_obj_set_width(display, LV_PCT(100)); lv_obj_set_height(display, 52);
        lv_textarea_set_one_line(display, true); lv_textarea_set_text(display, "0");
        const char* keys[4][4] = {{"7","8","9","/"},{"4","5","6","*"},{"1","2","3","-"},{"C","0",".","+"}};
        for (int row = 0; row < 4; ++row) {
            auto* line = lv_obj_create(parent);
            lv_obj_set_width(line, LV_PCT(100)); lv_obj_set_height(line, 52);
            lv_obj_set_flex_flow(line, LV_FLEX_FLOW_ROW);
            lv_obj_set_style_pad_all(line, 0, LV_STATE_DEFAULT);
            lv_obj_set_style_pad_column(line, 6, LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(line, 0, LV_STATE_DEFAULT);
            lv_obj_remove_flag(line, LV_OBJ_FLAG_SCROLLABLE);
            for (int col = 0; col < 4; ++col) addButton(line, keys[row][col]);
        }
        auto* equals = lv_btn_create(parent);
        lv_obj_set_size(equals, LV_PCT(100), 42);
        auto* eq = lv_label_create(equals); lv_label_set_text(eq, "="); lv_obj_center(eq);
        lv_obj_add_event_cb(equals, onButton, LV_EVENT_CLICKED, this);
    }
};
extern const AppManifest manifest = {
    .appId = "PocketCalculator",
    .appName = "Calculadora",
    .appCategory = Category::User,
    .createApp = create<PocketCalculatorApp>,
};
} // namespace tt::app::pocketcalculator
