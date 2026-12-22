# Native overlay — API compatibility notice

**Important:** the files in this directory were written against a newer Tactility API and are **not compatible with the supplied Tactility 0.7.0 source archive**. In particular, the launcher and calculator/converter use a different app manifest/runtime model, and `InitApps.cpp` does not exist in the 0.7.0 source tree.

Do not run `apply-overlay.sh` against Tactility 0.7.0 and do not copy these sources into that tree.

## Correct target for the supplied Guition source

Use [native-overlay-0.7.0](../native-overlay-0.7.0/README.md) instead. It contains a launcher using the 0.7.0 `App`, `AppManifest`, `AppRegistration`, and `Tactility.cpp` registration APIs.

The 0.7.0 launcher is currently a first integration step. It enumerates the manifests known to the firmware at runtime, including external apps registered during boot. Live package-change notifications, Metro personalization, calculator/converter ports, and remaining Pocket Edition apps are not yet implemented for this API revision.

## Hardware protection

Neither overlay should modify the Guition AXS15231B display/touch drivers, QSPI transport, panel initialization, board startup, or device-tree hardware configuration. Do not enable partial updates or hardware rotation.

## Validation

The 0.7.0 overlay has not yet been compiled with ESP-IDF or tested on the JC3248W535C. Do not select it as the boot launcher or flash a firmware based only on source integration. Keep the stock launcher available for recovery.
