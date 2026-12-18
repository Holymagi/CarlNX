# CarlNX (Project Ganton) — Session Handoff Context (v0.6.0 Cycle)

## 1. Project, Exact Workspace & Build Environment
- **Project**: **CarlNX / Project Ganton** — unofficial native Nintendo Switch (`.nro`) port of *GTA: San Andreas* PC v1.0 (`sa_modern` matching decompilation). 100% free, non-commercial, GNU GPL v3.0 (`GPL-3.0-or-later`), strictly **BYOA**.
- **Repository**: `https://github.com/Holymagi/CarlNX` (`main` at `43233fc52`, synced with `origin/main` — live `v0.5.0-beta` release & tag at commit `d98478995`; `README.md` + `README_ID.md` + `LICENSE` synced).
- **EXACT Local Working Directory (DO NOT SEARCH OTHER DRIVES/FOLDERS)**:
  - `C:\Users\Holymagi\Documents\Downloads\Compressed\sa_modern`
  - **Active Branch**: `main` (clean `v0.5.0-beta` baseline; all 4 `v0.5.0` PRs merged — cut new `v0.6.0` feature branches cleanly from `main`; never stage/commit `CONTEXT.md` inside feature PR branches).
  - **NEVER** inspect, touch, or switch to `gtasa-nx` or scan `C:\` / `Windows` for repos.
- **Target / Stack**: HorizonOS (`aarch64-none-elf`), `libnx`, **Title Takeover required** (Applet Mode unsupported); OpenGL ES 3.2 via Mesa (`libdrm_nouveau`) + RWMBR (`rq/gles2`); OpenAL Soft 1.21.1 (`ALSOFT_CONF` -> `alsoft.ini` `frequency=48000` bypassing SDL2 44.1 kHz default; `AL_SOFTX_callback_buffer` 6-arg ABI bridge) + Vorbis + `dr_mp3` User Tracks.
- **Host Build**: Windows + devkitPro (`devkitA64`) via MSYS2 Bash (`C:\devkitPro\msys2\usr\bin\bash.exe -lc "..."`), plus Python `3.15.0` + PyInstaller `6.22.3` for `tools/installer/`.
- **Build Commands**:
  ```bash
  # Configure (only when CMakeLists.txt or cache vars change; bump GTASA_NRO_VERSION for v0.6.0 PRs)
  cmake -S port/linux -B build/switch \
    -DCMAKE_TOOLCHAIN_FILE=/opt/devkitpro/cmake/devkitA64.cmake \
    -DGTASA_PORT_AUDIO=openal \
    -DGTASA_PORT_USERTRACKS=drmp3 \
    -DCARLNX_BETA_BUILD=ON \
    -DGTASA_NRO_VERSION=0.6.0

  # Incremental build (.elf + .nacp + .nro)
  cmake --build build/switch --target gta_sa_nro -j$(nproc)
  ```
- **Hard Platform Constraints**:
  - `gtasa_game` / `gtasa_platform` C++ units compile strictly as `-std=gnu++98` (NO `nullptr`, `auto`, `constexpr`, `override`, `final`, lambdas, or range-based `for`; use `NULL`).
  - **Never** `#include <switch.h>` in C++ files (`alignas(8)` fails). Isolate `libnx` calls in C11/gnu99 (`port/linux/platform/switch_boot.c`, `port/linux/platform/switch_saltynx.c`) behind `extern "C"`.
  - **HorizonOS Scheduler Caveat**: Switch does **not** time-slice equal-priority threads and `SetThreadPriority` is a no-op; avoid spin-waits or holding audio/buffer locks across blocking/OpenAL calls (`libopenal.a` `SendVoiceChanges` spins without yielding).
  - Switch `fsdev` (`sdmc:/`) `rename()` fails with `EEXIST` if destination exists — always `remove()`/`unlink()` target first (e.g. `carlnx.prev.log`).
  - Never call `consoleInit()`, `SDL_SetWindowSize()`, or `SDL_SetWindowFullscreen()` after window creation (`NWindow 0xF59` crash).
  - Never commit `.nro` binaries or local untracked files (`.vscode/`, `CONTEXT-GEMINICHATBACKUP.md`, `index.html`, `tools/installer/.dev_converter_state.json`, `tools/installer/BUILD_NOTE.txt`).

## 2. Current Baseline (`v0.5.0 BETA` — Live on GitHub Releases)
- **Verified `v0.5.0 BETA` Release Checksums (`tag: v0.5.0-beta`, commit `d98478995`, `main` at `43233fc52`)**:
  - `switch/CarlNX/gta_sa.nro` (`13,196,401` bytes / `12.59 MiB`): `8371a320c92071b831a77bb19f208a23fb66384091d10b05fe2c818f72473743`
  - `CarlNX_v0.5.0_BETA.zip` (`6,232,551` bytes / `5.94 MiB`): `353bfee5798db9736d5dbc7e8c891f85b271db03bf9e769937a957900d67a2a2`
  - `CarlNX_Installer_v0.5.0_win64.zip` (`20,063,776` bytes / `19.13 MiB`, PyInstaller `--onedir --windowed --noupx` + PE `VSVersionInfo 0.5.0.0`): `7b86d9bfe1715c50e1dc94078d23861667e7451cefba24d29a4729fb518580c2`
  - `CarlNX_Installer_v0.5.0/CarlNX_Installer.exe` (`3,488,624` bytes / `3.33 MiB`, VT `2/69`: `SecureAge`, `Skyhigh (SWG)` — **SentinelOne Static ML cleared**, all major AVs `Undetected`): `ed966eec598dd0f58a223d922989d2733707f8eb1bb2dd7670fc0b916a12859b`
- **Verified Performance**:
  - **58–60 FPS** Handheld light OC (`CPU 1586 / GPU 614 / RAM 1600`, `~40°C`, `~38%` RAM) and **46–52 FPS avg** stock clock (vanilla PC v1.0). 8+ hour stress-tested with 338 MP3 User Tracks; zero FPS hit from optional pure-asset PS2 Visual Effects; Indonesian GXT mod verified.
- **Completed in `v0.4.1` – `v0.5.0 BETA` (Do NOT Regress)**:
  - **Audio & Interior Stability (`v0.5.0` PR #1)**: Eliminated ~2.8 s silent CJ's House stall (`AEAmbienceTrackManager` 250 ms stop throttle, `openal main=0 ms`), native 48 kHz OpenAL via auto-`alsoft.ini` + `ALSOFT_CONF`, 512-point `dr_mp3` seek table, `GxtCharToAscii` radio name log fix, and `portRateTrace`-gated `SwitchTraceFrame` long-frame tracer.
  - **Controls, Calibration & Combat (`v0.4.1` + `v0.5.0` PR #2)**: True 2D radial deadzone (`96%` saturation + response curves), persistent `CONTROL LAYOUT` (`MODERN`/`PS2 CLASSIC`) & `STICK DEADZONE` (`10/14/18/22%`) in `settings.ini`, calibrated `0..255` analog `ZL`/`ZR`, Pad 0 multi-controller merge, `CMenuSystem` face-button release latch, Schmitt-trigger menu/Pause slider guards, `L3 + R3` Debug Menu bleed fix, split vehicle `R`/`A`, scoped weapons (`ZL` + `ZR`), and aligned Barbershop/Mod Shop/Wager prompts.
  - **SaltyNX / NX-FPS Overlay (`v0.5.0` PR #3)**: Dedicated C11/gnu99 `libnx` publisher (`switch_saltynx.c`, 174-byte `NxFpsSharedBlock`, `0x465053`, `API=2` EGL, `0x10801` `MakeRoom`, `SaltyNXOverlay=1`) — hardware-verified live FPS/RES in Status Monitor & Ultrahand directly from `.nro` (requires SaltyNX `>= 0.7.0`, no NSP forwarder needed).
  - **PC Installer `v0.5.0` & BYOA Splashes (`v0.4.1` + `v0.5.0` PR #4)**: Bilingual **EN / ID** `--onedir --windowed --noupx` `.zip`, PE `VSVersionInfo`, dynamic multi-res `carlnx.ico`, module pruning, build-time `1024×1024` splash staging + `carlnx_txd_patcher.py` 1:1 QR patching (`movies/` in `gta_sa.nro` remains `movie_null` in `v0.5.0` to avoid `switch-ffmpeg` static NRO bloat & boot decode stalls).
  - **Dev Repacker `v0.5.0` (Local/Dev-Only, Gitignored)**: `tools/installer/carlnx_dev_converter.py` updated to `v0.5.0` with dual build targets via `dev_build/build_dev.ps1` (`--onedir` `dev_dist/CarlNX_Dev_Converter_v0.5.0/` & `--onefile` `dev_dist/CarlNX_Dev_Converter.exe`), `carlnx_txd_patcher` return-tuple fix, auto-clean tester saves/logs + `README_TESTER_RULES.txt`, and full `movies/` repack support (`FullVideo` AIO Repack & Fast Mode with `movies_included` marker in `carlnx_install.log`, while `gta_sa.nro` `v0.5.0` keeps `movie_null`).
- **Deferred / Pending Hardware & Repo Hygiene Checks**:
  - `v0.4.0` Grove Street bridge `Data Abort` (`0x4A8 / 2168-0002`, Switch Mariko, `X[00]=0x0000000400000008`): **deferred** — needs original `v0.4.0` ELF before running:
    ```bash
    aarch64-none-elf-addr2line -e gta_sa.elf -f -C -i \
      0x8b12a0 0x8b1314 0x8a3218 0x39a1d0 0x1a6904 0x1ae130 0x131084 0x1311a8 0x3492c8
    ```
  - Re-test `44.1kHz <-> 48kHz` User Track switching & `TwinFauza`'s 11 ped skin pack (`models/gta3.img`) on real hardware.
  - Repo hygiene cleanup: legacy `release/v0.3.0/gta_sa.nro` (`12.3 MB`) is still tracked from `v0.3.0` — remove via `git rm release/v0.3.0/gta_sa.nro` in `v0.6.0` PR #2, and prune merged local `v0.5.0` feature branches when convenient.

## 3. Key Files & Architecture
### Switch C++ Port (`#ifdef __SWITCH__`)
- **Platform & Streaming**:
  - `port/linux/platform/cdstream_linux.cpp` — Async CD streaming thread (`pread` + mutex; slice timing gated by `portRateTrace`).
  - `port/linux/platform/switch_boot.c` — C11 `libnx` layer: `PortSwitchQuerySysInfo`, `HidVibrationDeviceHandle` HD Rumble, system hooks.
  - `port/linux/platform/switch_saltynx.c` — Dedicated C11/gnu99 `libnx` SaltyNX/NX-FPS IPC & shared-memory publisher (`0x465053`, `API=2` EGL), hooked from `port/linux/renderer/glue/rwmbr_gl.cpp` (`OS_ScreenSwapBuffers`) and toggled via `settings.cpp` (`SaltyNXOverlay=1`).
  - `port/linux/platform/osw_linux.cpp`, `platform.h`, `window_sdl2.cpp`, `settings.cpp` — Main loop, frame timing/long-frame tracer (`portRateTrace`), 2D radial deadzone, analog `ZL`/`ZR`, Pad 0 multi-controller merge, `settings.ini`, `carlnx.log` rotation.
  - `src/Game/Core/Main.cpp` — `Idle()` loop & Switch long-frame phase marks (`process`/`audio`/`render`).
- **Audio (`OpenAL` / `dr_mp3` / `Ambience`)**:
  - `port/linux/audio/dsound_openal.cpp` — DirectSound-to-OpenAL Soft bridge (`Buffer::lock`, auto-`alsoft.ini` `frequency=48000` via `ALSOFT_CONF` before `alcOpenDevice`, gated OpenAL call timing, redundant gain/pitch skip, mixer callback).
  - `port/linux/audio/usertracks_drmp3.cpp` — `dr_mp3` decoder & instance-owned seek table (max 512 points / ~12 KB) for User Tracks.
  - `src/Game/Audio/AEAmbienceTrackManager.cpp`, `AEStreamingChannel.cpp` — Ambience state machine (`AMBIENCE_WAITING_TO_STOP` 250 ms stop throttle) & streaming track/sample-rate transitions.
- **Renderer**:
  - `port/linux/renderer/RWMBR/SDK/rq/RQCommands.inl`, `RenderQueue.cpp`, `port/linux/renderer/glue/rwmbr_gl.cpp` — RWMBR command stream, GLES2 dispatch, `OS_ScreenSwapBuffers`, and `portRateTrace`-gated Switch `rq_wait` counter.
- **Controls, HUD & Gameplay**:
  - `src/Game/Core/Pad.cpp`, `ControllerConfig.cpp`, `Cheat.cpp` — Pad update loop, `L3 + R3` Debug Menu suppression/latch, Switch Joypad bindings (`MODERN` vs `PS2 CLASSIC`), `v0.4.0 -> v0.4.1` migration, Kenney Switch prompt tokens, `CMenuSystem` face-button release latch, native `CCheat` triggers.
  - `src/Game/FrontEnd/Menus.h`, `Menus.cpp`, `Frontend.cpp`, `Frontend_PC.cpp` — Options UI (`CONTROL LAYOUT`, `STICK DEADZONE`), `settings.ini` persistence (`SwitchAppliedLayout`), Schmitt-trigger dominant-axis menu navigation & Pause slider guard.
  - `src/Game/FrontEnd/hud.cpp`, `MenuSystem.cpp`, `src/Game/Text/text.h`, `src/Game/Control/script5.cpp` — Telemetry (`750 ms` throttled), 8-bit radio name log via `GxtCharToAscii`, 2-column Debug/Cheat Menu, safe teleport, cutscene/mission skip, shop/wager prompts.
  - `src/Game/Weapons/WeaponEffects.cpp`, `TaskPlayer.cpp`, `PlayerPed.cpp`, `Weapon.cpp` — Lock-on (`ZL`), 3-triangle NPC health indicator, scoped firing & weapon audio.

### PC GUI Installer (`tools/installer/`)
- `carlnx_installer.py` — Bilingual (`EN / ID`) `CustomTkinter` + `Pillow` installer (`v0.5.0`, `>= 2.4 GB` 16-stream check, 4 MB chunk copy, optional `ps2_effects/` & `User Tracks`, BYOA `loadscs.txd` patching, `--self-test` smoke test, `--onedir` `gta_sa.nro` auto-detect, `carlnx.ico` window icon).
- `carlnx_txd_patcher.py` — Patches target `models/txd/loadscs.txd` with `1024×1024` uncompressed BGRA splashes + procedurally stamped 1:1 `29×29` Community QR.
- `version_info.txt` — PyInstaller `VSVersionInfo` PE metadata (`0.5.0.0`, `CarlNX Installer`, `Project Ganton`).
- `assets/splash_eax.jpeg` (`2720×1530`, `1.37 MB`) & `assets/splash_nvidia_qr.jpeg` (`2720×1530`, `807 KB`) — High-res repo originals; resized at build time to `1024×1024` into git-ignored `build/staged_assets/` (zero binary diff in git, bit-identical QR texels).
- `build_public.ps1` — Builds `--onedir --windowed --noupx --contents-directory _internal` + dynamic multi-res `carlnx.ico` from `port/switch/icon.jpg` + module pruning (`ssl`, `_ssl`, `PIL._avif`, `PIL._webp`, `PIL._imagingcms`) + release `.zip` + SHA-256.
- **Dev-Only (NEVER COMMIT)**:
  - `carlnx_dev_converter.py` (`v0.5.0` — `FullVideo` AIO Repack & Fast Mode with `movies/` support, `movies_included` flag in `carlnx_install.log`, `carlnx_txd_patcher` return-tuple fix, auto-clean tester saves/logs + `README_TESTER_RULES.txt`; `gta_sa.nro` `v0.5.0` itself stays `movie_null`).
  - `dev_build/build_dev.ps1` — Builds `--onedir` (`dev_dist/CarlNX_Dev_Converter_v0.5.0/`) & `--onefile` (`dev_dist/CarlNX_Dev_Converter.exe`).
  - `carlnx_log_checker.py`, `BUILD_NOTE.txt`, `.dev_converter_state.json`, `dev_dist/`, `dev_build/`, `dist/`, `build/`, `*.spec`, local `ps2_effects/models/effectsPC.txd`, `SEABED.IPL`.

### External References (Outside Repo — Strictly Read-Only)
- `../sa_modern_v025_ref/` (`Almamu/sa_modern` `v0.2.5`) & `patches_ref/` (`5681_ps2_menu.patch`, `5684_display_settings.patch`, `5665_frame_pacing.patch`) — reserved for selective backports in **v1.2.0**.
- `C:\Users\Holymagi\Documents\Downloads\Compressed\nfsmw-nx-main` (`NFSMW-NX`, read-only reference) — MasaGratoR-confirmed homebrew SaltyNX guide (`docs/console-overlays.md`) & template (`extras/saltynx-template/switch_saltynx.{h,cpp}`).

## 4. Active `v0.6.0 BETA` PR Backlog (1 PR = 1 Branch = 1 Session)
1. **PR #1 — `feat/v0.6.0-cheat-skin-overhaul` [READY TO START — Claude Code / Opus]**:
   - **UI Blueprint (Project Sandstone-Inspired 2-Column Master-Detail)**:
     - Semi-transparent dark overlay occupying ~70% left width, keeping ~30% right side open for live world/vehicle/skin preview + optional toggleable right-side **Action Log Feed**.
     - **Header**: `DEBUG MENU` title + control hints (`L3+R3`/`B` close, D-Pad/L-R pane & value control) + compact 2-line telemetry (`FPS`, `POS X Y Z`, `TIME`, Switch `CPU/GPU/Temp/BAT` via `PortSwitchQuerySysInfo`).
     - **Left Sidebar (Categories, teal-green active highlight + `X/N` bottom counter)**: `PLAYER`, `CHARACTER`, `WANTED`, `WEAPONS`, `VEHICLES` (Actions: Repair/Flip/Cheats + spawn sub-lists or `CARS`/`BIKES`/`AIRCRAFT`), `WORLD` (Time, Speed, Weather selector w/ `CYCLE [RELEASE]` + SA presets), `PED / TRAFFIC`, `TELEPORT` (Map Waypoint + Landmark/Interior `GO` presets + Mission/Cutscene skip), `SETTINGS` (`ACTION LOG OVERLAY`, `SAVE SETTINGS`, `RESTORE DEFAULTS` -> `settings.ini`).
     - **Right Pane (Items)**: Gold/yellow non-selectable section subheaders (`ACTIONS`, `SPAWN`, `PRESETS`, `TIME`, `WEATHER`), right-aligned value indicators (`ON` green / `OFF` white / numeric sliders / `GO`), active `ON` selector prefix, and `X/M` bottom counter.
   - **Core Functionality**:
     - Complete native `CCheat` coverage across categories + persistent `settings.ini` save/load (`SAVE SETTINGS` / `RESTORE DEFAULTS`).
     - **Safe Player Skin Changer & Ped Spawner (`CHARACTER`)**: Slot #1 MUST be **`RESTORE CJ`** (safely restores model `0` + clothes/rebuild). Include quick-test preset group for TwinFauza's 11 replaced `models/gta3.img` ped skins: `male01` (`7`), `bfori` (`9`), `bfyri` (`12`), `bfyst` (`13`), `bmori` (`14`), `ballas1` (`102`), `ballas2` (`103`), `ballas3` (`104`), `fam1` (`105`), `fam2` (`106`), `fam3` (`107`), plus browsable ped model ID selector/spawner.
     - **Strict Crash Guards**: Validate `CModelInfo`, `CStreaming::RequestModel`/`LoadAllRequestedModels`, `RwObject`/clump validity, and preserve/re-sync weapon, vehicle-state, and animation state safely.
   - **Out of Scope for PR #1**: NO C++ PS2 PostFX toggles (pure-asset installer policy) and NO experimental `GRAPHICS`/`STREAMING` render-scale/LOD hacks (reserved for `v0.7.0`).
   - **Expected Scoped Files**: `src/Game/FrontEnd/hud.cpp`, `src/Game/Core/Cheat.cpp`, `src/Game/Core/Pad.cpp`, `port/linux/platform/settings.cpp` (confirm exact list during Plan First).
2. **PR #2 — `feat/v0.6.0-touchscreen-forwarder-docs` [PLANNED — Antigravity / Carbon]**:
   - **Goal**: Handheld **Touchscreen** menu support (`hidGetTouchScreenStates()` isolated in C11 behind `extern "C"`) for Pause Menu, Map pan/zoom/waypoint, and Debug/Cheat Menu selection + local-only BYO-keys **NRO-to-NSP Forwarder** guide + full `README.md` / `README_ID.md` sync + `git rm release/v0.3.0/gta_sa.nro` repo hygiene cleanup.

## 5. Planned Roadmap (`v0.7.0` – `v1.2.0`, Out of Scope for v0.6.0)
- **v0.7.0**: Handheld (720p) & Docked (1080p) frame pacing, `rq_wait` / render-queue spike reduction (teleports, Gallery snapshot, dense scenes/rain alpha in Cesar Vialpando lowrider bounce-off), stock-clock 60 FPS tuning.
- **v0.8.0 – v1.0.0**: Storyline mission sweep, custom button remapping, optional **Gyro Aiming** (`HidSixAxisSensorState` in C11), CLEO overhaul (planned collaboration with FuraHan), RC -> Stable.
- **v1.0.1**: CJK / Multi-language (`CText` UTF-8/GBK + dynamic TTF font atlas via `stb_truetype`/FreeType).
- **v1.2.0**: Selective C++98-safe backport of PS2 Menu Style (`#5681`) + Display Settings (`#5684`) with safe English GXT fallbacks (never merge `sa_modern v0.2.5` wholesale).
- **Long-Term**: `deko3d` backend research & ModLoader porting.

## 6. Strict Rules for All Sessions
- **Plan First (Token Discipline)**: Before editing code, read only the scoped files/line ranges and present a concise plan + file list for approval.
- **Single-Writer Workspace Rule (Multi-AI Safety)**: Never run `git checkout`, edit files, or run builds from two AI tools concurrently in `sa_modern`. If another PR branch is active, secondary sessions MUST remain strictly **READ-ONLY** until the active PR is committed or stashed.
- **Git & Release Hygiene**: Merge completed PRs into `main` locally one-by-one after hardware QA, and defer `git push` to GitHub until all PRs in the active release cycle are finished and verified together. Never stage/commit `CONTEXT.md` inside feature PR branches.
- **Strict Scope & Layer Isolation**: Touch only files belonging to the active PR. Never mix `tools/installer/` changes into C++ engine PRs or vice versa.
- **No Blind Upstream Merges & Keep Desktop Code**: Treat `../sa_modern_v025_ref/` and `nfsmw-nx-main` as strictly read-only; never delete upstream Linux/macOS `#ifdef` blocks.
- **PS2 Effects & Zero-Leakage Policy**: Keep PS2 Effects strictly as an optional pure-asset installer pack (no C++ menu/shader toggles). Never commit dev tools, `.nsp`, `prod.keys`, copyrighted assets, or `CARLNX_LOG_SALT`.
- **Surgical Patches & Attribution**: Guard all Switch changes under `#ifdef __SWITCH__` (or `#ifdef CARLNX_BETA_BUILD`). Include `Co-Authored-By: Claude <noreply@anthropic.com>` on Claude-assisted commits.