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
