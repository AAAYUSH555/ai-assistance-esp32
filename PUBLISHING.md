# Publishing checklist

This file is for the maintainer. It is not part of the firmware build.

## 1. What is in the repository

Tracked on purpose:

- Source, board files, locales, docs, and the two CI workflows.
- `licenses/` — full text of every third-party license referenced by the project, including the Noto SIL OFL and Font Awesome CC BY 4.0 texts.
- `docs/flasher/ai-assistance-128x64.bin` — the prebuilt 4 MB image used by the browser installer. It is the only binary in the repository.
- `dependencies.lock` — pins every managed component to an exact version so a fresh clone builds the same firmware.

Release ZIPs contain `INSTALL.txt`, the merged image named
`ai-assistance-128x64.bin` or `ai-assistance-128x32.bin`, `README.md`,
`RELEASE_NOTES.md`, `LICENSE`, `THIRD_PARTY_NOTICES.md`, and the complete
`licenses/` directory.
The Pages workflow copies `LICENSE`, `THIRD_PARTY_NOTICES.md`, and `licenses/`
to the site root so the installer's license links work beside the download.

Ignored on purpose (see `.gitignore`):

- `sdkconfig`, `sdkconfig.old` — machine-specific. Board and language selection is reproduced from `main/boards/bread-compact-esp32/config.json` and `sdkconfig.defaults.esp32`.
- `build/`, `managed_components/`, `releases/`, `*.bin` outside `docs/flasher/`.
- `main/assets/lang_config.h` — generated from `main/assets/locales/en-US/language.json` at build time.
- Logs, captures, IDE files.

## 2. Pre-flight checks

Run these before the first push:

```bash
git status --short
git check-ignore -v sdkconfig build managed_components releases main/assets/lang_config.h
git ls-files | grep -E '\.(bin|zip|log)$'
```

Expected result:

- `git ls-files` shows exactly one `.bin`: `docs/flasher/ai-assistance-128x64.bin`.
- No `sdkconfig`, `build/`, `managed_components/`, or `releases/` in `git status`.
- No file containing your Wi-Fi SSID, password, MAC address, activation code, or API key.

A quick secret scan:

```bash
grep -rniE 'password|passwd|api[_-]?key|secret|token|ssid' \
  --include='*.cc' --include='*.h' --include='*.json' --include='*.md' \
  --include='*.yml' --include='*.py' .
```

Expect only documentation placeholders and locale strings such as `ACTIVATION`.

## 3. Create the GitHub repository

With GitHub CLI:

```bash
git init
git add .
git commit -m "English Xiaozhi build for ESP32 with animated OLED face"
gh repo create AAAYUSH555/ai-assistance-esp32 --public --source . --remote origin --push
```

Without `gh`, create an empty repository in the browser (no README, no license), then:

```bash
git remote add origin https://github.com/AAAYUSH555/ai-assistance-esp32.git
git branch -M main
git push -u origin main
```

The repository name is not part of the license. Rename it if you prefer; update the clone URL in `README.md` if you do.

## 4. Enable GitHub Pages

1. Repository → **Settings → Pages**.
2. Set **Source** to **GitHub Actions**.
3. Run the **Deploy browser installer** workflow (or push a change under `docs/`).
4. The installer is published at `https://aaayush555.github.io/ai-assistance-esp32/flasher/`.

The installer page loads `esp-web-tools` from unpkg. That is a runtime dependency of the web page, not of the firmware, and it needs network access when flashing.

## 5. Build and release firmware

The **Build firmware** workflow builds both variants with ESP-IDF 5.5 inside the official container and uploads the ZIPs as artifacts. Pushing a tag also attaches them to a GitHub release:

```bash
git tag v2.1.0
git push origin v2.1.0
```

`scripts/release.py` now rebuilds its target ZIPs on every run instead of
silently skipping an existing file. To rebuild the installer image locally
after a firmware change, build **only** the 128x64 variant. Building both
variants leaves the 128x32 merged binary in `build/`, which would be the wrong
image for the installer:

```bash
python scripts/release.py bread-compact-esp32 --name bread-compact-esp32
cp build/merged-binary.bin docs/flasher/ai-assistance-128x64.bin
git add docs/flasher/ai-assistance-128x64.bin
```

After flashing, confirm the wake-word model was packed and the app still fits:

```bash
python -c "from pathlib import Path; print(Path('build/generated_assets.bin').stat().st_size)"
idf.py size
```

The assets image should be roughly 130 KB (it was 0 bytes in the button-only build). The app partition should still report a healthy free margin; the exact figure is recorded below.

The 2.1.0 build in this repository produced:

| Artifact | Size | SHA-256 |
| --- | --- | --- |
| `docs/flasher/ai-assistance-128x64.bin` | 2,747,542 B | `73D9D5CC9101AE03E6A57B1B94B415559DE72C6DFD8CE7BE51F29419F71B5839` |
| `releases/v2.1.0_bread-compact-esp32.zip` | 1,527,151 B | `7849888D106ADEF2CDE8B5D735A281B501EE91F133EBB72A08C305A2BB63D0D2` |
| `releases/v2.1.0_bread-compact-esp32-128x32.zip` | 1,527,151 B | `A0844F930B055DBA6C495295CCEB81A1BCBA6C2B2D17BE79D83CFF227EC333BE` |

The 128x64 app is `0x201350` bytes in the `0x270000` factory partition
(`0x6ecb0`, 18% free). The 128x32 app is `0x201380` bytes (`0x6ec80`, 18%
free). The assets image is 126,102 bytes and contains one model, `wn9s_hiesp`.

The ZIP hash above is from the local verification build. The CI workflow rebuilds both ZIPs in the ESP-IDF container and publishes its own `SHA256SUMS.txt`; those hashes can differ. ZIP hashes also change whenever the archives are repackaged because ZIP entries carry timestamps; the merged-image hash is the stable reference for the checked-in installer. The flasher image is committed to the repository, so its hash is fixed for this release; rebuild it from the 128x64 variant if you change the firmware.

Keep the binary in sync with the source. If you change the firmware but not the installer image, users will flash an older build.

## 6. Licensing review before publishing

- [x] Root `LICENSE` keeps the upstream MIT notices and adds the fork's copyright line.
- [x] `THIRD_PARTY_NOTICES.md` describes the actual 2.1.0 build: `wn9s_hiesp`, the enabled wake word, the Noto font, `dl_fft`'s Apache-2.0 headers, and the prebuilt image.
- [x] `licenses/` contains the full Apache-2.0, BSD-3-Clause (Opus and SILK), OFL-1.1, CC-BY-4.0, ESP-SR, esp_new_jpeg, FreeType, DejaVu, LVGL, and Font Awesome texts.
- [x] The “Espressif products only” restriction is called out for both ESP-SR and esp_new_jpeg.
- [x] Font Awesome CC BY 4.0 / OFL attribution is retained.
- [x] Release ZIPs and the Pages site ship `LICENSE`, `THIRD_PARTY_NOTICES.md`, and `licenses/`.
- [x] No official logo used as project identity, no “official build” claim, neutral `ai-assistance` name.
- [x] No API keys, activation codes, or account credentials in the tree.
- [x] The prebuilt binary does not point at a private server.

### Before distributing a binary you built yourself

1. The default image includes the `wn9s_hiesp` WakeNet9s model for the experimental "Hi ESP" wake word. If you do not want it, set `CONFIG_USE_ESP_WAKE_WORD=n` and remove `CONFIG_SR_WN_WN9S_HIESP=y` from `main/boards/bread-compact-esp32/config.json`, then rebuild. A button-only image does not need the model.
2. State clearly that WakeNet9s on the classic ESP32 is experimental: Espressif documents it for the C3/C5/C6, and this port has not been hardware-validated. The firmware falls back to button-to-talk if initialization fails.
3. Keep `THIRD_PARTY_NOTICES.md` and `licenses/` next to the binary download.
4. State which OTA/server endpoint the binary uses.
5. If you enable FreeType, confirm you are relying on the FTL option, not GPLv2.

This checklist is practical guidance, not legal advice. For commercial distribution, have a lawyer review the ESP-SR, font, and model terms.

## 7. Things that must never be committed

- `sdkconfig` (contains your local board settings and the OTA URL you used).
- Serial logs, boot logs, or screenshots with SSID, BSSID, MAC, IP, UUID, or activation codes.
- `releases/*.zip` or `build/` output.
- `.env`, API keys, server tokens, or activation codes.
- A copy of `managed_components/` (large and separately licensed; the component manager fetches it).

## 8. After publishing

- Add the installer URL to the repository description and README.
- Open one issue for each item in the README roadmap so users can vote.
- Add a `SECURITY.md` if you start accepting reports about the server or activation flow.
- Re-run the secret scan whenever you add board photos or logs.
