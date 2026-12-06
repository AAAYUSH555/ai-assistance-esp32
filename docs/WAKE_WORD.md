# Wake word on the classic ESP32 (experimental)

This fork enables hands-free wake word on the plain ESP32 DevKit V1 using
Espressif's **WakeNet9s** model. The model is the "Hi ESP" one (`wn9s_hiesp`).

## What is enabled

| Item | Value |
| --- | --- |
| Engine | WakeNet9s (`esp_sr_wakenet9s_quantized`) |
| Model | `wn9s_hiesp` |
| Phrase | **"Hi ESP"** |
| Model size | 125,943 B (inside a 126,102 B assets image) |
| Model location | `assets` partition (1.5 MB, previously empty) |
| App partition | 18% free in the 128x64 build (`0x6ecb0` bytes) |
| Fallback | button-to-talk if initialization fails |

The model is packed into `generated_assets.bin` by
`scripts/build_default_assets.py`; it is not part of the app binary.

## Why it is experimental

Espressif's documentation lists WakeNet9s for the **ESP32-C3, ESP32-C5, and
ESP32-C6**, not the classic ESP32. The classic ESP32 is listed for the larger
WakeNet9 model, which normally expects PSRAM.

However, the ESP32 build of `esp-sr` already contains the WakeNet9s engine:

- `managed_components/espressif__esp-sr/lib/esp32/libwakenet.a` contains
  `esp_sr_wakenet9s_quantized`.
- `esp_wn_models.c.obj` has relocation entries for both the WakeNet9 and
  WakeNet9s interfaces.
- The 2.1.0 `xiaozhi.map` links `wakenet9s_quantized.c.obj` into the app.

The only firmware gate was the app's wake-word choice in
`main/Kconfig.projbuild`:

```text
config USE_ESP_WAKE_WORD
    depends on IDF_TARGET_ESP32C3 || IDF_TARGET_ESP32C5 || IDF_TARGET_ESP32C6 || (IDF_TARGET_ESP32 && SPIRAM)
```

The `esp-sr` 2.1.5 component already exposes `SR_WN_WN9S_HIESP` without a
target restriction. This fork adds plain `IDF_TARGET_ESP32` to the app
dependency and selects `wn9s_hiesp` for the bread-compact board.

## What was verified without hardware

- The project builds with ESP-IDF 5.5.6 for `esp32`.
- `generated_assets.bin` is 126,102 bytes and contains a valid assets container
  (checksum `0xFF1C`, two files). `srmodels.bin` is 125,943 bytes and holds
  exactly one model, `wn9s_hiesp`; the Chinese `wn9_nihaoxiaozhi_tts` model is
  not packed.
- `index.json` points at `srmodels.bin`, and `Assets::Apply()` calls
  `srmodel_load()` before `AudioService::SetModelsList()`.
- The app links `EspWakeWord`, `esp_sr_wakenet9s_quantized`, and the WakeNet9s
  model runner (`wakenet9s_quantized.c.obj`).
- `esp_wn_handle_from_name()` truncates `wn9s_hiesp` at the first underscore,
  compares the result with `wn9`, then `wn9s`, and returns
  `esp_sr_wakenet9s_quantized`. The 17-entry interface table is fully
  populated (`model_init`, `model_detect_samples`, `model_destroy`, ...).
- `model_init()` calls `get_static_srmodels()`, which `srmodel_load()` fills
  with pointers into the mmap'd assets partition. The 125 KB of weights are
  not copied into RAM.
- The 128x64 app image is `0x201350` bytes in the `0x270000` factory
  partition: `0x6ecb0` (18%) free. The merged image is 2,747,542 bytes and ends
  exactly at the end of the assets partition (`0x280000 + 126,102`).
- The 128x32 variant also builds with the same assets image. Its app is
  `0x201380` bytes in the same `0x270000` factory partition: `0x6ec80` (18%)
  free. The merged image is also 2,747,542 bytes.
- The wake-word initialization path has null checks for the model interface
  and the engine instance. If either is missing, it logs an error and returns
  `false`; `AudioService::EnableWakeWordDetection()` then leaves the device in
  button-to-talk mode.
- `EspWakeWord::Stop()` only clears a flag and `Feed()`/`GetFeedSize()` guard
  against a null engine, so a failed initialization cannot crash on the next
  button press.
- The destructor only deinitializes a model list that `EspWakeWord` loaded
  itself. The list from `Assets` stays owned by `Assets`, so a runtime assets
  reload cannot double-free the shared metadata.
- The audio input task stack is raised from 4096 to 6144 bytes when wake word
  is enabled. The main task stack is raised to 6144 bytes.

## What still needs hardware

These cannot be proven by a build alone:

1. `EspWakeWord::Initialize()` must succeed in allocating the WakeNet9s
   instance from the ESP32's internal RAM.
2. The free-heap margin after Wi-Fi, TLS, LVGL, and the model metadata must be
   positive. The expected free heap is roughly 80-150 KB before wake word.
3. Detection rate and false-trigger rate for "Hi ESP".
4. CPU load while the audio input task runs continuously.

The first hardware boot should be treated as a test, not a guaranteed feature.

## Hardware test plan

Flash the merged image at `0x0`, open the serial monitor at 115200, and look
for these lines:

```text
I (....) EspWakeWord: Wake word(wn9s_hiesp), freq: 16000, chunksize: ..., free heap: ...
I (....) Application: STATE: idle
```

Then say "Hi ESP". A successful detection produces:

```text
I (....) EspWakeWord: Detected wake word: Hi ESP
I (....) Application: Wake word detected: Hi ESP
I (....) Application: STATE: listening
```

If initialization fails, the log shows one of:

```text
E (....) EspWakeWord: Wake word model 'wn9s_hiesp' is not supported by this build
E (....) EspWakeWord: Failed to create wake word instance for 'wn9s_hiesp'
```

The device should still boot and the BOOT/GPIO5 buttons should still work.

Record these numbers for the release notes:

- free heap before and after `EspWakeWord` initialization
- detection distance (1 m and 3 m)
- false triggers in a quiet room over 1 hour
- whether the audio input task reports a stack overflow

## Disable

For a button-only build, set:

```text
CONFIG_USE_ESP_WAKE_WORD=n
```

and remove `CONFIG_SR_WN_WN9S_HIESP=y` from
`main/boards/bread-compact-esp32/config.json`, then rebuild. The assets image
returns to 0 bytes and the app no longer initializes the engine.

## Phrase limitation

The free WakeNet9s model set includes `wn9s_hiesp` ("Hi ESP"),
`wn9s_hijason` ("Hi Jason"), `wn9s_hilexin`, and `wn9s_alexa` ("Alexa").
`wn9s_nihaoxiaozhi` is the Chinese phrase "你好小智", not an English
"Hi Xiaozhi". There is no free English "Hi Xiaozhi" model. Custom wake words
require Espressif's paid wake-word customization service. The GPIO19 button
still sends the text `Hi Xiaozhi` to the server, so the button behavior is
unchanged.
