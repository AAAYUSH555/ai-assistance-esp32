# AI Assistance 2.1.0

Experimental hands-free wake word for the ESP32 DevKit V1.

## Highlights

- Say **"Hi ESP"** to start a conversation. This build packs the free
  WakeNet9s model for the classic ESP32, which has no PSRAM.
- The 125 KB model lives in the otherwise unused 1.5 MB `assets` partition.
  The model does not consume application flash.
- If wake-word initialization fails, the firmware logs the reason and falls
  back to button-to-talk. It does not boot-loop.
- The UI now uses the OFL-licensed Noto bitmap font instead of the legacy
  PuHuiTi-derived default, which frees application flash and simplifies
  redistribution.
- Button-to-talk, the animated OLED face, and the English portal still work;
  the 128x32 build gets the same wake-word support.

## Install

Use the browser installer:
<https://aaayush555.github.io/ai-assistance-esp32/flasher/>

Or flash the merged image at `0x0`:

```bash
esptool.py --chip esp32 --port COM4 --baud 921600 \
  write_flash --flash_mode dio --flash_freq 40m --flash_size 4MB \
  0x0 ai-assistance-128x64.bin
```

A full `0x0` flash erases NVS, saved Wi-Fi networks, and activation state. The
128x32 ZIP uses the same command with `ai-assistance-128x32.bin`. Each ZIP
contains an `INSTALL.txt` with the exact filename and command.

## Verified build

| Item | Value |
| --- | --- |
| App image | `0x201350` bytes (`0x6ecb0`, 18% free in the `0x270000` partition) |
| Assets image | 126,102 bytes, one model `wn9s_hiesp` |
| Merged image | 2,747,542 bytes |
| SHA-256 | `73D9D5CC9101AE03E6A57B1B94B415559DE72C6DFD8CE7BE51F29419F71B5839` |

Both the 128x64 and 128x32 variants were built locally with the wake-word
model. The release workflow also builds ZIPs for both variants. Their checksums
are in the `SHA256SUMS.txt` attached to the GitHub release; they can differ
from the local verification build because CI rebuilds them.

Each release ZIP contains `INSTALL.txt`, the merged image
(`ai-assistance-128x64.bin` or `ai-assistance-128x32.bin`), the README, the
release notes, the MIT license, the third-party notices, and the complete
`licenses/` directory. The browser installer serves the same license files
beside the download.

## Experimental status

Espressif documents WakeNet9s for the ESP32-C3/C5/C6, not the classic ESP32.
This build proves the model is packed and linked, and that the firmware calls
the WakeNet9s interface during initialization. It cannot prove runtime
detection without hardware. The first boot should be treated as a test. See
`docs/WAKE_WORD.md` for the test plan and known limitations.

There is no free English "Hi Xiaozhi" model. The free model is "Hi ESP";
custom phrases require Espressif's paid service. The GPIO19 button still sends
`Hi Xiaozhi` to the server.

## License

MIT for this fork; third-party notices and full license texts are in the
repository. ESP-SR, the speech model, and esp_new_jpeg use the Espressif MIT
license, which is limited to Espressif products. The SILK resampler headers
in the Opus encoder are BSD-3-Clause.
