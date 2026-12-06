# Changelog

All notable changes to this fork are recorded here. Dates are ISO 8601.

## [2.1.0] - 2026-12-05

### Added

- Experimental hands-free **"Hi ESP"** wake word on the classic ESP32 using
  Espressif WakeNet9s (`wn9s_hiesp`). The 125 KB model is packed into the
  previously unused 1.5 MB `assets` partition; the model does not consume
  application flash.
- Null checks and clear serial logging around wake-word interface creation. If
  initialization fails, the firmware stays in button-to-talk mode instead of
  rebooting.
- `docs/WAKE_WORD.md` with the static verification record, hardware test plan,
  and phrase limitations.
- `docs/RELEASE_NOTES_v2.1.0.md` for the GitHub release body.

### Changed

- `main/boards/bread-compact-esp32/config.json` selects
  `CONFIG_USE_ESP_WAKE_WORD=y` and `CONFIG_SR_WN_WN9S_HIESP=y`; the Chinese
  `wn9_nihaoxiaozhi_tts` model is no longer packed.
- `main/Kconfig.projbuild` allows `USE_ESP_WAKE_WORD` on `IDF_TARGET_ESP32`
  without SPIRAM.
- Audio input task stack is 6144 bytes when wake word is enabled; the main task
  stack is 6144 bytes.
- The bread-compact OLED build uses the OFL-licensed Noto bitmap font instead
  of the legacy PuHuiTi-derived default. This reclaims application flash and
  removes a font-redistribution ambiguity.
- Release ZIPs now include `INSTALL.txt`, `LICENSE`, `THIRD_PARTY_NOTICES.md`,
  `RELEASE_NOTES.md`, and the full `licenses/` directory. The Pages workflow
  serves the same files beside the browser installer.
- Issue templates, release-script messages, and the upstream README banners
  are in English and describe this fork rather than the original project.
- Third-party notices now separate esp_new_jpeg's restricted Espressif MIT
  terms from generic MIT and list the SILK resampler's BSD-3-Clause headers.
- `scripts/release.py` always rebuilds a ZIP instead of silently skipping an
  existing one, and package-only mode uses `BOARD_NAME` so a 128x32 build
  cannot overwrite the 128x64 ZIP.
- Version bumped to 2.1.0; browser-installer manifest and prebuilt image
  updated.

### Fixed

- `EspWakeWord` now only deinitializes a model list it loaded itself, avoiding
  a double-free if assets are re-applied at runtime.
- `OledFace` unregisters its device-state callback when destroyed; the callback
  uses shared signal state, so an in-flight event cannot touch a freed face.

### Verified

- ESP-IDF 5.5.6 build; assets image 126,102 bytes with one model; 128x64 app
  `0x201350` bytes with `0x6ecb0` (18%) free in the `0x270000` partition;
  merged image 2,747,542 bytes.
- 128x32 app `0x201380` bytes with `0x6ec80` (18%) free in the same
  partition; merged image 2,747,542 bytes.
- Prebuilt image SHA-256:
  `73D9D5CC9101AE03E6A57B1B94B415559DE72C6DFD8CE7BE51F29419F71B5839`.
- Static checks: model dispatch, 17-entry WakeNet9s interface table, and the
  `srmodel_load` -> `model_init` data path.

### Known limitations

- WakeNet9s on the classic ESP32 is undocumented by Espressif and has not been
  hardware-validated. Detection rate, false triggers, free-heap margin, and CPU
  load still need a device test.
- No AEC/barge-in.

## [2.0.3] - 2026-11-23

### Added

- English UI and captive portal (`en-US`), with the `ai-assistance-XXXX`
  hotspot.
- Animated 32x48 OLED face with twelve expressions.
- Browser installer and a prebuilt 128x64 image.
- 128x32 variant build target.

### Fixed

- SSD1306 cold-boot blank screen (three initialization attempts).
- `sys_evt` stack overflow while joining Wi-Fi (2304 -> 4096 bytes).
