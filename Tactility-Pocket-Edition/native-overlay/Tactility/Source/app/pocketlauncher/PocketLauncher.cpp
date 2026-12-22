// SPDX-License-Identifier: Apache-2.0
// Native Metro launcher for Tactility. Uses the same package registry and
// tile collection as the stock launcher, so App Hub installs/removals appear
// without a hard-coded app list.
#include <app/event.h>
#include <app/manager.h>
#include <app/manifest.h>
#include <app/scheduler.h>
#include <app/start.h>

#include <atomic>
#include <new>
#include <string>

#include <lvgl/lvgl.h>
#include <lvgl_window_manager/system_bars.h>
#include <lvgl_window_manager/window_manager.h>

#include <Tactility/app/TileGrid.h>
#include <Tactility/app/launcher/LauncherMode.h>

#include <tactility/check.h>
#include <tactility/file_ops.h>
#include <tactility/log.h>

namespace tt::app::pocketlauncher {

constexpr auto* TAG = "PocketLauncher";

namespace {

struct Context {
    uint32_t appInstanceId = 0;
    TaskEventGroup* eventGroup = nullptr;
    uint32_t packagesChangedBit = 0;
    std::atomic<bool> packagesChanged { false };
    bool widgetsExist = false;
    bool iconsReloading = false;
    lv_obj_t* grid = nullptr;
};

void onPackagesChanged(void* userData) {
    auto* ctx = static_cast<Context*>(userData);
    ctx->packagesChanged = true;
    task_event_group_signal(ctx->eventGroup, ctx->packagesChangedBit);
}

void collectItems(lv_obj_t* grid, void* userData) {
    auto* ctx = static_cast<Context*>(userData);
    // Package icons and translated names are loaded on the file-operations
    // task, never from the LVGL thread.
    if (!tt::app::launcher::areAppIconsCurrent()) {
        ctx->packagesChanged = true;
        task_event_group_signal(ctx->eventGroup, ctx->packagesChangedBit);
    }
    tt::app::addTileGridItems(grid, tt::app::launcher::APPS_MODE.collect());
}

void onTilesCleared(lv_obj_t*, void*) {
    tt::app::launcher::releaseRetiredAppIcons();
}

struct StartAppJob {
    std::string appId;
};

void startApp(void* context) {
    auto* job = static_cast<StartAppJob*>(context);
    AppStartContext startContext {};
    uint32_t instanceId = 0;
    if (app_start_context_from_id(job->appId.c_str(), &startContext) == ERROR_NONE) {
        app_start_with_context(&startContext, &instanceId);
    }
    delete job;
}

void onAppClicked(lv_obj_t*, const LvglTileGridItem* item, void*) {
    auto* job = new (::std::nothrow) StartAppJob { item->id };
    if (job == nullptr || file_ops_queue(startApp, job, nullptr) != ERROR_NONE) {
        LOG_E(TAG, "Could not queue app start: %s", item->id);
        delete job;
    }
}

void createWidgets(lv_obj_t* parent, void* userData) {
    auto* ctx = static_cast<Context*>(userData);
    lv_obj_set_flex_flow(parent, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(parent, 0, LV_STATE_DEFAULT);

    const LvglTileGridConfig config = {
        .style = LVGL_TILE_GRID_STYLE_TILE,
        .icon_color = LVGL_TILE_GRID_ICON_COLOR_PRIMARY,
        .swipe_navigation = true,
        .callbacks = {
            .collect = collectItems,
            .on_clicked = onAppClicked,
            .on_long_pressed = nullptr,
            .on_key = nullptr,
            .resolve_image = nullptr,
            .resolve_icon = nullptr,
            .on_page_changed = nullptr,
            .on_tiles_cleared = onTilesCleared,
            .user_data = ctx,
        },
        .paging = getSystemBarsPaging(),
        .page = 0,
    };
    ctx->grid = lvgl_tile_grid_create(parent, &config);
    if (ctx->grid == nullptr) {
        LOG_E(TAG, "Could not create Metro app grid");
        return;
    }
    ctx->widgetsExist = true;
}

void destroyWidgets(void* userData) {
    auto* ctx = static_cast<Context*>(userData);
    ctx->widgetsExist = false;
    ctx->grid = nullptr;
}

void loadInitialLauncherData(void*) {
    tt::app::launcher::loadFavourites(nullptr);
    tt::app::launcher::loadPackageIcons(nullptr);
}

void reloadPackageIcons(void*) {
    tt::app::launcher::loadPackageIcons(nullptr);
}

} // namespace

int32_t appMain(int, char**) {
    Context ctx;
    ctx.appInstanceId = app_scheduler_current_app_id();

    TaskEventGroup eventGroup {};
    task_event_group_construct(&eventGroup);
    ctx.eventGroup = &eventGroup;

    AppEventSubscription appSubscription {};
    check(app_event_subscribe(&appSubscription, &eventGroup) == ERROR_NONE);

    FileOpsSubscription fileOpsSubscription {};
    file_ops_tag(&fileOpsSubscription, "Pocket Launcher");
    check(file_ops_subscribe(&fileOpsSubscription, &eventGroup) == ERROR_NONE);
    check(task_event_group_claim_bit(&eventGroup, &ctx.packagesChangedBit) == ERROR_NONE);
    check(app_manager_add_package_listener(onPackagesChanged, &ctx) == ERROR_NONE);

    WindowId window = 0;
    bool windowCreated = false;
    check(file_ops_queue(loadInitialLauncherData, nullptr, &fileOpsSubscription) == ERROR_NONE);

    bool shouldClose = false;
    while (!shouldClose) {
        task_event_group_wait_any(&eventGroup, nullptr, portMAX_DELAY);

        if (!windowCreated && file_ops_poll(&fileOpsSubscription) == ERROR_NONE) {
            window = window_manager_create_ext(ctx.appInstanceId, createWidgets, destroyWidgets, &ctx);
            windowCreated = true;
        }

        if (!ctx.iconsReloading && ctx.packagesChanged.exchange(false)) {
            if (file_ops_queue(reloadPackageIcons, nullptr, &fileOpsSubscription) == ERROR_NONE) {
                ctx.iconsReloading = true;
            } else {
                // Keep the change pending so the next event-loop iteration retries it.
                ctx.packagesChanged = true;
                LOG_E(TAG, "Could not queue package icon refresh");
            }
        }

        if (windowCreated && ctx.iconsReloading && file_ops_poll(&fileOpsSubscription) == ERROR_NONE) {
            ctx.iconsReloading = false;
            lvgl_lock();
            if (ctx.widgetsExist && ctx.grid != nullptr) {
                lvgl_tile_grid_request_repopulate(ctx.grid, true);
            }
            lvgl_unlock();
        }

        AppEvent event {};
        while (app_event_poll(&appSubscription, &event) == ERROR_NONE) {
            if (event.type == APP_EVENT_CLOSE) {
                shouldClose = true;
                break;
            }
        }
    }

    app_manager_remove_package_listener(onPackagesChanged, &ctx);
    if (windowCreated) {
        window_manager_remove(window);
    }
    tt::app::launcher::releaseRetiredAppIcons();
    check(file_ops_unsubscribe(&fileOpsSubscription) == ERROR_NONE);
    check(app_event_unsubscribe(&appSubscription) == ERROR_NONE);
    task_event_group_destruct(&eventGroup);
    return 0;
}

} // namespace tt::app::pocketlauncher

extern const ::AppManifest manifest = {
    .id = "tactility.pocketlauncher",
    .name = "Pocket Launcher",
    .category = APP_CATEGORY_SYSTEM,
    .location = { APP_LOCATION_MEMORY, reinterpret_cast<void*>(tt::app::pocketlauncher::appMain) },
    .flags = 0,
    .stack = {}
};
