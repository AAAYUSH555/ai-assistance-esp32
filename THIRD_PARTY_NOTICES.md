# Third-party notices

This repository is a fork of **xiaozhi-esp32** and includes code, generated fonts, and prebuilt binaries that contain third-party components. The MIT license in [`LICENSE`](LICENSE) covers the upstream project and this fork's own changes only. It does **not** replace the licenses below.

If you redistribute the source **or a compiled binary**, keep this file and the [`licenses/`](licenses/) directory with it.

## Upstream project

| Component | License | Copyright / source |
| --- | --- | --- |
| xiaozhi-esp32 | MIT | Shenzhen Xinzhi Future Technology Co., Ltd. and contributors — <https://github.com/78/xiaozhi-esp32> |

The full MIT text is in [`LICENSE`](LICENSE).

## Espressif ESP-IDF and components

ESP-IDF and most Espressif-managed components are licensed under the **Apache License 2.0**. The full text is in [`licenses/Apache-2.0.txt`](licenses/Apache-2.0.txt).

| Component | Version | License |
| --- | --- | --- |
| ESP-IDF (incl. FreeRTOS, lwIP, mbedTLS, newlib, protobuf-c, MQTT, etc.) | 5.5.6 | Apache-2.0, with their own sub-component notices |
| esp-sr | 2.x | Espressif MIT — **use restricted to Espressif chips** (see below) |
| esp-dsp | 1.x | Apache-2.0 |
| esp_new_jpeg | 1.x | Espressif MIT |
| dl_fft (esp-dl) | 1.x | MIT |
| esp_codec_dev | 1.x | Apache-2.0 |
| adc_battery_estimation, adc_mic, button, cmake_utilities, knob, led_strip | — | Apache-2.0 |
| esp_io_expander, esp_io_expander_tca9554, esp_io_expander_tca95xx_16bit | — | Apache-2.0 |
| esp_lcd_axs15231b, esp_lcd_gc9a01, esp_lcd_ili9341, esp_lcd_panel_io_additions, esp_lcd_spd2010, esp_lcd_st77916, esp_lcd_st7796 | — | Apache-2.0 |
| esp_lcd_touch, esp_lcd_touch_cst816s, esp_lcd_touch_ft5x06, esp_lcd_touch_gt1151, esp_lcd_touch_gt911 | — | Apache-2.0 |
| esp_lvgl_port, esp_mmap_assets | — | Apache-2.0 |
| esp_emote_gfx, image_player | — | Apache-2.0 |
| freetype | 2.x | FreeType License (FTL) or GPLv2 — this project uses the FTL option; see [`licenses/FreeType.txt`](licenses/FreeType.txt) |

### ESP-SR / wake-word models

`esp-sr` is distributed under the **Espressif MIT License**, whose permission is limited to use on **Espressif products**. The full text is in [`licenses/ESP-SR.txt`](licenses/ESP-SR.txt).

The file `sdkconfig.defaults.esp32` selects `CONFIG_SR_WN_WN9_NIHAOXIAOZHI_TTS=y` (the Chinese “你好小智” WakeNet model) because that is the upstream default for this board. Wake word is disabled at runtime (`CONFIG_WAKE_WORD_DISABLED=y`) and the prebuilt image is push-to-talk, but the model selection should be turned off if you do not want the model in your build:

```text
# CONFIG_SR_WN_WN9_NIHAOXIAOZHI_TTS is not set
```

The model is Copyright Espressif Systems and may only be used on Espressif chips.

## Xiaozhi / 78 components

| Component | Version | License |
| --- | --- | --- |
| 78/esp-ml307 | 3.3.7 | Apache-2.0 |
| 78/esp-wifi-connect | 2.6.2 | MIT |
| 78/esp-opus | 1.0.5 | BSD-3-Clause (Xiph.Org, Skype, Octasic, CSIRO, Mozilla, Amazon, and others) — see [`licenses/BSD-3-Clause-Opus.txt`](licenses/BSD-3-Clause-Opus.txt) |
| 78/esp-opus-encoder | 2.4.1 | MIT |
| 78/xiaozhi-fonts | 1.x | MIT (generated font data; source fonts are OFL, see below) |
| 78/esp_lcd_nv3023 | 1.0.1 | Apache-2.0 |

### Opus patent notice

The Opus codec is royalty-free for implementers under the Xiph.Org Foundation's patent policy. The BSD license text in `licenses/BSD-3-Clause-Opus.txt` includes the required copyright and patent notices. Do not remove them.

## UI, display, and animation libraries

| Component | License |
| --- | --- |
| LVGL | MIT — [`licenses/LVGL.txt`](licenses/LVGL.txt) |
| tny-robotics/sh1106-esp-idf | MIT |
| txp666/otto-emoji-gif-component | MIT |
| waveshare/esp_lcd_sh8601, esp_lcd_touch_cst9217 | Apache-2.0 |
| gifdec (if enabled in a build) | Public domain |

## Fonts and icons

The firmware embeds bitmap font data derived from the following fonts. The OFL text is in [`licenses/OFL-1.1.txt`](licenses/OFL-1.1.txt).

| Asset | License | Notice |
| --- | --- | --- |
| Font Awesome Free 5 (icons in the 128×32 UI) | Icons: **CC BY 4.0**; fonts: **SIL OFL 1.1** | Copyright Fonticons, Inc. — [`licenses/FontAwesome-Free.txt`](licenses/FontAwesome-Free.txt) |
| Montserrat | SIL OFL 1.1 | Copyright The Montserrat Project Authors |
| Source Han Sans SC | SIL OFL 1.1 | Copyright Adobe |
| DejaVu Sans | Bitstream Vera / DejaVu license | [`licenses/DejaVu.txt`](licenses/DejaVu.txt) |
| unscii | Public domain / OFL (see LVGL font directory) | — |

The SIL OFL permits embedding and redistribution in software, including commercial products, provided the copyright and license notice are retained and the fonts are not sold by themselves. “Font Awesome” and “Montserrat” are reserved font names; do not rename modified font files with those names.

## Trademarks

“Xiaozhi”, “小智”, and the Xiaozhi logo belong to their respective owners. The MIT license grants copyright permissions only; it does not grant trademark rights. This fork uses the neutral name **AI Assistance**, the hotspot prefix `ai-assistance`, and does not ship the official logo. Do not imply that this build is official or endorsed.

## Cloud service

The default OTA endpoint in `sdkconfig` is the official Xiaozhi service (`https://api.tenclass.net/xiaozhi/ota/`). Use of that service is governed by its own terms, separate from this repository's license. No API keys, account credentials, or activation codes are included in this repository. If you distribute a binary that points at the official service, make that clear to your users.

## This fork's changes

The OLED face renderer, 128×64 layout changes, English UI adjustments, OLED init retry, event-task stack change, packaging, and documentation are:

Copyright (c) 2026 AAAYUSH555 — released under the MIT License, the same terms as [`LICENSE`](LICENSE).

## Reporting a licensing problem

If you believe something in this repository is missing an attribution or is included under the wrong license, open an issue with the file path and the license you believe applies.
