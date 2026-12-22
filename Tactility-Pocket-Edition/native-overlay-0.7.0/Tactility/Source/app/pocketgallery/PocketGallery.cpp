// SPDX-License-Identifier: Apache-2.0
// Pocket Gallery — lightweight SD browser using Tactility's native Image Viewer.
#include <Tactility/app/App.h>
#include <Tactility/app/AppContext.h>
#include <Tactility/app/AppManifest.h>
#include <Tactility/app/imageviewer/ImageViewer.h>
#include <Tactility/file/File.h>
#include <lvgl.h>

#include <algorithm>
#include <cctype>
#include <memory>
#include <string>
#include <vector>

namespace tt::app::pocketgallery {

namespace {
struct GalleryEntry {
    std::string path;
    bool directory;
};

bool isImage(const std::string& name) {
    const auto dot = name.find_last_of('.');
    if (dot == std::string::npos) return false;
    std::string extension = name.substr(dot);
    std::transform(extension.begin(), extension.end(), extension.begin(),
        [](unsigned char value) { return static_cast<char>(std::tolower(value)); });
    return extension == ".jpg" || extension == ".jpeg" ||
           extension == ".png" || extension == ".bmp";
}

void deleteEntryContext(lv_event_t* event) {
    delete static_cast<GalleryEntry*>(lv_event_get_user_data(event));
}

} // namespace

class PocketGalleryApp final : public App {
    lv_obj_t* root = nullptr;
    std::string currentPath = "/sdcard";
    std::vector<dirent> entries;

    void goUp() {
        if (currentPath == "/sdcard") return;
        const auto slash = currentPath.find_last_of('/');
        if (slash == std::string::npos || slash < std::string("/sdcard").size()) {
            currentPath = "/sdcard";
        } else {
            currentPath = currentPath.substr(0, slash);
        }
        refresh();
    }

    static void onEntryPressed(lv_event_t* event) {
        auto* self = static_cast<PocketGalleryApp*>(lv_event_get_user_data(event));
        auto* entry = static_cast<GalleryEntry*>(
            lv_event_get_user_data(event) == nullptr ? nullptr :
            lv_obj_get_user_data(lv_event_get_target_obj(event)));
        if (self == nullptr || entry == nullptr) return;
        if (entry->directory) {
            self->currentPath = entry->path;
            self->refresh();
        } else {
            imageviewer::start(entry->path);
        }
    }

    void addEntry(lv_obj_t* list, const dirent& item) {
        const std::string name(item.d_name);
        const std::string path = file::getChildPath(currentPath, name);
        const bool directory = item.d_type == TT_DT_DIR ||
            (item.d_type == TT_DT_UNKNOWN && file::isDirectory(path));
        if (!directory && !isImage(name)) return;

        auto* button = lv_btn_create(list);
        lv_obj_set_width(button, LV_PCT(100));
        lv_obj_set_height(button, 42);
        lv_obj_set_style_radius(button, 3, LV_STATE_DEFAULT);

        auto* label = lv_label_create(button);
        const std::string caption = (directory ? "[+] " : "[IMG] ") + name;
        lv_label_set_text(label, caption.c_str());
        lv_label_set_long_mode(label, LV_LABEL_LONG_DOT);
        lv_obj_set_width(label, LV_PCT(100));
        lv_obj_center(label);

        auto* context = new GalleryEntry{path, directory};
        lv_obj_set_user_data(button, context);
        lv_obj_add_event_cb(button, deleteEntryContext, LV_EVENT_DELETE, context);
        lv_obj_add_event_cb(button, onEntryPressed, LV_EVENT_CLICKED, this);
    }

    void refresh() {
        if (root == nullptr) return;
        lv_obj_clean(root);

        auto* heading = lv_label_create(root);
        lv_label_set_text(heading, currentPath.c_str());
        lv_obj_set_width(heading, LV_PCT(100));
        lv_label_set_long_mode(heading, LV_LABEL_LONG_DOT);

        if (currentPath != "/sdcard") {
            auto* back = lv_btn_create(root);
            lv_obj_set_width(back, LV_PCT(100));
            lv_obj_set_height(back, 38);
            auto* label = lv_label_create(back);
            lv_label_set_text(label, "< Voltar");
            lv_obj_center(label);
            lv_obj_add_event_cb(back, [](lv_event_t* event) {
                auto* self = static_cast<PocketGalleryApp*>(lv_event_get_user_data(event));
                if (self != nullptr) self->goUp();
            }, LV_EVENT_CLICKED, this);
        }

        entries.clear();
        const int count = file::scandir(
            currentPath, entries, file::direntFilterDotEntries, file::direntSortAlphaAndType);
        if (count < 0) {
            auto* error = lv_label_create(root);
            lv_label_set_text(error, "Nao foi possivel abrir a pasta. Verifique o cartao SD.");
            lv_label_set_long_mode(error, LV_LABEL_LONG_WRAP);
            return;
        }

        auto* list = lv_obj_create(root);
        lv_obj_set_width(list, LV_PCT(100));
        lv_obj_set_flex_grow(list, 1);
        lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_all(list, 2, LV_STATE_DEFAULT);
        lv_obj_set_style_pad_row(list, 4, LV_STATE_DEFAULT);
        lv_obj_set_style_border_width(list, 0, LV_STATE_DEFAULT);
        lv_obj_remove_flag(list, LV_OBJ_FLAG_SCROLLABLE);

        for (const auto& entry : entries) addEntry(list, entry);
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
