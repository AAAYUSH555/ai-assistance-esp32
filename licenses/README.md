# License texts

These are the full license texts for the third-party components, fonts, and
models referenced by this repository. They are copied into every release ZIP
and served beside the browser installer.

| File | Applies to |
| --- | --- |
| `Apache-2.0.txt` | ESP-IDF, `dl_fft`, and the Apache-2.0 managed components |
| `BSD-3-Clause-Opus.txt` | Opus codec (`78/esp-opus`) |
| `BSD-3-Clause-Silk.txt` | SILK resampler headers in `78/esp-opus-encoder` |
| `CC-BY-4.0.txt` | Font Awesome Free icons |
| `DejaVu.txt` | DejaVu fonts, if a custom board enables them |
| `ESP-SR.txt` | ESP-SR and the `wn9s_hiesp` wake-word model |
| `Espressif-MIT-esp_new_jpeg.txt` | esp_new_jpeg |
| `FontAwesome-Free.txt` | Font Awesome Free fonts, icons, and code |
| `FreeType.txt` | FreeType, if a custom board enables it (FTL option) |
| `LVGL.txt` | LVGL |
| `MIT-components.txt` | MIT-licensed managed components |
| `OFL-1.1.txt` | Noto fonts embedded in the UI |

The MIT license for the upstream project and this fork is the repository-root
[`LICENSE`](../LICENSE), not a file in this directory. The ESP-SR and
esp_new_jpeg texts are Espressif MIT, not the generic MIT license: their
permission is limited to use on Espressif products.

`THIRD_PARTY_NOTICES.md` explains which components and licenses apply to the
prebuilt image. If you add a component, add its license here and update the
notices before publishing a binary.
