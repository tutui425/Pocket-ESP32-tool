// SPDX-License-Identifier: Apache-2.0
// Pocket Unit Converter — Tactility 0.7.0 native app.
#include <Tactility/app/App.h>
#include <Tactility/app/AppContext.h>
#include <Tactility/app/AppManifest.h>
#include <lvgl.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace tt::app::pocketconverter {

class PocketConverterApp final : public App {
    lv_obj_t* input = nullptr;
    lv_obj_t* units = nullptr;
    lv_obj_t* output = nullptr;

    void convert() {
        const char* raw = lv_textarea_get_text(input);
        char* end = nullptr;
        const double value = std::strtod(raw, &end);
        if (raw == end || *end != '\0' || !std::isfinite(value)) {
            lv_label_set_text(output, "Digite um numero valido.");
            return;
        }

        double result = value;
        const char* unit = "";
        switch (lv_dropdown_get_selected(units)) {
            case 0: result = value / 1000.0; unit = "km"; break;
            case 1: result = value * 1000.0; unit = "m"; break;
            case 2: result = value * 0.3937007874; unit = "pol"; break;
            case 3: result = value * 2.2046226218; unit = "lb"; break;
            case 4: result = value * 9.0 / 5.0 + 32.0; unit = "F"; break;
            case 5: result = (value - 32.0) * 5.0 / 9.0; unit = "C"; break;
            default:
                lv_label_set_text(output, "Conversao invalida.");
                return;
        }

        char buffer[64];
        std::snprintf(buffer, sizeof(buffer), "%.8g %s", result, unit);
        lv_label_set_text(output, buffer);
    }

    static void onConvert(lv_event_t* event) {
        auto* self = static_cast<PocketConverterApp*>(lv_event_get_user_data(event));
        if (self != nullptr) self->convert();
    }

public:
    void onShow(AppContext&, lv_obj_t* parent) override {
        lv_obj_set_flex_flow(parent, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_all(parent, 12, LV_STATE_DEFAULT);
        lv_obj_set_style_pad_row(parent, 12, LV_STATE_DEFAULT);

        auto* title = lv_label_create(parent);
        lv_label_set_text(title, "Conversor de unidades");

        input = lv_textarea_create(parent);
        lv_obj_set_width(input, LV_PCT(100));
        lv_textarea_set_one_line(input, true);
        lv_textarea_set_accepted_chars(input, "0123456789.-");
        lv_textarea_set_text(input, "1");

        units = lv_dropdown_create(parent);
        lv_obj_set_width(units, LV_PCT(100));
        lv_dropdown_set_options(units,
            "Metros -> Quilometros\n"
            "Quilometros -> Metros\n"
            "Centimetros -> Polegadas\n"
            "Quilos -> Libras\n"
            "Celsius -> Fahrenheit\n"
            "Fahrenheit -> Celsius");

        output = lv_label_create(parent);
        lv_label_set_text(output, "Resultado");
        lv_label_set_long_mode(output, LV_LABEL_LONG_WRAP);

        auto* button = lv_btn_create(parent);
        lv_obj_set_width(button, LV_PCT(100));
        auto* label = lv_label_create(button);
        lv_label_set_text(label, "Converter");
        lv_obj_center(label);
        lv_obj_add_event_cb(button, onConvert, LV_EVENT_CLICKED, this);
        convert();
    }
};

extern const AppManifest manifest = {
    .appId = "PocketConverter",
    .appName = "Conversor",
    .appCategory = Category::User,
    .createApp = create<PocketConverterApp>,
};

} // namespace tt::app::pocketconverter
