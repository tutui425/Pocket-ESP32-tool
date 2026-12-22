// SPDX-License-Identifier: Apache-2.0
// Built-in Pocket Calculator for the Tactility Pocket Edition overlay.
#include <app/event.h>
#include <app/manifest.h>
#include <app/scheduler.h>

#include <lvgl_window_manager/window_manager.h>
#include <lvgl.h>
#include <tactility/check.h>

#include <cstdlib>
#include <cstdio>

namespace tt::app::pocketcalculator {
namespace {
struct Context {
    lv_obj_t* left = nullptr;
    lv_obj_t* right = nullptr;
    lv_obj_t* result = nullptr;
    lv_obj_t* operation = nullptr;
};

void calculate(lv_event_t* event) {
    auto* ctx = static_cast<Context*>(lv_event_get_user_data(event));
    if (!ctx || !ctx->left || !ctx->right || !ctx->result || !ctx->operation) return;
    const double a = std::strtod(lv_textarea_get_text(ctx->left), nullptr);
    const double b = std::strtod(lv_textarea_get_text(ctx->right), nullptr);
    const char op = static_cast<char>(reinterpret_cast<intptr_t>(lv_event_get_user_data(event)));
    double value = 0.0;
    if (op == '+') value = a + b;
    else if (op == '-') value = a - b;
    else if (op == '*') value = a * b;
    else if (op == '/') {
        if (b == 0.0) {
            lv_label_set_text(ctx->result, "Erro: divisão por zero");
            return;
        }
        value = a / b;
    }
    char buffer[48];
    std::snprintf(buffer, sizeof(buffer), "= %.8g", value);
    lv_label_set_text(ctx->result, buffer);
}

void onAdd(lv_event_t* e) { auto* c = static_cast<Context*>(lv_event_get_user_data(e)); if(c) { const double a=std::strtod(lv_textarea_get_text(c->left),nullptr), b=std::strtod(lv_textarea_get_text(c->right),nullptr); char s[48]; std::snprintf(s,sizeof(s),"= %.8g",a+b); lv_label_set_text(c->result,s);} }
void onSub(lv_event_t* e) { auto* c = static_cast<Context*>(lv_event_get_user_data(e)); if(c) { const double a=std::strtod(lv_textarea_get_text(c->left),nullptr), b=std::strtod(lv_textarea_get_text(c->right),nullptr); char s[48]; std::snprintf(s,sizeof(s),"= %.8g",a-b); lv_label_set_text(c->result,s);} }
void onMul(lv_event_t* e) { auto* c = static_cast<Context*>(lv_event_get_user_data(e)); if(c) { const double a=std::strtod(lv_textarea_get_text(c->left),nullptr), b=std::strtod(lv_textarea_get_text(c->right),nullptr); char s[48]; std::snprintf(s,sizeof(s),"= %.8g",a*b); lv_label_set_text(c->result,s);} }
void onDiv(lv_event_t* e) { auto* c = static_cast<Context*>(lv_event_get_user_data(e)); if(c) { const double a=std::strtod(lv_textarea_get_text(c->left),nullptr), b=std::strtod(lv_textarea_get_text(c->right),nullptr); if(b==0.0){lv_label_set_text(c->result,"Erro: divisão por zero");return;} char s[48]; std::snprintf(s,sizeof(s),"= %.8g",a/b); lv_label_set_text(c->result,s);} }

lv_obj_t* addButton(lv_obj_t* parent, const char* text, lv_event_cb_t callback, Context* ctx) {
    lv_obj_t* button = lv_btn_create(parent);
    lv_obj_set_flex_grow(button, 1);
    lv_obj_set_height(button, 48);
    lv_obj_t* label = lv_label_create(button);
    lv_label_set_text(label, text);
    lv_obj_center(label);
    lv_obj_add_event_cb(button, callback, LV_EVENT_CLICKED, ctx);
    return button;
}

void createWidgets(lv_obj_t* parent, void* userData) {
    auto* ctx = static_cast<Context*>(userData);
    lv_obj_set_flex_flow(parent, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(parent, 12, LV_PART_MAIN);
    lv_obj_set_style_pad_row(parent, 10, LV_PART_MAIN);
    lv_obj_t* title = lv_label_create(parent);
    lv_label_set_text(title, "Calculadora");
    ctx->left = lv_textarea_create(parent);
    lv_textarea_set_one_line(ctx->left, true);
    lv_textarea_set_accepted_chars(ctx->left, "0123456789.-");
    lv_textarea_set_placeholder_text(ctx->left, "Primeiro número");
    lv_obj_set_width(ctx->left, LV_PCT(100));
    ctx->right = lv_textarea_create(parent);
    lv_textarea_set_one_line(ctx->right, true);
    lv_textarea_set_accepted_chars(ctx->right, "0123456789.-");
    lv_textarea_set_placeholder_text(ctx->right, "Segundo número");
    lv_obj_set_width(ctx->right, LV_PCT(100));
    lv_obj_t* row = lv_obj_create(parent);
    lv_obj_set_width(row, LV_PCT(100));
    lv_obj_set_height(row, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_all(row, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_column(row, 6, LV_PART_MAIN);
    addButton(row, "+", onAdd, ctx);
    addButton(row, "−", onSub, ctx);
    addButton(row, "×", onMul, ctx);
    addButton(row, "÷", onDiv, ctx);
    ctx->result = lv_label_create(parent);
    lv_label_set_text(ctx->result, "= 0");
}
void destroyWidgets(void*) {}
int32_t appMain(int, char**) {
    Context ctx {};
    const auto appId = app_scheduler_current_app_id();
    TaskEventGroup group {};
    task_event_group_construct(&group);
    AppEventSubscription sub {};
    check(app_event_subscribe(&sub, &group) == ERROR_NONE);
    const WindowId window = window_manager_create_ext(appId, createWidgets, destroyWidgets, &ctx);
    bool close = false;
    while (!close) {
        task_event_group_wait_any(&group, nullptr, portMAX_DELAY);
        AppEvent event {};
        while (app_event_poll(&sub, &event) == ERROR_NONE) {
            if (event.type == APP_EVENT_CLOSE) { close = true; break; }
        }
    }
    window_manager_remove(window);
    check(app_event_unsubscribe(&sub) == ERROR_NONE);
    task_event_group_destruct(&group);
    return 0;
}
}
extern const ::AppManifest manifest = {
    .id = "tactility.pocketcalculator",
    .name = "Calculadora",
    .category = APP_CATEGORY_USER,
    .location = { APP_LOCATION_MEMORY, reinterpret_cast<void*>(appMain) },
    .flags = 0,
    .stack = {}
};
}
