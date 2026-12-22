# Metro launcher integration plan

Status: architecture verified against the current upstream Tactility source tree; not yet compiled or installed on the Guition firmware.

## Integration boundary

The Metro home screen is an application-layer replacement. It must use the existing Tactility app manager, window manager, LVGL and system-bars APIs. It must not modify the Guition display/touch profile, AXS15231B initialization, QSPI transport, touch controller code, or board startup.

## Verified upstream behavior

The current upstream launcher is a built-in application registered through an `AppManifest`:
- application ID: `tactility.launcher`
- category: `APP_CATEGORY_SYSTEM`
- entry point: `appMain`
- it creates its UI through `window_manager_create_ext()`
- it uses the LVGL tile-grid component and the shared system-bars service
- app launch is routed through `app_start_context_from_id()` and `app_start_with_context()`

The boot settings loader reads `/settings/boot.properties` and recognizes `launcherAppId` and `autoStartAppId`. Boot initialization validates the configured launcher ID and falls back to the default launcher if the configured app cannot be found.

The statusbar service already owns system indicators, including Wi-Fi, Bluetooth, USB and battery. Battery is obtained from a ready system power-supply device that supports `POWER_SUPPLY_PROP_CAPACITY`. Therefore the Metro launcher must not draw a second battery icon or poll the ADC itself when the native battery-sense device is registered.

## Metro implementation approach

1. Add a dedicated launcher app with a unique ID (for example `tactility.pocketlauncher`) and a valid system/user manifest. Keep the existing stock launcher available as recovery.
2. Set `launcherAppId=tactility.pocketlauncher` in boot settings only after the custom app has been registered and tested. Do not hard-code the new launcher as the only boot path.
3. Build the home screen with LVGL widgets and Tactility window-manager APIs. Prefer ordinary full-screen invalidation/redraw; do not rely on panel partial-update commands or hardware rotation.
4. Use a responsive Metro tile layout for 320x480. Start with a small number of fixed tile sizes and restrained transitions. Defer live tile animation until memory and frame-time measurements are available.
5. Keep the shared system bars enabled so clock, connectivity and battery indicators continue to come from system services. The launcher may style its own content area but must not fork the statusbar service.
6. Use app-manager APIs to enumerate and launch installed apps. Store tile order, size and accent choices in the app's own settings file, not in board-driver configuration.
7. Add a recovery path: if the custom launcher is missing or fails validation, restore `tactility.launcher` in boot properties.

## Battery and statusbar interaction

The preferred battery path remains:
- board ADC channel for GPIO5 / ADC1_CH4, after verifying the exact board DTS and ADC binding;
- generic Tactility `battery-sense` device with multiplier 1330 for the documented 1.33 divider;
- native statusbar consumption of `POWER_SUPPLY_PROP_CAPACITY`.

The ADC reference voltage and attenuation are not yet validated against the target source revision or a physical multimeter. The DTS fragment in `guition-battery-sense-overlay.dts` is a reference only and must not be pasted blindly.

## Compatibility gate

The inspected upstream `main` tree is not proven to match the user's corrected Guition firmware binary or source ZIP. Before writing build-integrated C++ files, pin the exact Tactility revision and inspect its Guition board profile, app build registration, boot-settings API, and LVGL/window-manager headers. A missing profile or mismatched APIs is a stop condition, not a reason to patch the display/touch drivers.

## Not implemented yet

- No launcher source code has been added to the firmware build.
- No boot properties have been changed.
- No display/touch driver has been modified.
- No firmware has been compiled or tested on hardware.
