# Native Tactility app overlay

This directory contains source files intended to be placed **inside the Tactility source tree**. These are not installable packages and do not use the app hub/package installer.

## First native component: Pocket Launcher

Copy:

`Tactility/Source/app/pocketlauncher/PocketLauncher.cpp`

into the matching Tactility checkout, then apply `InitApps.cpp.patch` from the root of that checkout:

```sh
git apply Tactility-Pocket-Edition/native-overlay/InitApps.cpp.patch
```

The upstream Tactility CMake configuration recursively collects `Tactility/Source/*.cpp`, so the new translation unit is compiled as part of the main firmware component. The explicit `InitApps.cpp` registration adds its manifest to the built-in app manager, just like Notes and Files.

The launcher currently exposes the existing native Notes and Files apps, plus the existing Image Viewer as a first Gallery entry point. It does not copy or fork those existing apps. The Image Viewer expects a file/folder argument in the upstream implementation; therefore the Gallery tile is a temporary entry point and must be upgraded to pass the configured image directory after the Guition storage mount is verified.

## Selecting it as the boot launcher

Only after the firmware compiles and the app appears in the built-in app registry, set this in the device's `/settings/boot.properties`:

```properties
launcherAppId=tactility.pocketlauncher
```

Keep the stock `tactility.launcher` registered as a recovery option. If the custom launcher fails to start, restore:

```properties
launcherAppId=tactility.launcher
```

Do not change display/touch drivers, panel initialization, QSPI transport, touch controller code, board startup, or device-tree hardware configuration as part of this launcher overlay.

## Compatibility and validation

The overlay is based on the public Tactility source API observed at commit `d74f66b122ae5fb00aca39dbcc0127c4f9025afb`. It has **not** been compiled against the Guition firmware source revision and has not been tested on the board. The corrected Guition BIN and the source ZIP may represent different revisions, so first reconcile the exact source tree before applying it.

The initial launcher is deliberately conservative: ordinary LVGL widgets, no panel partial updates, no hardware rotation, no custom display/touch code, and no animated live tiles. Verify that the target build's LVGL version and API signatures match the pinned upstream source before treating it as build-ready.


## Current native app set

The overlay now includes three firmware-resident app sources:

- **Pocket Launcher** — Metro-style home screen; reuses the built-in Notes and Files apps.
- **Pocket Calculator** — basic +, −, × and ÷ operations.
- **Pocket Converter** — °C/°F and km/mile conversions.

All three manifests are registered by the updated `InitApps.cpp.patch`. The CMake file in the inspected upstream revision uses `file(GLOB_RECURSE SOURCE_FILES Source/*.c*)`, so new C++ translation units under `Tactility/Source/` are included automatically.

## Existing native functionality reused

- Notes, Files, Image Viewer, System Info, Time & Date, and the stock Launcher already exist as built-in apps in the inspected Tactility source. The Pocket launcher calls the registered Notes and Files apps; image files remain associated with the built-in Image Viewer through the existing file-extension registration.
- System Info already reports memory and mounted storage; it should be reused rather than cloning another system monitor.
- Time & Date and the system NTP service should be configured rather than implementing a second time client.

## Not yet safe to enable for the Guition target

- **Gallery shortcut:** a dedicated Gallery browser still needs the actual Guition SD mount path. The existing Image Viewer requires a folder argument, so the launcher currently labels Gallery as in development rather than launching it without a path.
- **Music player / WebRadio:** the source has decoder and audio-stream modules, but the Guition device profile's codec dependency, I2S codec binding, and exact board revision must be confirmed before compiling an audio app.
- **Battery percentage:** Tactility has a generic battery-sense driver and statusbar integration. The Guition profile/ADC description is absent from the inspected upstream tree, so GPIO5 must not be enabled by copying an unverified DTS fragment.
- **Alarm:** do not assume a DS3231 exists on the Guition board. RTC support needs a confirmed module and wiring; software alarms can be designed separately after the time-service API is pinned.

The source overlay is pinned to upstream commit `d74f66b122ae5fb00aca39dbcc0127c4f9025afb`. No firmware build or hardware test has been performed. The user's corrected Guition BIN and source ZIP may be from different revisions. Reconcile that source revision before applying the patch or setting `launcherAppId`. Display and touch drivers remain out of scope and must not be edited.
