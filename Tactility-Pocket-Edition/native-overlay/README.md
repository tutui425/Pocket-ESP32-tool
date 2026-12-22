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
