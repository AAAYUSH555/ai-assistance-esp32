# AI Assistance — an English Xiaozhi firmware for ESP32

A compact, English-first build of the [Xiaozhi](https://github.com/78/xiaozhi-esp32) voice assistant for one low-cost board: an **ESP32 DevKit V1 + SSD1306 128×64 OLED + INMP441 microphone + MAX98357A amplifier**.

This is an unofficial fork. It is **not** affiliated with the upstream project, Espressif, or the Xiaozhi cloud service.

![Animated OLED face](docs/images/face-demo.gif)

## What this fork adds

- **English UI and English captive portal** by default (`en-US`), including the setup hotspot name `ai-assistance-XXXX`.
- **Animated 32×48 face** in the left column of the 128×64 OLED, with chat text still visible on the right.
  Twelve expressions: neutral, happy, laughing, wink, heart, cool, dizzy, sad, angry, surprised, thinking, sleepy.
  The face reacts to `Display::SetEmotion()` and to idle / listening / speaking state.
- **Hands-free "Hi ESP" wake word (experimental)**: Espressif's WakeNet9s engine on the plain ESP32, with no PSRAM. The 125 KB `wn9s_hiesp` model lives in the otherwise unused 1.5 MB assets partition. If the engine fails to initialize, the firmware falls back to button-to-talk automatically.
- **OLED cold-boot fix**: the SSD1306 is initialized up to three times with a short delay, so a display that is slow to power up no longer leaves a blank screen.
- **Wi-Fi stability fix**: the `sys_evt` task stack is raised from 2304 to 4096 bytes. The stock ESP32 build overflowed it while joining a network.
- **OFL-licensed UI font**: the build uses Noto (SIL OFL 1.1) instead of the legacy PuHuiTi-derived default. That removes a font-redistribution ambiguity and leaves more application flash free.
- **No-toolchain flashing** through a browser installer in [`docs/flasher`](docs/flasher/).
- A 128×32 variant that keeps the original icon-based UI, for people who prefer the classic layout.

## Hardware

| Part | Connection |
| --- | --- |
| SSD1306 128×64 OLED (I²C, address `0x3C`) | SDA → GPIO4, SCL → GPIO15, VCC → 3.3 V |
| INMP441 microphone (I²S) | SCK → GPIO26, WS → GPIO25, SD → GPIO32, L/R → GND |
| MAX98357A amplifier (I²S) | BCLK → GPIO14, LRC → GPIO27, DIN → GPIO33, VIN → 5 V |
| BOOT button | GPIO0 (built in) |
| Touch / push-to-talk button | GPIO5 to GND |
| Optional "wake word" button | GPIO19 to GND |
| Status LED | GPIO2 (built in) |
| Demo lamp output (MCP tool) | GPIO18 |

The board has **4 MB flash and no PSRAM**. That matters for the limitations below.

## Flash without a toolchain

1. Use **Chrome or Edge** on desktop.
2. Open the web installer: `https://aaayush555.github.io/ai-assistance-esp32/flasher/`
   (for a local preview, stage `docs/` with `LICENSE`, `THIRD_PARTY_NOTICES.md`,
   and `licenses/` beside it as the Pages workflow does).
3. Connect the board with a USB data cable. Hold **BOOT** while plugging it in if the board is not detected.
4. Click **Install** and wait for the write to finish.

The complete merged image is written at offset `0x0`. **This erases NVS, saved Wi-Fi networks, and any activation state.**

Manual flash with `esptool`:

```bash
esptool.py --chip esp32 --port COM4 --baud 921600 \
  write_flash --flash_mode dio --flash_freq 40m --flash_size 4MB \
  0x0 ai-assistance-128x64.bin
```

The prebuilt image is in [`docs/flasher/ai-assistance-128x64.bin`](docs/flasher/ai-assistance-128x64.bin).

## First boot

1. The OLED shows the AP name. Join the open hotspot **`ai-assistance-XXXX`** from a phone or laptop.
2. Open **`http://192.168.4.1`**. The portal is in English.
3. Pick your 2.4 GHz Wi-Fi network, enter the password, and save.
4. The device reboots and connects. With the official server it shows an **activation code**; enter it on the Xiaozhi site shown by the server. To use another compatible server, set its OTA URL under **Advanced settings** in the same portal.

The portal also lets you list, delete, and set a default saved network, and change the OTA URL, TX power, BSSID remembering, and sleep mode.

## Controls

| Action | Result |
| --- | --- |
| Click **BOOT** | Start / stop a conversation |
| Double-click **BOOT** | Switch between Wi-Fi and 4G (4G requires an ML307 module) |
| Hold the GPIO5 button | Push-to-talk |
| Say **"Hi ESP"** | Start a conversation hands-free (experimental; see below) |
| Click the GPIO19 button | Sends the wake phrase `Hi Xiaozhi` to the server |

## Wake word (experimental)

- **Phrase:** "Hi ESP" — the free WakeNet9s model. There is no free English "Hi Xiaozhi" model (the `wn9s_nihaoxiaozhi` model is the Chinese phrase); custom English phrases require Espressif's paid wake-word service. The GPIO19 button still sends `Hi Xiaozhi` to the server.
- **Model:** `wn9s_hiesp`, 125 KB, packed into the `assets` partition. The model does not consume application flash.
- **Why experimental:** Espressif documents WakeNet9s for the ESP32-C3/C5/C6, not the classic ESP32. The engine is present in the ESP32 library and the firmware already links it, but runtime behavior on this chip has not been hardware-validated in this repository.
- **Fallback:** if `EspWakeWord::Initialize()` fails, the serial log shows the reason and the device continues in button-to-talk mode. It cannot boot-loop because of a missing model.
- **Disable:** set `CONFIG_USE_ESP_WAKE_WORD=n` (or choose "Disabled" under *Wake Word Implementation Type*) and rebuild.

AEC/barge-in is still unavailable. Interrupting the assistant while it speaks needs the full AFE path on an ESP32-S3/P4 with PSRAM.

## Build from source

Requirements: **ESP-IDF 5.5.x** (tested with 5.5.6).

```bash
git clone https://github.com/AAAYUSH555/ai-assistance-esp32.git
cd ai-assistance-esp32
. $IDF_PATH/export.sh          # Windows PowerShell: . $env:IDF_PATH\export.ps1

python scripts/release.py bread-compact-esp32
```

That builds both the 128×64 and 128×32 variants and writes ZIP files to `releases/`. To build one variant interactively:

```bash
idf.py set-target esp32
idf.py menuconfig      # Board Type -> Bread Compact ESP32; Language -> English
idf.py build
idf.py -p COM4 flash monitor
```

Useful defaults live in `sdkconfig.defaults.esp32` and `main/boards/bread-compact-esp32/config.json`.

The board config enables the experimental wake word by default. For a button-only build, set `CONFIG_USE_ESP_WAKE_WORD=n` and remove `CONFIG_SR_WN_WN9S_HIESP=y` from `main/boards/bread-compact-esp32/config.json` before running `release.py`.

## Project layout

```text
main/display/oled_face.*          new face renderer
main/display/oled_display.cc      128x64 layout and emotion routing
main/audio/wake_words/esp_wake_word.cc  WakeNet9s wake word path
main/boards/bread-compact-esp32/  board pins, buttons, OLED init retry
main/assets/locales/en-US/        English portal and UI strings
main/assets/lang_config.h         generated at build time (not committed)
docs/flasher/                     browser installer
docs/images/                      face previews
licenses/                         third-party license texts
```

## Limitations

- **Wake word is experimental; AEC/barge-in is unavailable.** WakeNet9s can run without PSRAM, but Espressif only documents it for the C3/C5/C6, and this ESP32 port has not been hardware-validated. You still cannot interrupt the assistant while it is speaking.
- **No camera, SD card, or Lottie/PNG animation.** The 32×48 face is drawn in code; it is not a GIF player.
- **4 MB flash.** The app partition has about 18% free (453,808 bytes in the 128×64 build); the 125 KB wake-word model uses the separate 1.5 MB assets partition. Large features still do not fit.
- **ESP32 only in this fork.** The upstream project supports C3, C6, S3, and P4 boards.
- **Server compatibility is not guaranteed.** The default OTA endpoint is the official Xiaozhi service and its terms apply. Self-hosted servers may implement a different protocol version. Captured audio is streamed to whichever chat server you configure; review that service's privacy policy before use.

## Troubleshooting

| Symptom | Check |
| --- | --- |
| OLED stays blank | Address must be `0x3C`; SDA/SCL are GPIO4/GPIO15; the firmware retries init three times, so a slow display should recover |
| `A stack overflow in task sys_evt` | Fixed here with a 4096-byte event task stack; keep `CONFIG_ESP_SYSTEM_EVENT_TASK_STACK_SIZE=4096` if you build your own |
| Cannot join Wi-Fi | The ESP32 is 2.4 GHz only; 5 GHz networks are invisible |
| Portal does not open | Captive-portal detection varies by phone; type `http://192.168.4.1` manually |
| Board not detected by the browser | Use a data cable, install the CH340/CP210x driver, hold BOOT while connecting |
| No sound | MAX98357A needs 5 V; check BCLK/LRC/DIN and speaker wiring |
| Wake word does not trigger | Say **"Hi ESP"** clearly; check the serial log for `Wake word(wn9s_hiesp)` and the free-heap line; if initialization failed, use BOOT/GPIO5 |

## Roadmap

- QR code with the setup URL on the OLED at boot, so nobody has to guess `192.168.4.1`.
- Clear on-screen messages for Wi-Fi and server failures instead of log-only errors.
- A prebuilt 128×32 web installer.
- Hardware validation of the experimental "Hi ESP" wake word (detection rate, false triggers, free-heap margin).
- An ESP32-S3 + PSRAM build with barge-in.

Pull requests and issue reports are welcome. Please keep the English UI complete when adding strings.

## Credits and license

This project is a fork of [78/xiaozhi-esp32](https://github.com/78/xiaozhi-esp32), licensed under the MIT License. The original copyright notices are kept in [`LICENSE`](LICENSE), together with the fork's copyright line.

Third-party components, fonts, icon sets, and speech models have their own licenses. See [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md) and the [`licenses/`](licenses/) directory before redistributing source or binaries. Release ZIPs and the GitHub Pages installer include those files so a binary download stays self-contained.

Upstream documentation is kept for reference: [`README_upstream.md`](README_upstream.md) (Chinese), [`README_en.md`](README_en.md) (English), [`README_ja.md`](README_ja.md) (Japanese). Those files carry a banner and describe the original multi-board project; this fork only builds the ESP32 OLED board.

Release history: [`CHANGELOG.md`](CHANGELOG.md). The experimental wake-word verification record and hardware test plan are in [`docs/WAKE_WORD.md`](docs/WAKE_WORD.md).
