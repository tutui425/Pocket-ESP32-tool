# Tactility Pocket Edition — Guition JC3248W535C

Port of the ESP32Pocket v2.5 Metro Edition Rev.11 feature set to Tactility OS.

## Non-negotiable hardware boundary

**Do not modify the Guition JC3248W535C display or touch drivers.** Do not edit panel initialization, AXS15231B/QSPI transport, touch I2C implementation, reset/IRQ handling, display rotation, or board startup. All UI work must use the public Tactility/LVGL services already provided by the selected board profile.

## Target board

- Guition JC3248W535C, ESP32-S3 N16R8 (16 MB flash, 8 MB OPI PSRAM).
- 320x480 AXS15231B QSPI display; capacitive touch integrated in the controller.
- Battery ADC: GPIO5 / ADC1_CH4.
- Battery divider documented as R26=33 kΩ (upper) and R27=100 kΩ (lower), giving Vbat = Vadc * 1.33.
- microSD: SD_MMC 1-bit interface, CLK=GPIO12, CMD=GPIO11, D0=GPIO13.
- Speaker amplifier: I2S BCLK=GPIO42, LRCK=GPIO2, DATA=GPIO41.

Confirm the exact board revision and installed Tactility profile before enabling any peripheral. Never reuse the ESP32Pocket ST7735 pin definitions on this board.

## Planned system features

1. Metro-style launcher and system status bar.
2. Battery icon and estimated state of charge.
3. Brazil-aware NTP clock/date.
4. Lock screen with PIN and optional wallpaper.
5. Gallery: JPG thumbnails, image viewer, fit/crop/zoom and file navigation.
6. Music player: MP3/WAV, library browsing, play/pause/seek/volume.
7. Adapted ESP32Pocket v2.5 apps: calculator, notes, alarms, Music Studio, WebRadio, settings and system information, subject to Tactility service/API support.

## Memory policy

The board has 8 MB PSRAM, but display buffers, LVGL draw buffers, image decode buffers, audio buffers and app state all compete for it. Wallpapers and gallery images must be decoded/scaled incrementally where possible. Do not retain full-resolution decoded copies of multiple images. Prefer JPEG thumbnails and a single reusable image buffer. Music playback should stream from storage instead of loading complete MP3/WAV files into RAM.

## Battery measurement

GPIO5 is connected to the battery through a 33 kΩ / 100 kΩ divider. The scale factor is 1.33. ADC calibration and attenuation must be configured using the ESP-IDF/Tactility-supported ADC interface, then checked against a multimeter on the actual board. Percentage is an estimate from a Li-ion voltage curve, not a coulomb-counter reading; charging, load, temperature and cell aging affect accuracy.

A pure conversion/estimation helper is provided in `battery_estimator.h`. The platform-specific ADC sampling and UI integration must be implemented through Tactility APIs without changing the board drivers.

## NTP and Brazilian time

Use `pool.ntp.br`, `a.ntp.br` and `b.ntp.br` (or the maintained Brazilian NTP pool configuration). Use the IANA timezone `America/Sao_Paulo`, not a hard-coded UTC offset, so historical/future DST rules are handled by the timezone database.

## Porting status

This is an integration scaffold, not a compiled firmware. The next step is to bind the battery helper, clock, storage, audio and LVGL views to the exact Tactility revision and app/service APIs used by the board profile.

## Native Tactility battery integration (research update)

The current Tactility codebase has a generic `battery-sense` driver that exposes a
`POWER_SUPPLY_TYPE` child with voltage and capacity properties. The statusbar
service already discovers a system power supply and displays its battery icon
from `POWER_SUPPLY_PROP_CAPACITY`. Therefore the preferred integration is to
declare the board's ADC/battery-sense device and let the existing service do
the status icon; do not write a second polling task or patch the statusbar
service unless the target firmware revision demonstrably lacks this feature.

See `guition-battery-sense-overlay.dts` for a proposed reference fragment only:
- ADC1 channel 4 / GPIO5
- attenuation 12 dB (verify against the ADC driver and board profile)
- multiplier 1330 (1.330)
- 3300 mV effective reference is provisional and must be calibrated.

This fragment is not validated for the Guition source revision. Merge it only after confirming the existing ADC controller node, binding, GPIO ownership and exact board profile. Do not paste it blindly or create duplicate ADC nodes.

Important: the currently inspected upstream Tactility main branch has the
generic battery-sense/statusbar infrastructure, but its tree did not expose
the Guition JC3248W535C board profile at the queried paths. The user's known
working Guition binary is newer/corrected than the source ZIP they possess.
Consequently this overlay is a reference, not a verified drop-in patch for
that binary/source pair. Before merging it into a board DTS, inspect the exact
board profile and ADC node labels for the firmware source revision in use.

## NTP

The inspected Tactility boot flow already initializes its NTP service. The
Pocket edition should configure the timezone to `America/Sao_Paulo` and use
Brazilian NTP servers (`pool.ntp.br`, `a.ntp.br`, `b.ntp.br`) only if the
target Tactility revision exposes configurable server settings. Do not create
a competing SNTP client if the system service already owns time synchronization.


## Launcher integration research

See [`launcher-integration.md`](launcher-integration.md) for the verified application-layer integration approach. It documents how to register a Metro launcher, select it through `launcherAppId`, retain the stock launcher for recovery, and reuse the native system statusbar (including its battery indicator). This is an architecture note, not a compiled launcher implementation.


## Gallery and music integration research

See [`gallery-music-integration.md`](gallery-music-integration.md) for the verified upstream filesystem/JPEG facilities, the bounded-memory gallery design, and the MP3/WAV audio pipeline and compatibility gates. This is research/architecture documentation, not implemented or tested firmware.


## Native built-in app implementation

The first firmware-source overlay is now in [`native-overlay/`](native-overlay/README.md). It adds a native Metro launcher translation unit and the small `InitApps.cpp` registration patch. The launcher reuses the system Notes and Files apps; Gallery remains visibly marked as in development until its storage path and file-viewer invocation are verified for the Guition profile. These files are intended to live inside the Tactility source tree and compile with the firmware, not be installed as external packages.

The overlay is based on upstream Tactility commit `d74f66b122ae5fb00aca39dbcc0127c4f9025afb`. It has not yet been compiled against the Guition-specific source revision or flashed to hardware. Do not set `launcherAppId=tactility.pocketlauncher` until that validation passes; retain the stock launcher as recovery.


### Native firmware apps

The `native-overlay/` directory now contains the first in-firmware app sources: Pocket Launcher, Calculator, and Unit Converter, plus an `InitApps.cpp` registration patch. They are C++ app manifests intended to compile as part of the Tactility firmware source tree. See [native overlay instructions](native-overlay/README.md) for the integration map and hardware-dependent items still awaiting the exact Guition source revision.


## Integration status and acceptance checklist

See [INTEGRATION-STATUS.md](INTEGRATION-STATUS.md) for the complete feature matrix, implementation states, dependencies, sequencing and release acceptance criteria. It explicitly separates source files prepared, firmware integration, successful compilation and physical validation.
