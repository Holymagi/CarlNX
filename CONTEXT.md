# CarlNX (Project Ganton) — Session Handoff Context (v0.4.1 Cycle)

## 1. Project & Build Environment
- **Project**: **CarlNX / Project Ganton** — unofficial native Nintendo Switch (`.nro`) port of *GTA: San Andreas* PC v1.0 (`sa_modern` matching decompilation). 100% free, non-commercial, Strictly BYOA.
- **Repository & Releases**: `https://github.com/Holymagi/CarlNX` (`main` branch; `README.md` & `CONTRIBUTING.md` up to date; `v0.4.0-beta` tagged & published).
- **Target / Runtime**: HorizonOS (`aarch64-none-elf`), `libnx`, Title Takeover required (full RAM; Applet Mode unsupported).
- **Graphics / Audio**: OpenGL ES 3.2 via Mesa (`libdrm_nouveau`) + RWMBR render queue (`rq/gles2`); OpenAL Soft 1.21.1 (`AL_SOFTX_callback_buffer` 6-arg ABI bridge) + Vorbis + `dr_mp3` User Tracks.
- **Host Build Environment**: Windows + devkitPro (`devkitA64`) invoked via MSYS2 Bash (`C:\devkitPro\msys2\usr\bin\bash.exe -lc "..."`).
- **Configure & Incremental Build Commands**:
  ```bash
  # Configure (only when CMakeLists.txt or cache variables change)
  cmake -S port/linux -B build/switch \
    -DCMAKE_TOOLCHAIN_FILE=/opt/devkitpro/cmake/devkitA64.cmake \
    -DGTASA_PORT_AUDIO=openal \
    -DGTASA_PORT_USERTRACKS=drmp3 \
    -DCARLNX_BETA_BUILD=ON \
    -DGTASA_NRO_VERSION=0.4.1

  # Incremental build (.elf + .nacp + .nro)
  cmake --build build/switch --target gta_sa_nro -j$(nproc)
  ```
- **Platform Constraints**:
  - `gtasa_game` / `gtasa_platform` C++ units compile as `-std=gnu++98`; **never** `#include <switch.h>` in C++ files (`alignas(8)` fails). Keep `libnx` calls in C11 (`port/linux/platform/switch_boot.c`) behind `extern "C"`.
  - Switch `fsdev` (`sdmc:/`) `rename()` fails with `EEXIST` if destination exists—always `remove()`/`unlink()` target first.
  - Never call `consoleInit()`, `SDL_SetWindowSize()`, or `SDL_SetWindowFullscreen()` after window creation (causes `NWindow` `0xF59` crash).
  - `.nro` binaries are gitignored; do not commit compiled `.nro` files into git.

## 2. Current Baseline (v0.4.0 BETA — Released on GitHub & Verified on Real Hardware)
- **Published Release (`v0.4.0-beta`)**:
  - Package: `CarlNX_v0.4.0_BETA.zip` (29 MB) on GitHub Releases (`https://github.com/Holymagi/CarlNX/releases/tag/v0.4.0-beta`).
  - Official SHA-256 checksums:
    - `CarlNX_Installer_v0.4.0.exe`: `b49a783d6439920fbb4932aa86d2681e321693e0487b705c846fb5328c66af68`
    - `switch/CarlNX/gta_sa.nro`: `8fc1e2eac55c04f910adebbb107ef04a2d8e4b2a7e16bbb20e83fa0d45723f59`
- **Shipped & Verified in v0.4.0 BETA**:
  - **Performance & Streaming**: `port/linux/platform/cdstream_linux.cpp` (`pread` + mutex) runs at **58–60 FPS** in Handheld mode (light OC) and **46–52 FPS avg** on stock clock (reaching 58.8–60.0 FPS in lighter areas, 40–54 FPS on Las Venturas Strip per real-hardware `carlnx.log`) on vanilla PC v1.0 data. Passed 8+ hour stability stress test on Eden with 338 MP3 User Tracks (zero crashes/memory leaks). Radio Ogg Vorbis stuttering is resolved. Heavy modded installs (DWYOR) run around 38–45 FPS.
  - **Gameplay & Combat**: NPC lock-on 3-triangle health indicator (`ZL`), Shotgun, and Barbershop functionality verified working on real Switch hardware.
  - **2-Column Debug & Cheat Menu (`L3 + R3`)**: Spawn vehicles, teleport (with cooldown & RwObject eviction guards against `2168-0002` Nouveau crash), cheats, Mission/Cutscene Skip, and throttled telemetry (`750 ms`) verified working with zero FPS overhead when closed.
  - **PS2 Visual Effects**: Pure-asset overlay (`timecyc.dat`, `SEABED.IPL`, `effects.fxp`, `effectsPC.txd`) via `CarlNX_Installer_v0.4.0.exe` verified looking great on real hardware with zero FPS overhead (positive tester feedback).
  - **GXT Localization**: Verified working smoothly with the Indonesian Language Mod (menus, area names, intro cutscene subtitles; Credit: Maulana Alif Ramadhan).
  - **Pending Hardware Checks**:
    - Pedestrian skin replacement in `models/gta3.img` (community test request).
    - Re-test `44100Hz` User Track (`Rihana Don't Stop The Music.mp3`) on real Switch hardware to separate Eden audio stutter from potential `44.1kHz`/`48kHz` OpenAL/`dr_mp3` sample-rate switching bug.
- **Confirmed Issues Found in v0.4.0 Real-Hardware Testing**:
  - **Target `v0.4.1` (PR 1)**:
    1. Gameplay inputs are not fully muted while the Debug/Cheats menu (`L3 + R3`) is open (CJ still moves).
    2. Rocket Launcher & Sniper Rifle open scope on `ZL`, but pressing `ZR` while scoped does not fire; firing without scope plays no weapon/ammo audio.
    3. Barbershop on-screen prompt displays `B = select` / `Y = quit`, whereas actual Switch input is `B = select` / `A = quit` (reported by `multifucctional`).
    4. Vehicle `R` button conflict: pressing `R` triggers both Look Right and Handbrake simultaneously (reported by `Poro`).
    5. Minor: `carlnx.log` startup header string still prints old version (`v0.3.1`) — sync header to active build version (`v0.4.1`).
  - **Target `v0.5.0` (Audio & Interior Stability)**:
    6. **Silent Interior / CJ's House Stall**: Confirmed independently by both `Poro` (real-hardware `carlnx.log` at `07:23–08:04` while `radio=OFF` shows repeated ~2.75–2.80s stalls `2748ms`–`2804ms` with rock-steady `free_heap` at `47.5–47.6 MB`) and `FuraHan` (severe input lag inside CJ's house). Confirmed to be a port-side bug—NOT an SD card FAT32/exFAT format issue.

## 3. Key Files & Architecture
### Switch C++ Port (`#ifdef __SWITCH__`)
- `port/linux/platform/cdstream_linux.cpp` — Async CD streaming thread (`pread` + mutex queue; hot path for map/model I/O).
- `src/Game/FrontEnd/hud.cpp` (`Hud.cpp`) — Beta watermark/FPS overlay, throttled live telemetry (`PollCarlNXTelemetry`, 750 ms interval, gated on menu open or `ShowFPS`), 10s telemetry logger, 2-column `L3 + R3` Debug & Cheat Menu (`DrawCarlNXDebugMenu`), `ExecuteSafeTeleport()`, native `CCheat` triggers, `God Mode` proof save/restore, `TrySkipActiveCutscene`, and `TrySkipCurrentMission`.
- `src/Game/Core/Pad.cpp` — `CPad::UpdatePads()` loop, debounced `L3 + R3` toggle, 2-column `L`/`R` + D-Pad navigation, Pad 0 action suppression + release latch, one-shot cutscene skip button injection, and HD Rumble silencing while Debug Menu is open (`StartShake*`, `CPad::Update`, `CPad::UpdatePads`).
- `src/Game/Core/ControllerConfig.cpp` — Switch default Joypad bindings (`InitDefaultControlConfigJoyPad`) and `~k~~...~` -> Kenney Switch prompt token mapping (`GetControllerSettingTextJoystick`).
- `src/Game/Weapons/WeaponEffects.cpp` & `src/Game/Task/TaskPlayer.cpp` — Auto-aim lock-on acquisition (`FindWeaponLockOnTarget`) and 3-triangle NPC target health indicator (`CWeaponEffects::Render`).
- `port/linux/renderer/RWMBR/SDK/rq/RQCommands.inl` — RWMBR render queue command stream & GLES2 buffer/texture dispatch.
- `port/linux/platform/switch_boot.c` — C11 `libnx` layer: GLES2 boot/shutdown splashes, `PortSwitchQuerySysInfo` (`svcGetInfo`/`mallinfo`), and `HidVibrationDeviceHandle` HD Rumble engine.
- `port/linux/platform/splash_assets/` — Staged & pushed boot intro artwork for PR 2: `splash_eax.jpeg` (1.4 MB), `splash_nvidia_qr.jpeg` (788 KB, modern bold sans-serif), and `community_qr.svg` (23 KB, authoritative QR module matrix).
- `port/linux/platform/osw_linux.cpp`, `window_sdl2.cpp`, `settings.cpp` — Main loop, analog `ZL`/`ZR` triggers, `settings.ini` persistence (`WriteRegistryString`), and crash-safe `user/carlnx.log`.

### PC GUI Installer & Internal Dev Tools (`tools/installer/`)
- **Public GUI Installer (`tools/installer/carlnx_installer.py`)** — **v0.4.0 Complete**:
  - `CustomTkinter` + `Pillow`, live **EN / ID** toggle (84 keys, default `EN`; `carlnx_install.log` strictly English), validates PC v1.0 `gta_sa.exe` & 16 `audio/streams` files (`>= 3.0 GB`), flags pirated/modded builds as **DWYOR**, 4 MB chunk copy with MB/s & cancel, skips `movies/` (deferred to v0.5.0/RC), supports optional pure-asset `ps2_effects/` & `user/User Tracks`, gates internal features behind `CARLNX_DEV_PROFILE` & `CARLNX_LOG_SALT`.
- **Public Build Script (`tools/installer/build_public.ps1`)**:
  - Builds `CarlNX_Installer_v0.4.0.exe` via Windows `py` launcher (`--onefile --windowed --collect-all customtkinter --exclude-module numpy`), bundling `assets/` and `ps2_effects/`.
- **Internal Dev-Only Tools (NEVER COMMIT)**:
  - `tools/installer/carlnx_dev_converter.py`, `tools/installer/carlnx_log_checker.py`, `tools/installer/BUILD_NOTE.txt`, `tools/installer/dev_dist/`, `tools/installer/dev_build/`, `tools/installer/dist/`, `tools/installer/build/`, `tools/installer/*.spec`.

### External Upstream Reference (Outside Repo — Read-Only)
- `../sa_modern_v025_ref/` — Separate shallow clone of `Almamu/sa_modern` tag `v0.2.5`, kept strictly outside the CarlNX git tree.
- `../sa_modern_v025_ref/patches_ref/` — Saved upstream reference patches (`5681_ps2_menu.patch`, `5684_display_settings.patch`, `5665_frame_pacing.patch`) reserved for selective backporting in **v1.2.0**.

## 4. Active v0.4.1 PR Backlog (Scheduled Dec 22–23, 2026)
1. **[ACTIVE] PR 1 — Gamepad, Scoped Weapon, Vehicle `R` & UI Prompt Hotfixes (C++ Only)**:
   - **Debug Menu Input Suppression (`src/Game/Core/Pad.cpp`)**: Investigate why gameplay movement still leaks through when `g_carlNXDebugMenuOpen` is active, and cleanly zero/suppress all Pad 0 gameplay axes/buttons until menu close + release latch.
   - **Rocket Launcher & Sniper Aim-Fire + Audio (`Pad.cpp` / `ControllerConfig.cpp` / weapon & task C++ files)**: Fix `ZR` failing to fire while `ZL` scope is active on Rocket Launcher and Sniper Rifle, and restore missing weapon firing audio when firing unscoped.
   - **Vehicle `R` Button Conflict (`ControllerConfig.cpp` / `Pad.cpp`)**: Resolve `R` triggering both Look Right and Handbrake simultaneously in vehicles (confirmed in v0.4.0 testing).
   - **Barbershop & Shop Prompt Audit (`ControllerConfig.cpp` / shop UI C++ files)**: Fix Barbershop quit prompt (`Y` -> `A` so it matches actual `B = select`, `A = quit`), and audit other shops/interiors/minigames for similar `Y`/`A` mismatches.
   - **Log Version Header**: Update `carlnx.log` startup banner version string to match `v0.4.1` (instead of `v0.3.1`).
2. **[READY / ASSETS STAGED] PR 2 — Embedded Custom Boot Intro Screens**:
   - Staged source assets in `port/linux/platform/splash_assets/` (`splash_eax.jpeg`, `splash_nvidia_qr.jpeg`, `community_qr.svg`).
   - Replace NVIDIA splash with modern sans-serif `JOIN OUR COMMUNITY` QR screen (`PRESS ANY BUTTON TO CONTINUE`, no debug-menu subtext), compositing the exact module matrix from `community_qr.svg` with `GL_NEAREST` for 100% scan reliability + button debounce.
   - Wire `splash_eax.jpeg` (CarlNX watermark on EAX screen) behind optional CMake compile flag `-DCARLNX_EAX_WATERMARK=ON/OFF` (default `OFF`) — 100% BYOA, zero in-game overhead.

## 5. Planned Roadmap (`v0.5.0` – `v1.2.0`, Out of Scope for v0.4.1)
- **v0.5.0 (Controls, Audio, Interior Stability & Overlays)**:
  - **Silent Interior / CJ's House Stall Fix**: Investigate repeated ~2.8s main-thread blocking stalls (`2748ms`–`2804ms` when `radio=OFF`, `free_heap` steady at `47.5–47.6 MB`) causing freeze/input lag inside silent interiors (CJ's house). Primary suspects: OpenAL Soft / `AMBIENCE` stream mutex lock, buffer underrun, or retry/timeout when silent, or `cdstream_linux.cpp` / `gta_int.img` lock contention.
  - **Controls**: Full Joy-Con / Pro Controller analog deadzone, camera, and aim-fire calibration; evaluate **PS2 vs. Modern controller layout toggle** (community/tester request).
  - **Audio / User Tracks Polish**: Evaluate initializing OpenAL at native Switch `48000Hz` (currently `44100Hz`), verify/fix `44.1kHz` <-> `48kHz` sample-rate transitions in `dr_mp3` User Tracks, and fix minor garbled radio station name string in telemetry log.
  - **SaltyNX Compatibility**: Expose FPS, resolution, and frame telemetry for Switch system overlays (Status Monitor / Ultrahand) — reference: `https://github.com/StevensND/nfsmw-nx/blob/main/docs/console-overlays.md` (keep C11 `libnx` calls isolated in `port/linux/platform/`).
  - Evaluate `movies/` playback support.
  - **Installer AV False-Positive Mitigation**: `CarlNX_Installer_v0.4.0.exe` triggered 1/69 on VirusTotal (`SecureAge` only; unsigned PyInstaller `--onefile` false positive). Evaluate `--onedir` (zipped) or Nuitka, false-positive vendor submissions, and installer validation/error-handling polish.
- **v0.6.0 (Cheat & Debug Menu Overhaul + Forwarder Workflow)**:
  - Categorized Cheats/Debug menu (Player, full Vehicle Spawner, Weapons, World/Weather/Time, Teleport) + **Ped Spawner / Player Skin Changer** (to simplify `gta3.img` skin mod testing on Switch).
  - Persistent in-game config saving (menu toggles, FPS counter, visual preferences).
  - Optional user-built NRO-to-NSP Forwarder workflow (strictly local; never distribute `.nsp` or `prod.keys` on GitHub).
- **v0.7.0 (Graphics & Switch Optimization)**:
  - Handheld (720p) & Docked (1080p) frame pacing & stock-clock performance tuning (pushing closer to steady 60 FPS without OC); minor rendering fixes.
- **v0.8.0 (Feature Freeze & Pre-RC)**:
  - Full storyline mission sweep (softlock & crash elimination), custom button remapping, enhanced `carlnx.log`, finalized User Tracks & HD Rumble.
  - Evaluate optional **Gyro Aiming** via `libnx` six-axis sensor (`HidSixAxisSensorState`, kept in C11 layer — multiple community requests).
  - Transition to `v0.9.0` / `v1.0.0-RC` -> `v1.0.0 Stable`.
- **v1.0.1 (CJK / Multi-Language Support)**:
  - Add UTF-8/GBK support in `CText` and dynamic TTF font atlas (`stb_truetype` / FreeType) in `CFont` for Chinese (and future CJK/Cyrillic) GXT mods.
- **v1.2.0 (PS2 Menu Style — Selective Upstream Backport Only)**:
  - Keep CarlNX's proven Switch base and fixes intact; **do NOT merge `sa_modern v0.2.5` wholesale**.
  - Selectively backport **PlayStation 2 Menu Style** (`#5681`) + required **Display Settings layout** (`#5684`) with Switch `A`/`B` navigation parity and safe English fallback for new GXT keys (`FED_MNS`, `FED_HPG`, etc.) so older GXT mods (e.g. Indonesian mod) remain intact.
  - Optionally inspect `#5665` (Frame Pacing fix) separately; skip `gtasamf` (`#5688`) and desktop-only changes.
  - Reference files: `../sa_modern_v025_ref/patches_ref/`.

## 6. Strict Rules for Future Sessions
- **Strict Scope Isolation**: Only read and modify files explicitly scoped to the active PR/prompt. Do **not** refactor, format, or "clean up" unrelated code.
- **C++ vs Installer Separation**: Never touch `tools/installer/` during C++ game/engine PRs, and never touch C++ engine source during installer PRs.
- **No Blind Upstream Merges**: Never merge `sa_modern v0.2.5` wholesale into CarlNX; treat `../sa_modern_v025_ref/` strictly as a read-only reference for selective C++98-safe backports (v1.2.0+).
- **Keep Upstream Desktop Code Intact**: Do not delete `port/linux/` or desktop macOS/Linux `#ifdef` blocks (zero `.nro`/FPS overhead, preserves license/credits, and keeps v1.2.0 backporting clean).
- **PS2 Effects Policy**: Never add PS2 visual effects toggles, shaders, or `timecyc` switching inside the C++ Debug Menu; PS2 Effects remain an optional pure-asset overlay in the PC Installer.
- **Zero Dev-Tool / Secret Leakage**: Never commit, stage, or hardcode `carlnx_dev_converter.py`, `carlnx_log_checker.py`, `BUILD_NOTE.txt`, `dev_dist/`, `dev_build/`, `*.nsp`, `prod.keys`, or private `CARLNX_LOG_SALT` values.
- **Surgical Patches**: Keep all Switch-specific C++ changes minimal, localized, and guarded under `#ifdef __SWITCH__` (or `#ifdef CARLNX_BETA_BUILD`).