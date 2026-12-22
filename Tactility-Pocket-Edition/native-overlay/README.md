# Native Tactility app overlay

This directory contains source files intended to be incorporated **inside the Tactility source tree**. They are not installable app packages and are not meant to be copied to the SD card as external apps.

## Applying the overlay

From any machine with the Tactility source checkout and Git installed:

```bash
bash /path/to/native-overlay/apply-overlay.sh /path/to/Tactility
```

The script first checks that `InitApps.cpp.patch` applies cleanly. If the source revision differs, it stops before copying files. It then copies the three app source directories into `Tactility/Source/app/` and registers their manifests in `Tactility/Source/InitApps.cpp`.

Tactility's `Tactility/CMakeLists.txt` uses `file(GLOB_RECURSE SOURCE_FILES Source/*.c*)`, so the new C++ sources are picked up by CMake on the next configure. The script does not change CMake files, device profiles, partition tables, display/touch drivers, or board hardware configuration.

This is an integration helper, not a claim that the resulting firmware has already compiled. Build the target device profile after applying it and resolve any source-revision/API differences before flashing.

## Pocket Launcher

Copy:

`Tactility/Source/app/pocketlauncher/PocketLauncher.cpp`

into the matching Tactility checkout, then register its manifest in `Tactility/Source/InitApps.cpp` using the supplied patch (after checking that the target file matches the pinned source revision).

The launcher is built around Tactility's own app registry and tile-grid APIs:

- `APPS_MODE.collect()` supplies the visible app list using the same filtering, naming, favourites and icon rules as the stock launcher.
- `app_manager_add_package_listener()` notifies the launcher when a package is installed or removed.
- Package icon/name refresh runs on the file-operations task, then the grid is repopulated.
- App launch uses `app_start_context_from_id()` and `app_start_with_context()`.

Consequently, compatible apps installed through App Hub or another Tactility package-install path that registers/unregisters a package in the app manager appear in the launcher automatically. No hard-coded tile entry is needed. Built-in apps are included through the same stock app collection. Hidden, headless, and incompatible apps are filtered by the stock collection logic.

This implementation deliberately reuses Tactility's stock app collection rather than maintaining a second app database. The current tile grid uses the built-in tile style; Metro-specific colors, tile sizing, and per-app pinning can be refined without changing package discovery.

## Selecting it as the boot launcher

Only after the firmware compiles and the app appears in the built-in app registry, set this in the device's `/settings/boot.properties`:

```properties
launcherAppId=tactility.pocketlauncher
```

Keep the stock `tactility.launcher` registered as a recovery option. If the custom launcher fails to start, restore:

```properties
launcherAppId=tactility.launcher
```

## Current native app set

The overlay currently contains these firmware-resident app sources:

- **Pocket Launcher** — Metro-oriented home screen with automatic app discovery and refresh after package installation/removal.
- **Pocket Calculator** — basic +, −, × and ÷ operations.
- **Pocket Converter** — °C/°F and km/mile conversions.

The launcher reuses built-in Notes, Files, Image Viewer, System Info, Time & Date and other registered apps instead of duplicating them. The stock launcher remains available as a recovery option.

## Existing Tactility functionality to reuse

- Notes, Files, Image Viewer, System Info, Time & Date, App Hub and the stock Launcher are already built-in apps in the inspected upstream source.
- System Info already reports memory and mounted storage; reuse it rather than cloning another system monitor.
- Time & Date and the system NTP service should be configured rather than implementing a second time client.
- App Hub package changes are reflected through the app-manager package listener used by the Pocket Launcher.

## Not yet safe to enable for the Guition target

- **Gallery shortcut:** a dedicated Gallery browser still needs the actual Guition SD mount path. The existing Image Viewer expects a file/folder argument, so a separate Gallery browser must be implemented only after the mount point is verified.
- **Music player / WebRadio:** decoder and audio-stream modules exist upstream, but the Guition device profile's codec dependency, I2S codec binding, and exact board revision must be confirmed before compiling an audio app.
- **Battery percentage:** Tactility has a generic battery-sense driver and statusbar integration. The Guition profile/ADC description must be checked before enabling GPIO5; do not copy the reference DTS fragment blindly.
- **Alarm:** do not assume a DS3231 exists on the Guition board. Software alarms can be designed separately after the time-service API is pinned.

## Hardware protection

Do not change display/touch drivers, panel initialization, QSPI transport, touch controller code, board startup, or device-tree hardware configuration as part of the launcher overlay. In particular, do not introduce display partial updates or hardware rotation workarounds.

## Compatibility and validation

The overlay is based on the public Tactility source API observed at commit `d74f66b122ae5fb00aca39dbcc0127c4f9025afb`. The launcher now uses the same app collection and package-change notification mechanisms as the stock launcher at that revision.

It has **not** been compiled against the Guition firmware source revision and has not been tested on the board. The corrected Guition BIN and source ZIP may be from different revisions. Reconcile the exact source tree before applying the patch or setting `launcherAppId`. Verify the target LVGL/API versions and validate `InitApps.cpp.patch` against the actual file before applying it.

No firmware build or hardware test has been performed. Display and touch drivers remain out of scope and must not be edited.


## Full project status

The complete feature-by-feature implementation matrix, compatibility gates, test plan and release criteria are maintained in [INTEGRATION-STATUS.md](../../INTEGRATION-STATUS.md). The three app sources in this directory are prepared but remain uncompiled against the Guition source revision. Do not treat this overlay as a flashable firmware or mark the remaining planned features as implemented.
