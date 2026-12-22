// SPDX-License-Identifier: Apache-2.0
// Native unit converter for Tactility Pocket Edition.
#include <app/event.h>
#include <app/manifest.h>
#include <app/scheduler.h>
#include <lvgl_window_manager/window_manager.h>
#include <lvgl.h>
#include <tactility/check.h>
#include <cstdlib>
#include <cstdio>

namespace tt::app::pocketconverter {
namespace {
struct Context { lv_obj_t* input=nullptr; lv_obj_t* output=nullptr; lv_obj_t* mode=nullptr; };
void convert(lv_event_t* e) {
    auto* c=static_cast<Context*>(lv_event_get_user_data(e));
    if(!c || !c->input || !c->output || !c->mode) return;
    const double v=std::strtod(lv_textarea_get_text(c->input),nullptr);
    const char* mode=lv_dropdown_get_selected_str(c->mode, nullptr);
    (void)mode;
    char out[64];
    const uint16_t selected=lv_dropdown_get_selected(c->mode);
    if(selected==0) std::snprintf(out,sizeof(out),"%.6g °F",(v*9.0/5.0)+32.0);
    else if(selected==1) std::snprintf(out,sizeof(out),"%.6g °C",(v-32.0)*5.0/9.0);
    else if(selected==2) std::snprintf(out,sizeof(out),"%.6g mi",v*0.621371);
    else std::snprintf(out,sizeof(out),"%.6g km",v/0.621371);
    lv_label_set_text(c->output,out);
}
void createWidgets(lv_obj_t* parent, void* data) {
    auto* c=static_cast<Context*>(data);
    lv_obj_set_flex_flow(parent,LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(parent,12,LV_PART_MAIN);
    lv_obj_set_style_pad_row(parent,10,LV_PART_MAIN);
    lv_obj_t* title=lv_label_create(parent); lv_label_set_text(title,"Conversor de unidades");
    c->input=lv_textarea_create(parent);
    lv_textarea_set_one_line(c->input,true);
    lv_textarea_set_accepted_chars(c->input,"0123456789.-");
    lv_textarea_set_placeholder_text(c->input,"Valor");
    lv_obj_set_width(c->input,LV_PCT(100));
    c->mode=lv_dropdown_create(parent);
    lv_dropdown_set_options(c->mode,"°C → °F\n°F → °C\nkm → milhas\nmilhas → km");
    lv_obj_set_width(c->mode,LV_PCT(100));
    lv_obj_t* button=lv_btn_create(parent);
    lv_obj_set_width(button,LV_PCT(100));
    lv_obj_t* label=lv_label_create(button); lv_label_set_text(label,"Converter"); lv_obj_center(label);
    lv_obj_add_event_cb(button,convert,LV_EVENT_CLICKED,c);
    c->output=lv_label_create(parent); lv_label_set_text(c->output,"Resultado");
}
void destroyWidgets(void*) {}
int32_t appMain(int,char**) {
    Context c{};
    const auto id=app_scheduler_current_app_id();
    TaskEventGroup group{}; task_event_group_construct(&group);
    AppEventSubscription sub{}; check(app_event_subscribe(&sub,&group)==ERROR_NONE);
    const WindowId window=window_manager_create_ext(id,createWidgets,destroyWidgets,&c);
    bool close=false;
    while(!close) {
        task_event_group_wait_any(&group,nullptr,portMAX_DELAY);
        AppEvent event{};
        while(app_event_poll(&sub,&event)==ERROR_NONE) if(event.type==APP_EVENT_CLOSE){close=true;break;}
    }
    window_manager_remove(window);
    check(app_event_unsubscribe(&sub)==ERROR_NONE);
    task_event_group_destruct(&group);
    return 0;
}
}
extern const ::AppManifest manifest={
    .id="tactility.pocketconverter",
    .name="Conversor",
    .category=APP_CATEGORY_USER,
    .location={APP_LOCATION_MEMORY,reinterpret_cast<void*>(appMain)},
    .flags=0,
    .stack={}
};
}
