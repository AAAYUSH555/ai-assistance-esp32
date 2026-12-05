# AI Assistance 2.1.0

Experimental hands-free wake word for the ESP32 DevKit V1.

## Highlights

- Say **"Hi ESP"** to start a conversation. The free WakeNet9s model runs on
  the classic ESP32 without PSRAM.
- The 125 KB model lives in the otherwise unused 1.5 MB `assets` partition.
  The app partition is unchanged at 8% free.
- If wake-word initialization fails, the firmware logs the reason and falls
  back to button-to-talk. It does not boot-loop.
- Button-to-talk, the animated OLED face, the English portal, and the 128x32
  build target are unchanged.

## Install

Use the browser installer:
<https://aaayush555.github.io/ai-assistance-esp32/flasher/>

Or flash the merged image at `0x0`:

```bash
esptool.py --chip esp32 --port COM4 --baud 921600 \
  write_flash --flash_mode dio --flash_freq 40m --flash_size 4MB \
  0x0 ai-assistance-128x64.bin
```

A full `0x0` flash erases NVS, saved Wi-Fi networks, and activation state.

## Verified build

| Item | Value |
| --- | --- |
| App image | `0x23b920` bytes (`0x346e0`, 8% free in the `0x270000` partition) |
| Assets image | 126,102 bytes, one model `wn9s_hiesp` |
| Merged image | 2,747,542 bytes |
| SHA-256 | `32C2EE89AF063743EEF72F4298AF00725B456FC68C4126819516933E45472FF2` |

Both the 128x64 and 128x32 variants were built locally with the wake-word
model; each leaves 8% of the app partition free. The release workflow also
builds ZIPs for both variants. Their checksums are in the `SHA256SUMS.txt`
attached to the GitHub release; they can differ from the local verification
build because CI rebuilds them.

## Experimental status

Espressif documents WakeNet9s for the ESP32-C3/C5/C6, not the classic ESP32.
This build proves the model is packed, linked, and dispatched to the WakeNet9s
interface, but it cannot prove runtime detection without hardware. The first
boot should be treated as a test. See `docs/WAKE_WORD.md` for the test plan and
known limitations.

There is no free English "Hi Xiaozhi" model. The free model is "Hi ESP";
custom phrases require Espressif's paid service. The GPIO19 button still sends
`Hi Xiaozhi` to the server.

## License

MIT for this fork; third-party notices and full license texts are in the
repository. ESP-SR and the speech model have their own terms.
