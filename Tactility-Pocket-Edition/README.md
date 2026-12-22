# Tactility Pocket Edition — Guition JC3248W535C

Port of the ESP32Pocket v2.5 Metro Edition Rev.11 feature set to Tactility OS.

## Non-negotiable hardware boundary

**Do not modify the Guition JC3248W535C display or touch drivers.** Do not edit panel initialization, AXS15231B/QSPI transport, touch I2C implementation, reset/IRQ handling, display rotation, or board startup. All UI work must use the public Tactility/LVGL services already provided by the selected board profile.

## Target board

- Guition JC3248W535C, ESP32-S3 N16R8 (16 MB flash, 8 MB OPI PSRAM).
- 320x480 AXS15231B QSPI display; capacitive touch integrated in the controller.
- Battery ADC: GPIO5 / ADC1_CH4.
- Battery divider documented as R26=33 kΩ (upper) and R27=100 kΩ (lower), giving Vbat = Vadc * 1.33.
- microSD: SPI3 (não SD_MMC), CS=GPIO10, MOSI=GPIO11, MISO=GPIO13, CLK=GPIO12; mount path `/sdcard`.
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

## Estado da integração

O overlay `native-overlay-0.7.0/` foi aplicado e compilado com a fonte Tactility 0.7.0 e o perfil Guition JC3248W535C. O build aprovado usou ESP-IDF 5.5.2, target `esp32s3`, flash de 16 MB e PSRAM OPI de 8 MB. Isso valida compilação e link do firmware; não substitui o teste físico na placa.

## Native Tactility battery integration (research update)

The supplied Tactility 0.7.0 source does not contain the generic `battery-sense` binding/driver described by newer upstream revisions. Do not apply the proposed battery-sense DTS fragment to this source. The 0.7.0 statusbar uses the HAL `PowerDevice` interface; GPIO5 ADC integration must be implemented only after identifying a supported ADC API and the exact board ownership/configuration.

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

The original `native-overlay/` is a historical scaffold for a newer Tactility API and remains incompatible with the supplied 0.7.0 source. Use only [`native-overlay-0.7.0/`](native-overlay-0.7.0/README.md) for this board/source pair. The four apps are native in-firmware applications registered through `Tactility.cpp`; they are not external APKs/packages.

The stock launcher must remain available as recovery until physical validation passes. No physical board was available in this audit, so no display, touch, SD, NTP, crash or thermal behavior is claimed.


### Native firmware apps

The `native-overlay-0.7.0/` directory contains 0.7.0-targeted in-firmware sources for Pocket Launcher, Calculator, Unit Converter and Gallery. The integration script registers them in `Tactility.cpp`; no `InitApps.cpp` exists in this source version. See [native overlay instructions](native-overlay-0.7.0/README.md) and [INTEGRATION-STATUS.md](INTEGRATION-STATUS.md).


## Integration status and acceptance checklist

See [INTEGRATION-STATUS.md](INTEGRATION-STATUS.md) for the complete feature matrix, implementation states, dependencies, sequencing and release acceptance criteria. It explicitly separates source files prepared, firmware integration, successful compilation and physical validation.

## Build reproduzível

```bash
export IDF_PATH=/home/ubuntu/tactility-dev/esp-idf-5.5.2
export IDF_TOOLS_PATH=/home/ubuntu/tactility-dev/.espressif
source "$IDF_PATH/export.sh"
cd /caminho/para/Tactility-v0.7.0
../Pocket-ESP32-tool/Tactility-Pocket-Edition/native-overlay-0.7.0/apply-overlay.sh .
idf.py set-target esp32s3
idf.py build
```

O script corrige a URL quebrada do EPDiy para `https://github.com/vroland/epdiy.git`, fixa a referência Git `2.1.0` (commit `3e678e90fb2312b26d3760022af1643c58f750e1`, compatível com IDF 5.5) e remove a regra `AlwaysRun` que apagava `devicetree.c` durante builds paralelos. O lockfile deve registrar essa revisão antes do build.

Os artefatos do build aprovado estão em `release/`, acompanhados de `SHA256SUMS` e `flash-instructions.md`. Eles incluem firmware, bootloader, tabela de partições e imagens FAT de sistema/dados. O firmware original instalado na placa não foi modificado.
