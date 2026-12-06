# Third-party notices

This repository is a fork of **xiaozhi-esp32**. It contains code, generated
fonts, and release binaries that include third-party components. The MIT
license in [`LICENSE`](LICENSE) covers the upstream project and this fork's own
changes only. It does **not** replace the licenses below.

If you redistribute the source **or a compiled binary**, keep this file and the
[`licenses/`](licenses/) directory with it. The GitHub release ZIPs and the
browser installer are packaged with these files for that reason.

## Upstream project

| Component | License | Copyright / source |
| --- | --- | --- |
| xiaozhi-esp32 | MIT | Shenzhen Xinzhi Future Technology Co., Ltd. and contributors — <https://github.com/78/xiaozhi-esp32> |

The full MIT text is in [`LICENSE`](LICENSE). This fork keeps the upstream
copyright lines and adds its own.

## Espressif ESP-IDF and managed components

ESP-IDF is licensed under the **Apache License 2.0**. The full text is in
[`licenses/Apache-2.0.txt`](licenses/Apache-2.0.txt). ESP-IDF also bundles
third-party subcomponents under their own BSD, MIT, and Apache terms. The
principal license texts are included in [`licenses/`](licenses/); the
per-component copyright lines remain in the ESP-IDF source tree at the exact
version used to build the image (5.5.6). If you redistribute a binary
commercially, also include the ESP-IDF license bundle from that version.

The component list covers the whole source tree, including boards that this
fork does not build. The prebuilt 128x64 image links only the subset used by
the bread-compact ESP32 board. Components that are present in the dependency
graph but not linked into the image are still listed here so the source build
is covered.

| Component | Version | License |
| --- | --- | --- |
| ESP-IDF (FreeRTOS, lwIP, mbedTLS, newlib, protobuf-c, MQTT, etc.) | 5.5.6 | Apache-2.0, with their own sub-component notices |
| espressif/esp-sr | 2.1.5 | Espressif MIT — **use restricted to Espressif products** (see below) |
| espressif/esp-dsp | 1.6.0 | Apache-2.0 |
| espressif/dl_fft | 0.8.0 | Apache-2.0 in the compiled source headers; the component metadata declares MIT (see below) |
| espressif/esp_new_jpeg | 0.6.1 | Espressif MIT — **use restricted to Espressif products** (see below) |
| espressif/esp_codec_dev | 1.4.0 | Apache-2.0 |
| espressif/adc_battery_estimation, adc_mic, button, cmake_utilities, knob, led_strip | 0.2.2, 0.2.3, 4.1.7, 0.5.3, 1.1.0, 3.0.3 | Apache-2.0 |
| espressif/esp_io_expander, esp_io_expander_tca9554, esp_io_expander_tca95xx_16bit | 1.2.1, 2.0.0, 2.0.2 | Apache-2.0 |
| espressif/esp_lcd_axs15231b, esp_lcd_gc9a01, esp_lcd_ili9341, esp_lcd_panel_io_additions, esp_lcd_spd2010, esp_lcd_st77916, esp_lcd_st7796 | 1.0.1~1, 2.0.1, 1.2.0, 1.0.1~1, 1.0.2, 1.0.1, 1.3.5 | Apache-2.0 |
| espressif/esp_lcd_touch, esp_lcd_touch_cst816s, esp_lcd_touch_ft5x06, esp_lcd_touch_gt1151, esp_lcd_touch_gt911 | 1.2.1, 1.1.2, 1.0.7, 1.1.1, 1.2.1 | Apache-2.0 |
| espressif/esp_lvgl_port | 2.6.3 | Apache-2.0 |
| espressif/esp_mmap_assets | 2.0.1 | Apache-2.0 |
| espressif2022/esp_emote_gfx | 1.2.0~1 | Apache-2.0 |
| espressif2022/image_player | 1.1.0 | Apache-2.0 |
| espressif/freetype | 2.15.0 | FreeType License (FTL) or GPLv2 — this project uses the FTL option; see [`licenses/FreeType.txt`](licenses/FreeType.txt) |

FreeType is in the dependency graph, but **the linker does not pull any
FreeType object files into the prebuilt OLED image**. The archive appears on
the link line, but the 2.1.0 map contains no `libfreetype.a(...)` object
references and no `FT_*` symbols. If you enable FreeType in a custom build,
confirm that you are relying on the FTL option and not GPLv2.

`dl_fft` is linked into the 128x64 image through the audio front end. Its
component metadata declares MIT, but the source files compiled into this
firmware carry Apache-2.0 headers (Copyright 2018-2025 Espressif Systems
(Shanghai) CO LTD, with a 2024 contributor credit to f4lcOn). It is therefore
treated as Apache-2.0 here; the full text is in
[`licenses/Apache-2.0.txt`](licenses/Apache-2.0.txt).

### ESP-SR / wake-word models

`esp-sr` is distributed under the **Espressif MIT License**, whose permission is
limited to use on **Espressif products**. The full text, with the 2018
Espressif copyright, is in [`licenses/ESP-SR.txt`](licenses/ESP-SR.txt).

Both release variants (128x64 and 128x32) enable the WakeNet9s model
**`wn9s_hiesp`** (“Hi ESP”). The 125 KB model is stored in the `assets`
partition and is loaded with `srmodel_load()`. The Chinese
`wn9_nihaoxiaozhi_tts` model is not selected or packed.

The model is Copyright Espressif Systems and may only be used on Espressif
chips. The firmware targets the ESP32, an Espressif chip, so this restriction
is satisfied. The model must not be extracted and used with non-Espressif
hardware.

To build a button-only image without the model:

```text
CONFIG_USE_ESP_WAKE_WORD=n
# CONFIG_SR_WN_WN9S_HIESP is not set
```

### esp_new_jpeg

`esp_new_jpeg` is also distributed under the **Espressif MIT License**, again
limited to use on **Espressif products**. It is pulled in by the image and
animation components used by the display stack. The full text, with the 2024
Espressif copyright, is in
[`licenses/Espressif-MIT-esp_new_jpeg.txt`](licenses/Espressif-MIT-esp_new_jpeg.txt).

## Xiaozhi / 78 components

| Component | Version | License |
| --- | --- | --- |
| 78/esp-ml307 | 3.3.7 | Apache-2.0 |
| 78/esp-wifi-connect | 2.6.2 | MIT (declared in the component metadata; no separate copyright line is shipped) |
| 78/esp-opus | 1.0.5 | Packaging/CMake changes MIT; bundled Opus sources BSD-3-Clause (Xiph.Org, Skype, Octasic, CSIRO, Mozilla, Amazon, and others) — see [`licenses/BSD-3-Clause-Opus.txt`](licenses/BSD-3-Clause-Opus.txt) |
| 78/esp-opus-encoder | 2.4.1 | MIT wrapper; the SILK resampler headers are Copyright Skype Limited under BSD-3-Clause — see [`licenses/BSD-3-Clause-Silk.txt`](licenses/BSD-3-Clause-Silk.txt) |
| 78/xiaozhi-fonts | 1.5.5 | MIT for the component scripts (no separate copyright line is shipped); the generated font data is SIL OFL 1.1 (see below) |
| 78/esp_lcd_nv3023 | 1.0.1 | Apache-2.0 |

### MIT components

Several smaller components are MIT-licensed rather than Apache-2.0. Their
copyright notices and the shared MIT text are collected in
[`licenses/MIT-components.txt`](licenses/MIT-components.txt). LVGL and Font
Awesome keep their own full texts. Where a component ships no copyright line,
the notice file says so and relies on the MIT text declared in that
component's metadata.

### Opus patent notice

The Opus codec is royalty-free for implementers under the Xiph.Org Foundation's
patent policy. The BSD license text in
[`licenses/BSD-3-Clause-Opus.txt`](licenses/BSD-3-Clause-Opus.txt) includes the
required copyright and patent notices. Do not remove them.

## UI, display, and animation libraries

| Component | Version | License |
| --- | --- | --- |
| LVGL | 9.3.0 | MIT — [`licenses/LVGL.txt`](licenses/LVGL.txt) |
| tny-robotics/sh1106-esp-idf | 1.0.2 | MIT |
| txp666/otto-emoji-gif-component | 1.0.2 | MIT |
| waveshare/esp_lcd_sh8601 | 1.0.2 | Apache-2.0 |
| waveshare/esp_lcd_touch_cst9217 | 1.0.4 | Apache-2.0 |
| gifdec (if enabled in a custom build) | — | Public domain |

## Fonts and icons

The prebuilt firmware embeds 14 px and 30 px monochrome bitmap fonts generated
by `78/xiaozhi-fonts`. The fonts are converted to LVGL bitmap format and
subset; those conversions are modifications, not the original font files.

| Asset | License | Notice |
| --- | --- | --- |
| Noto Sans, Noto Emoji, Noto Sans Thai, Noto Sans Arabic, Noto Sans CJK (SC/TC/JP/KR) | **SIL OFL 1.1** | Copyright The Noto Project Authors, Google LLC, and Adobe. Full notices and license: [`licenses/OFL-1.1.txt`](licenses/OFL-1.1.txt) |
| Font Awesome Free (status and emotion icons) | Icons: **CC BY 4.0**; fonts: **SIL OFL 1.1**; code: MIT | Copyright Fonticons, Inc. — [`licenses/FontAwesome-Free.txt`](licenses/FontAwesome-Free.txt) and [`licenses/CC-BY-4.0.txt`](licenses/CC-BY-4.0.txt) |

The earlier upstream default for this board used a PuHuiTi-derived font. This
fork does **not** ship that font in its prebuilt images or release ZIPs. The
font selection is set in `main/CMakeLists.txt` for the
`BREAD_COMPACT_ESP32` board.

The SIL OFL permits embedding and redistribution in software, including
commercial products, provided the copyright and license notices are retained
and the fonts are not sold by themselves. “Noto” and “Source” are reserved
font names; the merged LVGL bitmap is not presented under those names.

Font Awesome attribution: “Font Awesome Free by Fonticons, Inc.,
<https://fontawesome.com>, licensed under CC BY 4.0 for icons and SIL OFL 1.1
for the font files. The icon glyphs in this firmware are converted to LVGL
bitmap format and subset.”

## Trademarks

“Xiaozhi”, “小智”, and the Xiaozhi logo belong to their respective owners. The
MIT license grants copyright permissions only; it does not grant trademark
rights. This fork uses the neutral name **AI Assistance**, the hotspot prefix
`ai-assistance`, and does not use the official logo as its project identity.
Do not imply that this build is official or endorsed.

## Cloud service

The default OTA endpoint is the official Xiaozhi service
(`https://api.tenclass.net/xiaozhi/ota/`). Use of that service is governed by
its own terms, separate from this repository's license. Audio captured by the
device is streamed to the configured chat server for recognition. The service
may restrict or refuse unofficial clients, and it can change without notice. No
API keys, account credentials, or activation codes are included in this
repository. The browser installer and README state that this is an unofficial
build; if you distribute a binary that points at the official service, make
that clear to your users.

## This fork's changes

The OLED face renderer, 128x64 layout changes, English UI adjustments, OLED
init retry, wake-word integration, build and release packaging, and
documentation are:

Copyright (c) 2026 AAAYUSH555 — released under the MIT License, the same terms
as [`LICENSE`](LICENSE).

## License texts in this repository

| File | Covers |
| --- | --- |
| [`LICENSE`](LICENSE) | MIT — upstream xiaozhi-esp32 and this fork |
| [`licenses/Apache-2.0.txt`](licenses/Apache-2.0.txt) | ESP-IDF and Apache-2.0 components |
| [`licenses/ESP-SR.txt`](licenses/ESP-SR.txt) | ESP-SR and the wake-word model |
| [`licenses/Espressif-MIT-esp_new_jpeg.txt`](licenses/Espressif-MIT-esp_new_jpeg.txt) | esp_new_jpeg |
| [`licenses/BSD-3-Clause-Opus.txt`](licenses/BSD-3-Clause-Opus.txt) | Opus |
| [`licenses/BSD-3-Clause-Silk.txt`](licenses/BSD-3-Clause-Silk.txt) | SILK resampler headers in esp-opus-encoder |
| [`licenses/LVGL.txt`](licenses/LVGL.txt) | LVGL |
| [`licenses/MIT-components.txt`](licenses/MIT-components.txt) | MIT-licensed managed components |
| [`licenses/OFL-1.1.txt`](licenses/OFL-1.1.txt) | Noto fonts |
| [`licenses/FontAwesome-Free.txt`](licenses/FontAwesome-Free.txt) | Font Awesome Free |
| [`licenses/CC-BY-4.0.txt`](licenses/CC-BY-4.0.txt) | Font Awesome icons (CC BY 4.0) |
| [`licenses/FreeType.txt`](licenses/FreeType.txt) | FreeType, if enabled |
| [`licenses/DejaVu.txt`](licenses/DejaVu.txt) | DejaVu, if a custom board uses it |

## Reporting a licensing problem

If you believe something in this repository is missing an attribution or is
included under the wrong license, open an issue with the file path and the
license you believe applies.
