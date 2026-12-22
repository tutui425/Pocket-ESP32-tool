# Pocket Edition overlay — Tactility 0.7.0

This overlay targets the **Tactility 0.7.0 source layout** in the supplied archive. It is separate from `native-overlay/`, whose app sources use a newer, incompatible API.

## Included

- `Tactility/Source/app/pocketlauncher/PocketLauncher.cpp`: firmware-resident launcher using the 0.7.0 `App`, `AppManifest`, and app registry APIs.\n- `Tactility/Source/app/pocketcalculator/PocketCalculator.cpp`: basic four-operation calculator with decimal input.\n- `Tactility/Source/app/pocketconverter/PocketConverter.cpp`: length, mass, and temperature conversions.\n- `Tactility/Source/app/pocketgallery/PocketGallery.cpp`: lightweight SD-card image browser that opens the native Image Viewer.
- `apply-overlay.sh`: validates expected 0.7.0 registry anchors, copies all four app sources, and registers their manifests in `Tactility/Source/Tactility.cpp`.

The launcher enumerates `getAppManifests()`, filters hidden apps, and launches selected apps through `app::start()`. Calculator and converter use the 0.7.0 `App` lifecycle and LVGL controls. The apply script also reconfigures the existing SNTP service to `pool.ntp.br` and changes the system timezone defaults to `America/Sao_Paulo`; it does not add a competing time-sync client. In 0.7.0, `Tactility.cpp` also registers installed apps found under mounted filesystem `/app` directories during boot. Third-party apps installed through that mechanism are therefore included in the launcher list after boot. This version does not yet subscribe to live install/uninstall events; refresh requires restarting the launcher/device.

## Apply

```bash
bash /path/to/native-overlay-0.7.0/apply-overlay.sh /path/to/Tactility-0.7.0
```

The script refuses to proceed if expected 0.7.0 source anchors are absent or already modified. It does not change device profiles, DTS files, display/touch drivers, panel initialization, partition tables, or the stock launcher manifest. The custom launcher is registered but is **not** selected as the boot launcher automatically; keep the stock launcher as recovery until build and board testing are complete.

## Validation status

- Source layout, app lifecycle, manifest fields, registration points, and app-list filtering inspected against the supplied Tactility 0.7.0 ZIP.
- Launcher implementation aligned with the 0.7.0 `App`/`AppManifest` API and native LVGL APIs.
- **Not yet compiled** with ESP-IDF against the Guition profile.
- **Not tested** on JC3248W535C hardware.
- This is not a flashable firmware.

## Protected hardware boundary

Do not modify the Guition AXS15231B display/touch drivers, QSPI transport, panel initialization, board startup, or device-tree hardware description. Do not enable partial updates or hardware rotation. Metro visuals must remain in the app/UI layer.
