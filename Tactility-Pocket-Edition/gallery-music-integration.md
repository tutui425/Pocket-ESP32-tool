# Gallery and music integration research

Status: API research and implementation plan only. No firmware app source has been compiled or tested on the Guition board.

## Compatibility boundary

All media apps must sit above the Tactility filesystem, JPEG decoder, LVGL and audio-stream services. Do not change the JC3248W535C display/touch driver, AXS15231B panel initialization, QSPI transport, touch controller, or board startup to implement gallery/player features.

The inspected upstream Tactility `main` tree is not proven to match the corrected Guition firmware binary or the user's source ZIP. Its APIs are architectural evidence only until the exact source revision is pinned.

## Gallery: verified reusable facilities

The current upstream tree already contains:
- `directory_list()` in `<tactility/filesystem/directory.h>` for enumerating directory entries without loading file contents.
- `jpeg_get_file_info()` and `jpeg_decode_file()` in `<jpeg/jpeg.h>`.
- JPEG decode scaling options 1:1, 1:2, 1:4 and 1:8.
- `jpeg_decode_file_blocks()` for block-wise decoding with a few KB of memory.
- An existing image-viewer `ImageLoader` implementation that decodes JPEG to RGB565 and reduces resolution based on the target display size and zoom.

### Proposed gallery behavior

1. Scan mounted storage paths (prefer the system's mounted SD path, commonly `/sdcard`, only after verifying the board's actual mount).
2. Enumerate JPG/JPEG files using `directory_list()`; do not read whole directories or image files into large RAM buffers.
3. Use JPEG header information for dimensions and file metadata.
4. Generate small thumbnails using JPEG 1:8 or 1:4 decoding, sized for the tile grid. Cache only a bounded number of thumbnails.
5. Open one selected image at a time. Decode at the smallest scale that meets the viewport; allow higher-resolution decode on zoom if memory permits.
6. Release the prior image buffer before opening another full-size image. Drop LVGL image-cache references before freeing backing buffers.
7. Treat progressive JPEG as unsupported unless the selected decoder revision explicitly adds support.
8. For very large images, prefer block decode where the UI can consume blocks; this avoids allocating a full decoded bitmap.
9. Keep file I/O and image decoding off the LVGL/UI thread. Hand completed buffers to the UI under the LVGL locking rules of the exact revision.

The existing upstream image-viewer loader currently supports JPEG, PNG and SVG, but PNG decoding allocates a full RGBA image. For the first Guition release, prioritize scaled JPEG and bounded thumbnail memory; do not make PNG full-resolution decoding a default path.

## Music player: verified facilities and open questions

The current upstream tree contains:
- A generic `audio-stream-module` under `Drivers/audio-stream-module`.
- A separate `audio-decoder-module` that wraps Espressif's audio codec decoder component.
- An Espressif simple decoder API with MP3 and WAV decoder types.
- Build defaults documenting that the current audio-stream path is decoder-only and the existing audiobook consumer is MP3-only. Several codecs are disabled by default to save flash.
- Device profiles include audio-stream as a module dependency when they have supported audio codec hardware.

### Proposed playback pipeline

`SD file (bounded reads) -> audio decoder -> PCM chunks -> Tactility audio stream -> board audio codec/I2S amplifier`

The player must stream bounded chunks; never read the entire MP3/WAV file into PSRAM. A single audio task owns the decoder and output stream. UI controls send commands to that task; they must not call decoder/codec operations directly from LVGL callbacks.

### Format and feature gates

- MP3: likely supported when the decoder module and MP3 codec are enabled in the firmware build. Confirm the exact target config before claiming support.
- WAV: the Espressif simple decoder declares WAV support, but this does not prove the current Tactility build enables it. Check codec build flags and supported PCM formats in the exact target revision.
- Seek: implement only after confirming decoder reset/frame parsing behavior and file-position semantics. MP3 seek may initially be approximate using file offsets or frame indexes.
- Volume: prefer the audio codec/stream service volume API if exposed by the target revision; otherwise apply bounded PCM gain in the audio task.
- Only one playback client should own the output stream at a time. Stop/close cleanly before another app opens audio.
- Confirm the Guition profile actually declares an audio codec/stream device and that its pin configuration matches the physical revision before enabling playback.

### Hardware caution

The project's earlier Guition wiring notes list I2S BCLK=GPIO42, LRCK=GPIO2 and DATA=GPIO41, but these pins must be rechecked against the exact board revision and its Tactility DTS. Do not add a new I2S driver or alter existing display/touch drivers as a shortcut.

## Required next source checks before writing app code

1. Pin the source revision matching the user's corrected Guition firmware binary, or obtain its corresponding source archive.
2. Confirm the Guition JC3248W535C device profile, mounted SD path, and whether the audio-stream module is included.
3. Read the exact audio stream public header and decoder module registration/build flags.
4. Confirm LVGL image ownership/cache rules in that same revision.
5. Add gallery and player as separate Tactility apps only after those checks. Keep the stock file manager and system audio services intact.

## Not implemented

- No gallery app source or thumbnails have been added.
- No MP3/WAV player source has been added.
- No SD or I2S pin definitions have been changed.
- No firmware has been compiled or tested on hardware.
