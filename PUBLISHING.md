# Publishing checklist

This file is for the maintainer. It is not part of the firmware build.

## 1. What is in the repository

Tracked on purpose:

- Source, board files, locales, docs, and the two CI workflows.
- `licenses/` — full text of every third-party license referenced by the project.
- `docs/flasher/ai-assistance-128x64.bin` — the prebuilt 4 MB image used by the browser installer. It is the only binary in the repository.
- `dependencies.lock` — pins every managed component to an exact version so a fresh clone builds the same firmware.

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
gh repo create ai-assistance-esp32 --public --source . --remote origin --push
```

Without `gh`, create an empty repository in the browser (no README, no license), then:

```bash
git remote add origin https://github.com/<your-user>/ai-assistance-esp32.git
git branch -M main
git push -u origin main
```

The repository name is not part of the license. Rename it if you prefer; update the clone URL in `README.md` if you do.

## 4. Enable GitHub Pages

1. Repository → **Settings → Pages**.
2. Set **Source** to **GitHub Actions**.
3. Run the **Deploy browser installer** workflow (or push a change under `docs/`).
4. The installer is published at `https://<your-user>.github.io/<repo>/flasher/`.

The installer page loads `esp-web-tools` from unpkg. That is a runtime dependency of the web page, not of the firmware, and it needs network access when flashing.

## 5. Build and release firmware

The **Build firmware** workflow builds both variants with ESP-IDF 5.5 inside the official container and uploads the ZIPs as artifacts. Pushing a tag also attaches them to a GitHub release:

```bash
git tag v2.0.3
git push origin v2.0.3
```

To rebuild the installer image locally after a firmware change:

```bash
python scripts/release.py bread-compact-esp32
cp build/merged-binary.bin docs/flasher/ai-assistance-128x64.bin
git add docs/flasher/ai-assistance-128x64.bin
```

Keep the binary in sync with the source. If you change the firmware but not the installer image, users will flash an older build.

## 6. Licensing review before publishing

- [x] Root `LICENSE` is the upstream MIT license and is kept unchanged.
- [x] `THIRD_PARTY_NOTICES.md` lists every managed component, font, icon set, and model used by the build.
- [x] `licenses/` contains the full Apache-2.0, BSD-3-Clause, OFL-1.1, ESP-SR, FreeType, DejaVu, LVGL, and Font Awesome texts.
- [x] ESP-SR's “Espressif products only” restriction is called out.
- [x] Font Awesome CC BY 4.0 / OFL attribution is retained.
- [x] No official logo, no “official build” claim, neutral `ai-assistance` name.
- [x] No API keys, activation codes, or account credentials in the tree.
- [x] The prebuilt binary does not point at a private server.

### Before distributing a binary you built yourself

1. Decide whether you want the WakeNet model in the image. If not, set `# CONFIG_SR_WN_WN9_NIHAOXIAOZHI_TTS is not set` in `sdkconfig.defaults.esp32` and rebuild.
2. Keep `THIRD_PARTY_NOTICES.md` and `licenses/` next to the binary download.
3. State which OTA/server endpoint the binary uses.
4. If you enable FreeType, confirm you are relying on the FTL option, not GPLv2.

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
