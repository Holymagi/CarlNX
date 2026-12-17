# CarlNX (Project Ganton) — Session Handoff Context (v0.5.0 Cycle)

## 1. Project & Build Environment
- **Project**: **CarlNX / Project Ganton** — unofficial native Nintendo Switch (`.nro`) port of *GTA: San Andreas* PC v1.0 (`sa_modern` matching decompilation). 100% free, non-commercial, strictly **BYOA**.
- **Repository**: `https://github.com/Holymagi/CarlNX`
  - `main`: Clean `v0.4.1-beta` baseline (tag `v0.4.1-beta` pushed; `README.md` + `README_ID.md` synced; all `v0.4.1` feature branches merged & deleted).
  - **Local Working Dir**: `C:\Users\Holymagi\Documents\Downloads\Compressed\sa_modern`
- **Target / Stack**: HorizonOS (`aarch64-none-elf`), `libnx`, **Title Takeover required** (Applet Mode unsupported); OpenGL ES 3.2 via Mesa (`libdrm_nouveau`) + RWMBR (`rq/gles2`); OpenAL Soft 1.21.1 (`AL_SOFTX_callback_buffer` 6-arg ABI bridge) + Vorbis + `dr_mp3` User Tracks.
- **Host Build**: Windows + devkitPro (`devkitA64`) via MSYS2 Bash (`C:\devkitPro\msys2\usr\bin\bash.exe -lc "..."`).
- **Build Commands**:
  ```bash
  # Configure (only when CMakeLists.txt or cache vars change)
  cmake -S port/linux -B build/switch \
    -DCMAKE_TOOLCHAIN_FILE=/opt/devkitpro/cmake/devkitA64.cmake \
    -DGTASA_PORT_AUDIO=openal \
    -DGTASA_PORT_USERTRACKS=drmp3 \
    -DCARLNX_BETA_BUILD=ON \
    -DGTASA_NRO_VERSION=0.5.0

  # Incremental build (.elf + .nacp + .nro)
  cmake --build build/switch --target gta_sa_nro -j$(nproc)
  ```
- **Hard Platform Constraints**:
  - `gtasa_game` / `gtasa_platform` C++ units compile strictly as `-std=gnu++98` (NO `nullptr`, `auto`, `constexpr`, `override`, `final`, lambdas, or range-based `for`; use `NULL`).
  - **Never** `#include <switch.h>` in C++ files (`alignas(8)` fails). Isolate `libnx` calls in C11 (`port/linux/platform/switch_boot.c`) behind `extern "C"`.
  - Switch `fsdev` (`sdmc:/`) `rename()` fails with `EEXIST` if destination exists — always `remove()`/`unlink()` target first (e.g. `carlnx.prev.log`).
  - Never call `consoleInit()`, `SDL_SetWindowSize()`, or `SDL_SetWindowFullscreen()` after window creation (`NWindow 0xF59` crash).
  - Never commit `.nro` binaries or local untracked files (`.vscode/`, `CONTEXT-GEMINICHATBACKUP.md`, `index.html`, `tools/installer/BUILD_NOTE.txt`).

## 2. Current Baseline (`v0.4.1 BETA` — Ready for GitHub Release & Hardware Verification)
- **Release Artifacts & Verified Checksums**:
  - `switch/CarlNX/gta_sa.nro`: `3a2816806ec931ca1228423dbbed9cc6d49d621e5eeec21a2b98ca1bea167de5`
  - `CarlNX_Installer_v0.4.1.exe` (25.64 MB, PyInstaller `--onefile --noupx`, VirusTotal `2/69`: `SecureAge` & `SentinelOne Static ML`): `da14bcdf4168b74a47b4a858b6f1bd61a8d8a5e613b92a91ea6ab9ffd6654529`
- **Core Performance & Stability (v0.4.0 -> v0.4.1)**:
  - `cdstream_linux.cpp` (`pread` + mutex): **58–60 FPS** Handheld light OC (`CPU 1586 / GPU 614 / RAM 1600`, `~40°C`, `~38%` RAM) and **46–52 FPS avg** stock clock (vanilla PC v1.0). 8+ hour stress-tested with 338 MP3 User Tracks; zero FPS hit from optional pure-asset PS2 Visual Effects; Indonesian GXT mod verified.
- **Completed in `v0.4.1 BETA`**:
  - **Controls & Combat**: Fixed Debug Menu (`L3 + R3`) Pad 0 button/analog bleed + close latch; split vehicle `R` (Look Right) / `A` (Handbrake, auto-migrated from `v0.4.0` `gta_sa.set`); aligned Barbershop, Wardrobe/Gym, Vehicle Mod Shops, and Cesar Vialpando Wager prompts; restored Rocket Launcher / Sniper Rifle scoped firing (`ZL` + `ZR`), heat-seeker lock-on, and quick-fire audio.
  - **Telemetry & Logging**: Unified `0.4.1` version banners (CLI, NRO, `carlnx.log`), crash-safe `carlnx.log` -> `carlnx.prev.log` rotation, and structured error/warning hooks.
  - **Native RenderWare Intro Splashes (100% BYOA)**: Moved splash customization out of GL boot hooks into `tools/installer/carlnx_txd_patcher.py` (`1024×1024` uncompressed BGRA patching target `models/txd/loadscs.txd` on SD) to avoid GL blackscreen conflicts while keeping original PC files untouched.
  - **PC Installer `v0.4.1`**: Bilingual **EN / ID**, `--noupx`, relaxed audio threshold (`>= 2.4 GB`), word-boundary piracy checks, and `unins000` removed to stop false flags on clean Steam/downgraded installs.
- **Pending Verification / Hardware Checks**:
  - Real-hardware `v0.4.1-beta` test report from `Poro` (watch for regressions before starting `v0.5.0`).
  - Symbolicate `v0.4.0` Grove Street bridge `Data Abort` (`0x4A8 / 2168-0002`, Switch Mariko, 50 FPS, 38% RAM, `X[00]=0x0000000400000008` dangling/corrupted pointer during streaming) against `v0.4.0` `gta_sa.elf`:
    ```bash
    aarch64-none-elf-addr2line -e gta_sa.elf -f -C -i \
      0x8b12a0 0x8b1314 0x8a3218 0x39a1d0 0x1a6904 0x1ae130 0x131084 0x1311a8 0x3492c8
    ```
  - Re-test `44100Hz` User Track on real hardware (`44.1kHz`/`48kHz` sample-rate switch check) & ped skin replacement mod pack in `models/gta3.img` (11 skins from `TwinFauza`).

## 3. Key Files & Architecture
### Switch C++ Port (`#ifdef __SWITCH__`)
- `port/linux/platform/cdstream_linux.cpp` — Async CD streaming thread (`pread` + mutex queue).
- `port/linux/platform/switch_boot.c` — C11 `libnx` layer: `PortSwitchQuerySysInfo`, `HidVibrationDeviceHandle` HD Rumble, system hooks.
- `port/linux/platform/osw_linux.cpp`, `window_sdl2.cpp`, `settings.cpp` — Main loop, analog `ZL`/`ZR`, `settings.ini`, `carlnx.log` rotation & diagnostic logger.
- `port/linux/renderer/RWMBR/SDK/rq/RQCommands.inl` — RWMBR command stream & GLES2 dispatch.
- `src/Game/Core/Pad.cpp`, `ControllerConfig.cpp`, `Cheat.cpp` — Pad update loop, `L3 + R3` Debug Menu suppression/latch, Switch Joypad bindings, `v0.4.0 -> v0.4.1` migration, Kenney Switch prompt tokens, native `CCheat` triggers.
- `src/Game/FrontEnd/hud.cpp`, `MenuSystem.cpp` & `src/Game/Control/script5.cpp` — Telemetry (`750 ms` throttled), 2-column Debug/Cheat Menu, safe teleport, cutscene/mission skip, shop/mod-shop/wager prompts.
- `src/Game/Weapons/WeaponEffects.cpp`, `TaskPlayer.cpp`, `PlayerPed.cpp`, `Weapon.cpp` — Lock-on (`ZL`), 3-triangle NPC health indicator, scoped firing & weapon audio.

### PC GUI Installer (`tools/installer/`)
- `tools/installer/carlnx_installer.py` — Bilingual (`EN / ID`) `CustomTkinter` + `Pillow` installer (`>= 2.4 GB` 16-stream check, 4 MB chunk copy, optional `ps2_effects/` & `User Tracks`, BYOA `loadscs.txd` patching).
- `tools/installer/carlnx_txd_patcher.py` — Patches target `models/txd/loadscs.txd` with `1024×1024` uncompressed BGRA splashes.
- `tools/installer/assets/splash_eax.jpeg` (`1.4 MB`) & `splash_nvidia_qr.jpeg` (`788 KB`) — EAX CarlNX watermark & sharp 1:1 Community QR splash sources.
- `tools/installer/build_public.ps1` — Builds `CarlNX_Installer_v*.exe` (`--onefile --noupx --windowed`).
- **Dev-Only (NEVER COMMIT)**: `carlnx_dev_converter.py`, `carlnx_log_checker.py`, `BUILD_NOTE.txt`, `dev_dist/`, `dev_build/`, `dist/`, `build/`, `*.spec`.

### External Upstream Reference (Outside Repo — Read-Only)
- `../sa_modern_v025_ref/` (`Almamu/sa_modern` `v0.2.5`) & `patches_ref/` (`5681_ps2_menu.patch`, `5684_display_settings.patch`, `5665_frame_pacing.patch`) — reserved for selective backports in **v1.2.0**.

## 4. Active `v0.5.0 BETA` PR Backlog (1 PR = 1 Branch = 1 Session)
1. **PR #1 — `fix/v0.5.0-interior-audio` (Opus — Interior Stall, Streaming Crash & Audio Polish)**:
   - Fix repeated ~2.8s main-thread stall (`2748–2804 ms`, `radio=OFF`, `free_heap` steady at `47.5 MB`) inside silent interiors (CJ's house; confirmed by `Poro` & `FuraHan` — port-side bug, not SD card). Suspects: OpenAL/`AMBIENCE` silent retry/mutex stall or `cdstream`/`gta_int.img` lock contention.
   - Evaluate native Switch `48000Hz` OpenAL init & smooth `44.1kHz <-> 48kHz` `dr_mp3` User Track transitions; fix minor radio station name formatting quirk in `carlnx.log`.
   - Address Grove Street bridge `Data Abort` root cause once `addr2line` points to the faulting caller.
2. **PR #2 — `feat/v0.5.0-controls-calibration` (Carbon — Analog Deadzone & Layout Toggle)**:
   - Calibrate radial deadzone & stick curves for Joy-Con and Pro Controller.
   - Evaluate & implement persistent **PS2 vs. Modern** controller layout toggle without regressing `v0.4.1` fixes (Debug Menu isolation, scoped `ZL+ZR`, split vehicle `R`/`A`, shop prompts).
3. **PR #3 — `feat/v0.5.0-saltynx-overlay` (Opus — SaltyNX Overlay Compatibility)**:
   - Expose accurate FPS, resolution (720p/1080p), and frame telemetry to Status Monitor / Ultrahand (ref: `https://github.com/StevensND/nfsmw-nx/blob/main/docs/console-overlays.md`; keep C11 `libnx` isolated in `port/linux/platform/`).
4. **PR #4 — `chore/v0.5.0-installer-movies` (Carbon — Installer AV Mitigation & `movies/` Evaluation)**:
   - Reduce `2/69` VT false positives (`SecureAge`, `SentinelOne Static ML`): evaluate `--onedir` (zipped) or Nuitka, add PE `version_info.txt`, and optimize `splash_eax.jpeg` / `splash_nvidia_qr.jpeg` size (down from 25.64 MB exe) while preserving 1:1 QR sharpness.
   - Perform technical Go/No-Go evaluation for `movies/` playback (RAM/CPU/stability vs. skip-by-default).

## 5. Planned Roadmap (`v0.6.0` – `v1.2.0`, Out of Scope for v0.5.0)
- **v0.6.0 (Cheat/Debug Overhaul, Skin Changer, Touchscreen & Forwarder)**:
  - **PR #1 (Opus — `feat/v0.6.0-cheat-skin-overhaul`)**: Full categorized Debug & Cheat Menu (`Player`, `Wanted`, `Weapons`, `Vehicles`, `World/Time/Weather`, `Ped/Traffic`, `Teleport/Mission`) + persistent `settings.ini` config + **Ped Spawner & Safe Player Skin Changer** (with mandatory **Restore CJ** & safe `CStreaming`/`RwObject` guards). Include quick-test presets for TwinFauza's 11 replaced `gta3.img` ped skins: `male01` (7), `bfori` (9), `bfyri` (12), `bfyst` (13), `bmori` (14), `ballas1` (102), `ballas2` (103), `ballas3` (104), `fam1` (105), `fam2` (106), `fam3` (107).
  - **PR #2 (Carbon)**: Handheld Touchscreen (`hidGetTouchScreenStates()` in C11) for Pause/Map/Debug menus + local-only BYO-keys NRO-to-NSP Forwarder guide.
- **v0.7.0**: Handheld (720p) & Docked (1080p) frame pacing, stock-clock 60 FPS tuning, dense-scene/rain alpha optimization (Cesar Vialpando lowrider bounce-off drop).
- **v0.8.0 – v1.0.0**: Storyline mission sweep, custom button remapping, optional **Gyro Aiming** (`HidSixAxisSensorState` in C11), RC -> Stable.
- **v1.0.1**: CJK / Multi-language (`CText` UTF-8/GBK + dynamic TTF font atlas via `stb_truetype`/FreeType).
- **v1.2.0**: Selective C++98-safe backport of PS2 Menu Style (`#5681`) + Display Settings (`#5684`) with safe English GXT fallbacks (never merge `sa_modern v0.2.5` wholesale).
- **Long-Term**: `deko3d` backend research & community-assisted CLEO/ModLoader porting.

## 6. Strict Rules for All Sessions
- **Plan First (Token Discipline)**: Before editing code, read only the scoped files/line ranges and present a concise plan + file list for approval.
- **Strict Scope & Layer Isolation**: Touch only files belonging to the active PR. Never mix `tools/installer/` changes into C++ engine PRs or vice versa.
- **No Blind Upstream Merges & Keep Desktop Code**: Treat `../sa_modern_v025_ref/` as read-only; never delete upstream Linux/macOS `#ifdef` blocks.
- **PS2 Effects & Zero-Leakage Policy**: Keep PS2 Effects strictly as an optional pure-asset installer pack (no C++ menu/shader toggles). Never commit dev tools, `.nsp`, `prod.keys`, copyrighted assets, or `CARLNX_LOG_SALT`.
- **Surgical Patches & Attribution**: Guard all Switch changes under `#ifdef __SWITCH__` (or `#ifdef CARLNX_BETA_BUILD`). Include `Co-Authored-By: Claude <noreply@anthropic.com>` on Claude-assisted commits.