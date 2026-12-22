// SPDX-License-Identifier: Apache-2.0
// Pocket Gallery — lightweight directory browser using the native Image Viewer.
#include <Tactility/app/App.h>
#include <Tactility/app/AppContext.h>
#include <Tactility/app/AppManifest.h>
#include <Tactility/app/imageviewer/ImageViewer.h>
#include <Tactility/file/File.h>
#include <lvgl.h>
#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

namespace tt::app::pocketgallery {
class PocketGalleryApp final : public App {
    lv_obj_t* root = nullptr;
    std::string currentPath = "/sdcard";
    std::vector<dirent> entries;

    static bool isImage(const std::string& name) {
        auto dot = name.find_last_of('.');
        if (dot == std::string::npos) return false;
        std::string ext = name.substr(dot);
        std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return ext == ".jpg" || ext == ".jpeg" || ext == ".png" || ext == ".bmp";
    }
    void refresh() {
        lv_obj_clean(root);
        auto* heading = lv_label_create(root);
        lv_label_set_text(heading, currentPath.c_str());
        lv_obj_set_width(heading, LV_PCT(100));
        if (currentPath != "/sdcard") {
            auto* back = lv_btn_create(root);
            lv_obj_set_width(back, LV_PCT(100));
            auto* label = lv_label_create(back); lv_label_set_text(label, "..  Voltar"); lv_obj_center(label);
            lv_obj_add_event_cb(back, [](lv_event_t* e) {
                auto* self = static_cast<PocketGalleryApp*>(lv_event_get_user_data(e));
                if (!self) return;
                const auto slash = self->currentPath.find_last_of('/');
                self->currentPath = slash == 0 ? "/" : self->currentPath.substr(0, slash);
                self->refresh();
            }, LV_EVENT_CLICKED, this);
        }
        entries.clear();
        if (file::scandir(currentPath, entries, &file::direntFilterDotEntries, file::direntSortAlphaAndType) < 0) {
            auto* error = lv_label_create(root); lv_label_set_text(error, "Nao foi possivel abrir a pasta.");
            return;
        }
        auto* list = lv_obj_create(root);
        lv_obj_set_width(list, LV_PCT(100)); lv_obj_set_flex_grow(list, 1);
        lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_all(list, 2, LV_STATE_DEFAULT);
        lv_obj_set_style_pad_row(list, 4, LV_STATE_DEFAULT);
        for (size_t i = 0; i < entries.size(); ++i) {
            const auto& entry = entries[i];
            const std::string name(entry.d_name);
            const std::string path = file::getChildPath(currentPath, name);
            const bool directory = entry.d_type == DT_DIR || (entry.d_type == DT_UNKNOWN && file::isDirectory(path));
            if (!directory && !isImage(name)) continue;
            auto* button = lv_btn_create(list);
            lv_obj_set_width(button, LV_PCT(100)); lv_obj_set_height(button, 42);
            auto* label = lv_label_create(button);
            const std::string caption = (directory ? "[+] " : "[IMG] ") + name;
            lv_label_set_text(label, caption.c_str()); lv_obj_align(label, LV_ALIGN_LEFT_MID, 4, 0);
            lv_obj_add_event_cb(button, [](lv_event_t* e) {
                auto* self = static_cast<PocketGalleryApp*>(lv_event_get_user_data(e));
                auto* target = lv_event_get_target_obj(e);
                auto* text = lv_obj_get_child(target, 0);
                if (!self || !text) return;
                std::string caption = lv_label_get_text(text);
                if (caption.rfind("[+] ", 0) == 0) {
                    self->currentPath = file::getChildPath(self->currentPath, caption.substr(4));
                    self->refresh();
                } else if (caption.rfind("[IMG] ", 0) == 0) {
                    const auto imagePath = file::getChildPath(self->currentPath, caption.substr(6));
                    imageviewer::start(imagePath);
                }
            }, LV_EVENT_CLICKED, this);
        }
    }
public:
    void onShow(AppContext&, lv_obj_t* parent) override {
        root = parent;
        lv_obj_set_flex_flow(root, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_all(root, 8, LV_STATE_DEFAULT);
        lv_obj_set_style_pad_row(root, 6, LV_STATE_DEFAULT);
        refresh();
    }
};
extern const AppManifest manifest = {
    .appId = "PocketGallery",
    .appName = "Galeria",
    .appCategory = Category::User,
    .createApp = create<PocketGalleryApp>,
};
} // namespace tt::app::pocketgallery
