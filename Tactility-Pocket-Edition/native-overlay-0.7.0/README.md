# Pocket Edition overlay — Tactility 0.7.0

This overlay targets the **Tactility 0.7.0 source layout** in the supplied archive. It is separate from `native-overlay/`, whose app sources use a newer, incompatible API.

## Included

- `Tactility/Source/app/pocketlauncher/PocketLauncher.cpp`: firmware-resident launcher using the 0.7.0 `App`, `AppManifest`, and app registry APIs.
- `Tactility/Source/app/pocketconverter/PocketConverter.cpp`: length, mass, and temperature conversions.\n- `Tactility/Source/app/pocketgallery/PocketGallery.cpp`: lightweight SD-card image browser that opens the native Image Viewer.
- `apply-overlay.sh`: validates expected 0.7.0 registry anchors, copies Pocket Launcher, Pocket Converter, and Pocket Gallery, and registers their manifests in `Tactility/Source/Tactility.cpp`.

The launcher enumerates `getAppManifests()`, filters hidden apps, and launches selected apps through `app::start()`. The converter uses the 0.7.0 `App` lifecycle and LVGL controls. The apply script also reconfigures the existing SNTP service to `pool.ntp.br` and changes the system timezone defaults to `America/Sao_Paulo`; it does not add a competing time-sync client. In 0.7.0, `Tactility.cpp` also registers installed apps found under mounted filesystem `/app` directories during boot. Third-party apps installed through that mechanism are therefore included in the launcher list after boot. This version does not yet subscribe to live install/uninstall events. The launcher rebuilds its manifest list in `onShow()`, so returning to it after App Hub causes a refresh; a full device restart is not required.

## Apply

```bash
bash /path/to/native-overlay-0.7.0/apply-overlay.sh /path/to/Tactility-0.7.0
```

The script validates every source file and patch anchor before writing. It stages the changes in a temporary directory on the target filesystem (so atomic renames do not fail across mount points) and restores the original files if an application step fails. It refuses to proceed if expected 0.7.0 source anchors are absent, ambiguous, or already modified. It does not change device profiles, DTS files, display/touch drivers, panel initialization, partition tables, or the stock launcher manifest. The hardware overlay adds a Guition `PowerDevice` for GPIO5/ADC1_CH4, adds it to the board HAL configuration, and selects Pocket Launcher after first-run setup. The stock launcher remains the fallback. The lock screen provides clock/date, a Metro-style dark-blue gradient inspired by ESP32Pocket v2.5 Rev.11, and a touch-drawn 3x3 unlock pattern. On first use, the pattern is created and confirmed; its FNV-1a verifier is stored in Preferences/NVS, not the point sequence. This is a basic local lock screen, not cryptographic device security. The previous swipe-only unlock is no longer used when a pattern is configured.

## Validation status

- Source layout, app lifecycle, manifest fields, registration points, and app-list filtering inspected against the supplied Tactility 0.7.0 ZIP.
- Launcher implementation aligned with the 0.7.0 `App`/`AppManifest` API; null manifests are removed before sorting, and each tile retains its manifest with an LVGL-delete-managed context.
- Pattern lock implementation uses LVGL touch events and `Preferences` persistence. The pattern must contain at least four distinct points and is confirmed during setup. The stored value is a non-cryptographic 32-bit FNV-1a hash; this is deterrence against casual access, not strong authentication.
- Gallery entry callbacks own their path context until LVGL deletes the corresponding button; browsing starts at `/sdcard` so standard folders such as `DCIM`, `Pictures`, and `Download` can be reached. Only PNG is listed because Tactility 0.7.0 enables LodePNG while JPEG/BMP decoders are disabled.
- The duplicate Pocket Calculator is removed as requested. The supplied Tactility 0.7.0 source archive does not register a native Calculator app, so the calculator already present on the user device must be verified in the final firmware.
- Battery metrics are provided through the board `PowerDevice`; native statusbar and native Power app consume the same metrics. The 33k/100k divider ratio is 1.33, but the ADC reading still requires calibration against a measured battery voltage on the actual board. Charge current and charging state are not available from the GPIO5 voltage divider.
- Converter rejects empty, malformed, and non-finite input.
- Overlay script validates/stages all modifications and rolls back on write failure.
- NTP/timezone edits change defaults only; previously persisted timezone preferences can override those defaults.
- **Not yet compiled** with ESP-IDF against the Guition profile. The pattern-lock, GPIO6 power-key, and power-menu changes are pending compilation and touch/button testing.
- The native Display Settings app already provides backlight brightness and an inactivity timeout (backlight off). The overlay now patches the native 0.7.0 toolbar navigation icon from Close to Home; its existing `app::stop()` action returns to the previous app (normally Pocket Launcher), so the same control serves as Home and Back. This is a top-toolbar navigation action, not a new bottom navigation bar. A quick-brightness shortcut has not been added.
- An MP3 player has **not** been added yet. Tactility 0.7.0 has no integrated MP3 decoder or shared audio-output HAL for this Guition profile; adding a file-list UI alone would not produce working playback. Decoder integration and arbitration with other audio apps remain prerequisites.
- GPIO6 power-key handler is included as an isolated board-profile component: short press queues a Pocket Launcher relaunch to reset its in-memory unlocked state; a 1.5-second press opens an LVGL power menu with Restart, Deep Sleep, Light Sleep, and Cancel. Both sleep modes wait for key release and configure GPIO6 as a low-level wake source; Light Sleep returns to the running UI, while Deep Sleep restarts the device on wake. GPIO7 remains reserved. The power menu and key handler have not yet been compiled or hardware-tested; verify the physical connector wiring before connecting a switch. A dedicated quick-brightness shortcut is not implemented. Native Display Settings continues to provide brightness and inactivity timeout.
- **Not tested** on JC3248W535C hardware.
- This is not a flashable firmware.

## Protected hardware boundary

Do not modify the Guition AXS15231B display/touch drivers, QSPI transport, panel initialization, or device-tree hardware description. The only board-profile changes are registering the ADC-based PowerDevice and adding its component dependencies. Do not enable partial updates or hardware rotation. Metro visuals must remain in the app/UI layer.
