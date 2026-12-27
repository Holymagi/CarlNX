<div align="center">

<img src="https://files.catbox.moe/51ed1x.jpeg" alt="CarlNX Logo" width="420">

<h1>CarlNX (Project Ganton)</h1>

<p>
  <b>🇬🇧 English</b> • <a href="README_ID.md">🇮🇩 Bahasa Indonesia</a> • <a href="README_ZH.md">🇨🇳 中文</a> • <a href="README_RU.md">🇷🇺 Русский</a>
</p>

<p>
  <b>Open-Source Native Nintendo Switch (HorizonOS / ARM64) Platform Port of Grand Theft Auto: San Andreas (PC v1.0)</b><br>
  Built with C++98 / C11 (<code>libnx</code>), <code>OpenGL ES 3.2 (Mesa)</code>, and <code>OpenAL Soft</code> — based on the <a href="https://github.com/Almamu/sa_modern">Almamu/sa_modern</a> matching decompilation.
</p>

<p>
  <a href="https://github.com/Holymagi/CarlNX/releases">
    <img src="https://img.shields.io/badge/Release-v0.8.1%20BETA-brightgreen?style=for-the-badge&logo=github" alt="v0.8.1 BETA">
  </a>
  <a href="https://github.com/Holymagi/GantonLauncher/releases">
    <img src="https://img.shields.io/badge/OTA%20Updater-GantonLauncher-0070D1?style=for-the-badge&logo=nintendoswitch&logoColor=white" alt="GantonLauncher">
  </a>
  <a href="LICENSE">
    <img src="https://img.shields.io/badge/License-GPL--3.0--or--later-orange?style=for-the-badge&logo=gnu" alt="GPL-3.0-or-later">
  </a>
  <img src="https://img.shields.io/badge/Platform-Nintendo%20Switch-E60012?style=for-the-badge&logo=nintendoswitch&logoColor=white" alt="Nintendo Switch">
  <img src="https://img.shields.io/badge/Policy-100%25%20Free%20%7C%20BYOA-blue?style=for-the-badge" alt="Free & BYOA">
  <a href="https://discord.gg/zmZqHVWUhZ">
    <img src="https://img.shields.io/badge/Discord-Join%20Community-5865F2?style=for-the-badge&logo=discord&logoColor=white" alt="Discord">
  </a>
  <a href="https://tako.id/hananookleafproject/gift">
    <img src="https://img.shields.io/badge/Support-Tako-FF5E5B?style=for-the-badge&logo=heart&logoColor=white" alt="Support on Tako">
  </a>
</p>

<p>
  <a href="#-download--setup">Download & Setup</a> •
  <a href="#-current-status-v080-beta">Status</a> •
  <a href="#-architecture--building-from-source">Build from Source</a> •
  <a href="#-mod-support-faq">Mod FAQ</a> •
  <a href="#-antivirus-notice--sha-256-checksums">SHA-256</a> •
  <a href="#-roadmap">Roadmap</a> •
  <a href="#-community-support--credits">Credits</a> •
  <a href="#-license">License</a>
</p>

</div>

---

> [!WARNING]
> **Disclaimer, BYOA & Anti-Piracy Policy**
> - **100% FREE, Non-Commercial & Open-Source (`GPL-3.0-or-later`):** Never pay for CarlNX or redistribute it behind paywalls/shortlinks.
> - **Strictly BYOA (Bring Your Own Assets):** Zero copyrighted Rockstar Games / Take-Two Interactive game assets, executables, `.nsp` packages, or `prod.keys` are hosted in this repository or in GitHub Releases. You must supply your own legally obtained **GTA: San Andreas PC v1.0** files.
> - **Support Scope:** Troubleshooting support is only provided for verified clean PC v1.0 installations. Pirated or heavily modded copies are **DWYOR** (Do With Your Own Risk).
> - *"NX"* refers strictly to **Nintendo Switch** (Nintendo's codename for the console) and is not affiliated with any other group.

> [!IMPORTANT]
> **Title Takeover Required:** Always hold **`R`** while launching an installed Switch title to enter Homebrew Menu with **Full RAM access**. **Applet Mode (Album) is NOT supported.**

---

## ✨ Highlights (`v0.8.1 BETA`)

### What's New in `v0.8.1 BETA`
- **Proper 16:9 Widescreen:** The HUD, radar, menu text and pause map keep their 4:3 shape instead of being stretched. `WIDESCREEN` is now on by default; turning it off brings the old stretch back.
- **Bigger Debug Menu (`L3 + R3`):** 101 story missions, 31 story characters as player skins, the game's interiors, 35 teleport spots, **Freecam** and a clock that follows your console. `Skip Mission` is now called `Cancel Mission`, because it always ended the mission as failed.
- **Smoother Streaming:** With full RAM the game can use up to 128 MB for streaming (50 MB before), and memory of deleted textures is reused. The larger entry/exit pool keeps the PC v1.0 save format.
- **Faster Quit & Safer Boot:** Quitting from Title Takeover or a forwarder goes straight to the HOME Menu in under a second. If game files are missing, a screen lists them instead of staying black.
- **Optional Mod Support in the PC Installer (EXPERIMENTAL):** ASI Loader, ModLoader and CLEO from the separate [`CarlNX-Mods`](https://github.com/Holymagi/CarlNX-Mods) package. Off by default.
- **Diagnostics:** The last five logs are kept, and emulator sessions are recognized more reliably. SaltyNX overlay reporting is now off by default in new installs.

### From `v0.8.0 BETA`
- **Custom Button Remapping:** Separate On-Foot & Vehicle remaps for both `MODERN` and `PS2 CLASSIC`, set in-game with Switch prompt icons that follow your layout and saved in `settings.ini`.
- **Optional Gyro Aiming:** Motion aiming for free-aim and scoped weapons (OFF by default), with sensitivity (`50–300%`) and Y-axis inversion. Walking, driving and lock-on are unaffected.
- **Texture Upload Buffer Pool:** Reuses Mesa upload buffers of up to 64 KB to reduce stutter during streaming and area transitions.
- **Controller & Lifecycle Fixes:** Disconnected controllers release their input, losing every controller pauses the game, and HOME suspend and exit are handled more cleanly.
- **Skin Changer & Audio Fixes:** Changing skin while crouched no longer blocks movement, and track decoding stops cleanly at the end of a track.

### From `v0.7.0 BETA`
- **Diagnostic Logging & Crash Reports Overhaul:** Non-blocking 64 KB RAM logger on core 2 (eliminates periodic 10s SD flush hitches), privacy-safe Switch hardware/emulator fingerprint, startup config/path audit, full `stderr`/OpenAL/GL/pool error capture, and `__libnx_exception_handler` crash dumps with `.nro`-relative `addr2line` offsets & 32 breadcrumbs.
- **Boot Intro Video Restoration:** Lightweight MIT [**`pl_mpeg`**](https://github.com/phoboslab/pl_mpeg) (`c871f2be022ece7ef4f64230b4fb8e1fb9eb6023`) MPEG-1/MP2 playback for user-supplied `movies/Logo.mpg` and `movies/GTAtitles.mpg` with aspect-preserved black bars, 150 ms drift-safe release-latch skip (analog sticks ignored), clean HOME-quit teardown, and single-line BYOA fallback when missing (verified on Switch V2 stock Handheld clocks with **0 dropped frames**).
- **Frame Pacing & Audio Polish:** Lowrider/rhythm minigame SD track-header caching (**locked `30.0 FPS`** across 10 windows vs 16–17 FPS before; 503,281 calls / 91 SD reads), non-blocking radio retuning (**`openal main=0 ms`** vs 1.3–1.4s stalls before), native Switch **`48000 Hz`** OpenAL SDL output wrapper, single-call in-place Camera Gallery readback (`142–153 ms`, ~6.5× faster vs 1.1s freezes), `rq_wait` profiling (confirming shader compiles are `0 ms` during driving/teleports), and sleep/wake delta filtering (`>= 10 s` logged as `[Lifecycle] Suspended`).
- **Native PC Cheat Keyboard & Quick Vehicle Spawner:** C11 `libnx` `swkbd` entry for official PC v1.0 cheat codes (32-char single-line alphanumeric, 250 ms post-keyboard debounce, `TIMES_CHEATED` feedback, typed text never logged), all **17 official PC vehicle cheats** + Jetpack shortcut (fixed Monster `556`, Hotring A/B `502`/`503`, and Tanker + trailer via `CCheat::TankerCheat()`), and a new **`SPAWNER`** Debug Menu tab (`46` verified `ModelIds.h` IDs across Motorcycles incl. BMX, Popular Cars incl. Patriot, and Aircraft/Boats).
- **Public PC GUI Installer (`v0.7.0`):** Updated Windows `--onedir` `.zip` (`15.61 MiB`), **Tako** donation link (Indonesia & International: Cards, QRIS, e-wallets), dead legacy downgrader link replaced with open-source patch-based [**Jetpack Downgrader**](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases) (licensed 1.01, 2.0 DVD, Steam, Rockstar Games Launcher), and updated anti-scam notice in `splash_nvidia_qr.jpeg`.

### Companion Hub & Proven Foundation
- **OTA Updates Without a PC ([`GantonLauncher`](https://github.com/Holymagi/GantonLauncher)):** Open-source PS4-style Switch homebrew launcher & SHA-256 verified auto-updater for Project Ganton releases. Update `gta_sa.nro` directly over Wi-Fi with atomic swaps & automatic rollback — strictly BYOA (never touches game assets or saves).
- **2-Column Debug, Cheat & Skin Changer (`L3 + R3`)** with live world/skin preview, categorized `CCheat` coverage, **Ped Spawner & Safe Player Skin Changer** (`RESTORE CJ`), and `settings.ini` persistence.
- **On-Foot Radio ("Walkman Mode") & User Tracks Hardening** via the **`AUDIO`** tab without extra OpenAL sources, plus vehicle carryover (`RS_POLICE_BAND` fallback), rapid-skip guards, and `GetBeatInfo` crash/FPS-cap fixes.
- **Native Handheld Touchscreen Navigation** (`hidGetTouchScreenStates()`) for Pause/Main menus, Pause Map (drag pan, 2-finger pinch zoom, long-press waypoint), Debug Menu, and intro skip — strictly ignored in normal gameplay and Docked mode, with PC mouse cursor hidden.
- **Hardened Render Queue, Audio & Telemetry:** `ES2Shader::Select()` heap overrun fix (2,048-byte reservation + dynamic growth), silent interior audio fix, 2D radial deadzone + `MODERN`/`PS2 CLASSIC` toggle, native C11 **SaltyNX / Status Monitor** telemetry, HD Rumble, **Kenney CC0** Switch icons, and local BYO-keys NRO-to-NSP forwarder guide ([`docs/nro-to-nsp-forwarder.md`](docs/nro-to-nsp-forwarder.md)).

---

## 📊 Current Status (`v0.8.1 BETA`)

| Component | Status | Details |
| :--- | :---: | :--- |
| **Boot & Display** | ✅ | Boots cleanly via Title Takeover; auto-scales **720p Handheld / 1080p Docked**; HUD, menus and map keep their shape on 16:9; native RenderWare intro splashes |
| **Intro Videos (`Logo.mpg` / `GTAtitles.mpg`)** | ✅ | Native playback via pinned MIT `pl_mpeg` (0 dropped frames on Switch V2 stock clocks; BYOA fallback if omitted) |
| **In-Game / Free Roam & Minigames** | ✅ | Stable `cdstream` (`pread` + mutex); render-queue overrun fixed; **58–60 FPS** (light OC) / **46–52 FPS avg** (stock); Lowrider minigame locked **30.0 FPS**; Camera Gallery **142–153 ms** |
| **Audio (SFX, Dialogue & Radio)** | ✅ | **OpenAL Soft 1.21.1** + **Vorbis** using PC v1.0 `audio/`; native **`48000 Hz`** output; non-blocking radio retuning (`openal main=0 ms`) & silent interior stalls fixed |
| **Walkman Mode (On-Foot Radio)** | ✅ | Reuses native radio stream on foot (`AUDIO` tab in Debug Menu), interior ambience yield, vehicle carryover & `settings.ini` persistence |
| **User Track Player** | ✅ | `.mp3` (`dr_mp3` + seek table), `.ogg`, `.wav` in `user/User Tracks/`; guarded rapid skip & `GetBeatInfo` FPS/crash fix |
| **Handheld Touchscreen** | ✅ | Native C11 `libnx` touch for Pause/Main menus, Map (pan/pinch/waypoint) & Debug Menu; hidden PC cursor; no-op in gameplay & Docked |
| **Debug, Cheat, Skin & Spawner Menu** | ✅ | Press **`L3 + R3`** — 2-column overlay, native `swkbd` PC cheat input, 17 vehicle cheats + Jetpack, **Quick Spawner** (`46` verified IDs), **Ped Spawner & Safe Skin Changer** (`RESTORE CJ`), **Mission Selector** (101), story characters (31), **Interiors**, 35 teleport spots & **Freecam** |
| **Save / Load & Overwrite** | ✅ | Atomic `sdmc:/` saves — all **8 PC v1.0 slots** (`GTASAsf1..8.b`) & `settings.ini` (100% PC v1.0 compatible) |
| **Controls, Combat & Rumble** | ✅ | 2D radial deadzone, **`MODERN` / `PS2 CLASSIC`** toggle, calibrated analog `ZL`/`ZR`, HD Rumble, Switch icons & scoped weapons, per-mode button remapping & optional gyro aiming |
| **SaltyNX / Status Monitor** | ✅ | Live FPS & resolution (`720p`/`1080p`) in Status Monitor / Ultrahand directly from `gta_sa.nro` (requires SaltyNX ≥ 0.7.0 and `SaltyNXOverlay=1` in `settings.ini`; off by default since `v0.8.1`) |
| **Diagnostic Logger & Crash Reports** | ✅ | Non-blocking core-2 64 KB logger (`user/carlnx.log` / `carlnx.prev.log`, five logs kept), HW/emulator fingerprint, sleep filter & `__libnx_exception_handler` `addr2line` offsets |
| **PC GUI Installer (`v0.8.1`)** | ✅ | Bilingual **EN / ID** Windows `--onedir` `.zip` (`19.08 MiB`), PE metadata, PC v1.0 & 16-stream (`>= 2.4 GB`) checks, **Tako**, **Jetpack Downgrader**, anti-scam `loadscs.txd` patcher, optional `CarlNX-Mods` install |
| **OTA Auto-Updater (`GantonLauncher`)** | ✅ | Companion native Switch hub ([`Holymagi/GantonLauncher`](https://github.com/Holymagi/GantonLauncher)) for PC-less, SHA-256 verified `.nro` updates over Wi-Fi |
| **PS2 Visual Effects** | ✅ | Optional pure-asset pack (`timecyc.dat`, `SEABED.IPL`, `effects.fxp`, `effectsPC.txd`) — zero FPS hit |
| **Manual Mods & GXT** | ✅ | Direct file-replacement mods (`gta3.img`, textures, data, `.gxt`) supported |
| **CLEO & ModLoader (`CarlNX-Mods`)** | 🧪 | **EXPERIMENTAL**, optional, off by default. Separate [`CarlNX-Mods`](https://github.com/Holymagi/CarlNX-Mods) package (ASI Loader `CarlNX-ASI.nro`, sandboxed ARM64 `CLEO5` & `ModLoader` with **FuraHan**) that the PC installer can set up; vanilla `gta_sa.nro` stays clean |

---

## 🚀 Download & Setup

### Requirements
- Nintendo Switch running **Atmosphere CFW**
- Original **GTA: San Andreas PC v1.0** game files (including all 16 `audio/streams` files, `>= 2.4 GB`)
  - *Have a licensed 1.01, 2.0 DVD, Steam, or Rockstar Games Launcher PC copy?* Use the open-source patch-based [**Jetpack Downgrader**](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases) (also linked inside the installer).
- **Recommended Storage:** **A2-rated microSD** formatted as **FAT32** for optimal random-read streaming speed and HorizonOS stability
- *(Optional)* **SaltyNX ≥ 0.7.0** + Status Monitor Overlay / Ultrahand for live FPS & resolution telemetry (set `SaltyNXOverlay=1` in `settings.ini`)
- Official releases distribute **`.nro` only** (firmware-independent, no keygen lock). If you want a HOME Menu shortcut, follow our local-only, bring-your-own-keys guide in [`docs/nro-to-nsp-forwarder.md`](docs/nro-to-nsp-forwarder.md).

### Option 1: PC GUI Installer (Recommended for First-Time Setup — Windows)
1. Download **`CarlNX_v0.8.1_BETA.zip`** from [**GitHub Releases**](https://github.com/Holymagi/CarlNX/releases) and extract it. The bundle contains **`gta_sa.nro`**, **`gta_sa.elf.symbols.txt`** (only needed for mods) and **`CarlNX_Installer_v0.8.1_win64.zip`**.
   - Extract **`CarlNX_Installer_v0.8.1_win64.zip`** as well and keep the `_internal/` folder alongside `CarlNX_Installer.exe` (do not move the `.exe` out by itself).
   - *Upgrading from an older CarlNX build?* Simply overwrite `sdmc:/switch/CarlNX/gta_sa.nro` with the new `gta_sa.nro` (or use **Option 2: GantonLauncher**); no full reinstall is needed.
2. Run **`CarlNX_Installer.exe`** (supports live **EN / ID** language toggle; auto-detects `gta_sa.nro` if placed beside the folder or in `switch/CarlNX/`).
3. Select your original **GTA: San Andreas PC v1.0** folder and your Switch SD target folder (`sdmc:/switch/CarlNX/`).
   - *Note:* The installer automatically patches the copied `models/txd/loadscs.txd` on your SD card with the CarlNX intro watermark, anti-scam notice, and 1:1 Community QR (your original PC files are never modified).
4. *(Optional)* Toggle **PS2 Visual Effects** and/or select your **MP3 User Tracks** folder.
   - *(EXPERIMENTAL)* For mods, extract **`CarlNX-Mods_v0.8.1.zip`** from [**CarlNX-Mods Releases**](https://github.com/Holymagi/CarlNX-Mods/releases) next to the installer folder, back up `switch/CarlNX/user/`, and tick **Install CarlNX-Mods**. Then start **CarlNX (mods)**; the normal CarlNX icon still starts the game without mods.
5. Ensure `sdmc:/switch/CarlNX/gta_sa.nro` is in place, then launch **CarlNX** via **Title Takeover**!

### Option 2: Update Directly on Switch Without a PC (`GantonLauncher`)
Once your PC v1.0 game assets are installed on your microSD card, you never need to plug your Switch into a PC just to update `gta_sa.nro`:
1. Download **`GantonLauncher.nro`** from [**Holymagi/GantonLauncher Releases**](https://github.com/Holymagi/GantonLauncher/releases).
2. Place it at `sdmc:/switch/GantonLauncher/GantonLauncher.nro` (via PC, phone FTP/FTPD, or OTG reader).
3. Launch **GantonLauncher** via **Title Takeover (Full RAM)**, connect to Wi-Fi, and press **`X` (CHECK UPDATE)** to download and install SHA-256 verified binary updates safely without touching your game assets or saves.

<details>
<summary><b>Option 3: Manual Folder Structure (Click to expand)</b></summary>

```text
sdmc:/switch/CarlNX/
├── gta_sa.nro               # CarlNX homebrew binary
├── gta_sa.elf.symbols.txt   # [Mods only] Must come from the same release as gta_sa.nro
├── anim/                    # [Required] From PC v1.0
├── audio/                   # [Required] CONFIG, SFX, streams from PC v1.0
├── data/                    # [Required] From PC v1.0
├── models/                  # [Required] From PC v1.0
├── movies/                  # [Optional] Logo.mpg & GTAtitles.mpg from PC v1.0 (native pl_mpeg playback)
├── text/                    # [Required] From PC v1.0 (GXT language mods go here)
├── carlnx_install.log       # Generated by CarlNX Installer
└── user/
    ├── Gallery/             # In-game camera photos
    ├── User Tracks/         # Custom .mp3 / .ogg / .wav music
    ├── alsoft.ini           # Auto-created OpenAL Soft config
    ├── settings.ini         # Auto-generated (Controls, Deadzone, SaltyNX, Walkman, Debug Menu)
    ├── carlnx.log           # Non-blocking runtime diagnostic log (older ones: carlnx.prev.log, carlnx.prev2-4.log)
    └── GTASAsf1..8.b        # Savegame slots (PC v1.0 compatible)
```

</details>

### Quick Controls
- **`L3 + R3`**: Open / Close 2-column **Debug, Cheat, Skin, Walkman (`AUDIO`) & Quick Spawner (`SPAWNER`) Menu**
  - In **`PLAYER`**: Select **`Enter PC Cheat Code (Keyboard)`** to type official PC v1.0 cheat codes via the native Switch keyboard (`swkbd`)
- **Handheld Touchscreen**: Tap Pause/Main menus & sliders; drag to pan, 2-finger pinch to zoom, and long-press for waypoints on the Map; tap tabs/items & drag-scroll inside the Debug Menu
- **Options → Controller Setup**: Switch between **`MODERN`** and **`PS2 CLASSIC`** layouts and adjust **`STICK DEADZONE`** (`10% / 14% / 18% / 22%`)
- **Options → Controller Setup → Redefine Controls**: Remap On-Foot and Vehicle buttons separately
- **Options → Controller Setup → Joypad Settings**: Turn on **`GYRO AIMING`** and adjust **`GYRO SENSITIVITY`** / **`GYRO INVERT Y`**
- **`ZL` / `ZR`**: Aim / Lock-On (with 3-triangle NPC health indicator) & Fire *(On-Foot, including scoped weapons)*; Analog Brake/Reverse & Accelerate *(Vehicle)*
- **`L` / `R` / `A` (Vehicle)**: Look Left (`L`), Look Right (`R`), Look Behind (`L + R`), Handbrake (`A`)

---

## 🏗️ Architecture & Building from Source

CarlNX preserves upstream desktop compatibility while isolating Nintendo Switch (`#ifdef __SWITCH__`) code into clean platform layers:
- **Engine & Game Core (`src/Game/`)**: Compiles strictly under `-std=gnu++98` (matching `sa_modern`), including `CarlNXDebugMenu`, `CarlNXWalkman`, and `CarlNXTouch`.
- **HorizonOS C11 Isolation (`port/linux/platform/switch_boot.c`, `switch_saltynx.c`, `switch_diag.c`)**: Isolates `libnx` headers, system/hardware fingerprint queries, `__libnx_exception_handler` crash dumps, `swkbd` PC cheat keyboard (`PortSwitchShowCheatKeyboard()`), `SDL_OpenAudioDevice` `48000 Hz` link-time wrap, `HidVibrationDeviceHandle` HD Rumble, `hidGetTouchScreenStates()` touchscreen polling, and SaltyNX IPC/shared-memory telemetry behind `extern "C"` hooks to avoid C++98/C11 ABI conflicts.
- **Graphics, Streaming, Video & Audio (`port/linux/`)**: SDL2 + Mesa `libdrm_nouveau` OpenGL ES 3.2 (RWMBR with hardened uniform queue reservations & dynamic growth), `pread` + mutex async `cdstream`, OpenAL Soft 1.21.1 (`ALSOFT_CONF`) + Vorbis + `dr_mp3` User Tracks, and pinned MIT `pl_mpeg` (`port/linux/movie/`) for intro playback.
- **Open-Source BYOA Tooling (`tools/installer/`)**: Cross-auditable Python (`CustomTkinter` + `Pillow`) `--onedir` installer (`build_public.ps1`, `version_info.txt`, `v0.8.1`, Tako & Jetpack Downgrader links) and RenderWare `.txd` splash patcher (`carlnx_txd_patcher.py`).

### Cross-Compiling `.nro` with devkitPro (`devkitA64`)
Install **devkitPro** (`switch-dev`, `switch-sdl2`, `switch-mesa`, `switch-openal`, `switch-libvorbis`, `switch-libpng`, `switch-libjpeg-turbo`, `switch-zlib`), then run inside the devkitPro MSYS2 / Linux shell:

```bash
export PKG_CONFIG_LIBDIR=/opt/devkitpro/portlibs/switch/lib/pkgconfig

cmake -G "Unix Makefiles" -S port/linux -B build/switch \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE=/opt/devkitpro/cmake/devkitA64.cmake \
  -DGTASA_PORT_ARCH=aarch64 \
  -DGTASA_PORT_VULKAN=off \
  -DGTASA_PORT_MOVIES=plmpeg \
  -DGTASA_PORT_AUDIO=openal \
  -DGTASA_PORT_USERTRACKS=drmp3 \
  -DCARLNX_BETA_BUILD=ON \
  -DGTASA_NRO_VERSION=0.8.1

cmake --build build/switch --target gta_sa_nro -j$(nproc)
```

Output binary: `build/switch/gta_sa.nro`. See [`CONTRIBUTING.md`](CONTRIBUTING.md) for code style, branch workflow, and PR guidelines.

---

## 🧩 Mod Support FAQ
- **Do manual file-replacement mods work?**
  **Yes.** Skin/vehicle replacements in `models/gta3.img`, texture edits, data tweaks, and custom `.gxt` language packs work when applied directly to your PC v1.0 files before copying to your Switch. *(Heavy modded setups are DWYOR and typically run around 38–45 FPS.)*
- **Are CLEO and ModLoader (`.asi`) supported?**
  **Yes, as an optional EXPERIMENTAL add-on.** Standard Windows x86 `.asi` plugins cannot run on Switch, so the separate [`CarlNX-Mods`](https://github.com/Holymagi/CarlNX-Mods) repository has native ARM64 ports of **Ultimate ASI Loader** (`CarlNX-ASI.nro`), **CLEO5** (sandboxed to the CarlNX directory) and **ModLoader**, developed with **FuraHan**. Since `v0.8.1` the PC installer can set them up (see **Option 1**). Back up your saves first. A package only works with the `gta_sa.nro` and `gta_sa.elf.symbols.txt` of the release it was made for.

---

## 🛡️ Antivirus Notice & SHA-256 Checksums

> [!NOTE]
> **`CarlNX_Installer` False-Positive Info:** Starting in `v0.5.0`, the Windows installer is packaged with **PyInstaller `--onedir --noupx`** inside a clean `.zip` archive with populated PE `FileVersionInfo` metadata and pruned native modules. Because it is an open-source build without a paid code-signing certificate, a couple of aggressive heuristic engines on VirusTotal may still flag `CarlNX_Installer.exe` (earlier `v0.5.0` builds reported **Undetected** on **SentinelOne Static ML** and major antivirus vendors such as `BitDefender`, `CrowdStrike`, `Avast`, `AVG`, `Windows Defender`, and `ClamAV`).
> You can always inspect or run the open-source Python source directly: [`tools/installer/carlnx_installer.py`](tools/installer/carlnx_installer.py) and [`tools/installer/carlnx_txd_patcher.py`](tools/installer/carlnx_txd_patcher.py).

| File (`v0.8.1 BETA`) | Size | SHA-256 |
| :--- | :---: | :--- |
| `CarlNX_v0.8.1_BETA.zip` *(bundle)* | `25.74 MiB` | `ce15a707d2d90f6e595dcab6a5691375d77a1b1944b5d16466af12e34105016c` |
| `CarlNX_Installer_v0.8.1_win64.zip` *(inside bundle)* | `19.08 MiB` | `74e1375c80a8c3466abbc86ed23bdf10d8dc0f5db2fd3cdd94f41d96214fbb51` |
| `CarlNX_Installer.exe` *(inside installer ZIP)* | `3.36 MiB` | `29b50efffe9fbd76f978cabdad0f0579edbf771bd2abde4fa5072e37cbde891b` |
| `gta_sa.nro` *(inside bundle)* | `12.77 MiB` | `c85fb50cc464f137fd0fa674588485a939265b43416a0e0308302beb3c814285` |
| `gta_sa.elf.symbols.txt` *(inside bundle, for mods)* | `2.78 MiB` | `6096ec7edf5d720c5b7cb8c37f2847977e6cb2f933ef2f4724f2a3777b8af8b6` |

---

## 🐞 Known Issues
- Occasional short hitches during rapid teleports or driving fast through San Fierro, caused by Mesa/nouveau texture & buffer uploads (`rq thread:` profiling confirmed shader compiles are `0 ms/0` during driving/teleports) — reduced by the `v0.8.0` upload buffer pool and the `v0.8.1` texture reuse and larger streaming budget.
- Minor off-thread first-buffer audio delay and rare cutscene / post-resume `draws=` spikes monitored across the `v0.8.x` stabilization cycle.
- Blowing up the airliner from the Debug Menu during a flight cutscene can leave the HUD and the Start button locked until another activity (such as the shooting range) resets them.
- `CarlNX-Mods` is experimental: it can crash the game or break a save, and the frame rate can be lower than without mods.

---

## 🛠️ Roadmap

### Active & Upcoming
- **`v0.8.0 BETA` (Controls, Gyro & Vanilla Feature Freeze)**
  - [x] **Custom Button Remapping**: Per-mode On-Foot & Vehicle remapping persisted in `settings.ini` with dynamic Switch prompt icons
  - [x] **Optional Gyro Aiming**: C11 `libnx` six-axis sensor aiming (`HidSixAxisSensorState`, OFF by default) for free-aim & scoped weapons
  - [x] **Core Polish & GLES Upload Buffer Pool**: Real-hardware verified 58–60 FPS pacing across multi-hour Switch V1/V2 sessions, beat-header cache, and `gta_sa.elf.symbols.txt` release artifact for `CarlNX-Mods`
  - [x] **Final Release Sync**: Public GPL-3.0 source/tag sync + raw `gta_sa.nro` (for `GantonLauncher` OTA) & `.symbols.txt` attachment on GitHub Releases
- **`v0.8.1 BETA` (Widescreen Fix, Stability, Community Features & Mod Installer)**
  - [x] **Memory & Streaming Stability Audit**: Larger `CEntryExit` pool (PC v1.0 save format unchanged), streaming budget of up to 128 MB, texture reuse, and a larger GLES upload buffer pool
  - [x] **Proper Widescreen Fix (16:9 HUD & Radar)**: Proportional HUD, radar, weapon icons, and text scaling on Switch 16:9 displays
  - [x] **Mission Selector & Cutscene/Story Character Skins**: Jump directly to storyline missions and expand the safe Skin Changer with dedicated story & cutscene models
  - [x] **Optional `CarlNX-Mods` Installer Integration & OTA Updates**: Roll out opt-in ASI Loader + sandboxed CLEO5 + ModLoader support in the PC GUI Installer (with verified `.symbols.txt` checks) plus raw `.nro` OTA distribution via `GantonLauncher`
  - [x] **Diagnostics & Community Hotfixes**: 5-file log rotation, reduced false missing-file warnings, save-log polish, and post-`v0.8.0` fixes
- **`v0.8.2 BETA` (Frontend Refinements & Clean Shutdown Hardening)**
  - [ ] **Audio Thread Shutdown Hardening**: Dedicated hardware-verified clean audio-thread teardown on exit
  - [ ] **Frontend & Core Stability Polish**: Iterative C++98-safe menu, settings, and streaming reliability refinements
- **`v0.9.0 RC` (Release Candidate 1 — Pre-1.0 Feature Freeze)**
  - [ ] **Pre-1.0 Feature Freeze**: Lock core vanilla behavior ahead of `v1.0.0`
  - [ ] **End-to-End Storyline & Minigame QA Sweep**: Full hardware verification across Switch V1/V2/Lite (stock & OC), radio/Walkman, gyro, Widescreen Fix, and 100% PC v1.0 save compatibility
  - [ ] **Mod Ecosystem ABI Stabilization**: Freeze symbol/header baseline for `CarlNX-Mods` (`CarlNX-ASI.nro`, CLEO5, ModLoader)
- **`v0.9.1 RC` (Release Candidate 2 — Final Pre-Stable Polish)**
  - [ ] **RC Regression & Edge-Case Fixes**: Resolve final issues discovered during `v0.9.0 RC` hardware stress tests
  - [ ] **Final Installer & Release Verification**: End-to-end validation of vanilla + optional `CarlNX-Mods` bundles prior to stable promotion
- **`v1.0.0 Stable` (First Stable Release & Companion Mod Ecosystem)**
  - [ ] **Stable Vanilla `gta_sa.nro` Baseline**: Production-ready native Switch port with 100% PC v1.0 save compatibility
  - [ ] **Official `CarlNX-Mods` Companion Release**: Sandboxed native ARM64 **CLEO5**, **ModLoader**, and **Ultimate ASI Loader** (`CarlNX-ASI.nro`) in collaboration with **FuraHan**
- **`v1.0.1` (CJK / Multi-Language Support)**
  - [ ] UTF-8/GBK support in `CText` + dynamic TTF font atlas (`stb_truetype` / FreeType)
- **`v1.2.0` (PS2 Menu Style)**
  - [ ] Selective C++98-safe backport of **PlayStation 2 Menu Style** + Display Settings layout with safe GXT fallbacks
- **Long-Term Research**
  - [ ] Evaluate **`deko3d`** graphics backend migration, **Opus** User Tracks codec support, & expanded `CarlNX-Mods` tooling

<details>
<summary><b>Completed Releases (v0.2.0 – v0.7.0 BETA)</b></summary>

- [x] **`v0.2.0 BETA`**: New Game crash fix, real Switch boot, atomic 8-slot `sdmc:/` saves, OpenAL Soft + Vorbis audio, `dr_mp3` User Tracks, Joypad lock + Kenney Switch icons, `carlnx.log`
- [x] **`v0.3.0 – v0.3.1 BETA`**: Native `libnx` HD Rumble, stable `cdstream` (`pread` + mutex) baseline, `CAETrackLoader` double-free fix, clean exit to `hbmenu` / HOME Menu
- [x] **`v0.4.0 BETA`**: Bilingual (**EN / ID**) Windows GUI Installer, optional pure-asset **PS2 Visual Effects**, 2-column **Debug & Cheat Menu** (`L3 + R3`), 3-triangle NPC lock-on health indicator, verified GXT localization support, 8+ hour stress-test stability
- [x] **`v0.4.1 BETA`**: Debug Menu input bleed fix, split vehicle `R`/`A` controls with auto-migration, Barbershop/Mod Shop/Wager prompt fixes, scoped weapon firing (`ZL` + `ZR`) & quick-fire audio fix, unified `0.4.1` version & `carlnx.prev.log` rotation, native RenderWare intro splash & sharp 1:1 Community QR via BYOA TXD patcher, and `--noupx` installer with false-report fixes
- [x] **`v0.5.0 BETA`**: Fixed ~2.8s silent interior stall & radio name logs, `alsoft.ini` OpenAL config, `dr_mp3` seek table, 2D radial deadzone & `MODERN`/`PS2 CLASSIC` layout toggle, calibrated analog `ZL`/`ZR`, native C11 **SaltyNX / Status Monitor** overlay support, and `--onedir` `.zip` installer with PE metadata & pruned payload
- [x] **`v0.6.0 BETA`**: 2-column Debug/Cheat Menu overhaul + Ped Spawner & Safe Skin Changer (`RESTORE CJ`), Walkman Mode (on-foot radio) + User Tracks skip & `GetBeatInfo` hardening, native Handheld Touchscreen navigation + hidden PC cursor, `ES2Shader::Select()` render-queue heap overrun fix, local BYO-keys NRO-to-NSP Forwarder guide & legacy binary cleanup
- [x] **`v0.7.0 BETA`**: Core-2 non-blocking diagnostic logging + HW/emulator fingerprint + `__libnx_exception_handler` crash offsets, pinned MIT `pl_mpeg` intro video playback (0 dropped frames), Lowrider 30.0 FPS beat-header cache + `48000 Hz` OpenAL wrap + non-blocking radio retuning + Camera Gallery 142–153 ms readback + sleep filter, native `swkbd` PC cheat input + 17 vehicle cheats + `SPAWNER` tab (`46` verified IDs), and `v0.7.0` public installer (**Tako**, **Jetpack Downgrader**, anti-scam splash)

</details>

---

## 🐛 Bug Reporting
When opening an issue for crashes, freezes, or audio bugs, please include:
1. Switch firmware / Atmosphere version, microSD card details, and clock profile (stock vs. OC).
2. Clear steps to reproduce the issue.
3. Your `carlnx.log` (and `carlnx.prev.log` + Atmosphère crash report if it crashed) from `sdmc:/switch/CarlNX/user/`, plus `carlnx_install.log` from `sdmc:/switch/CarlNX/`.

---

## 🤝 Community, Support & Credits

We welcome **real-hardware Beta Testers** and **C++ / Switch Homebrew Developers**! Please read [`CONTRIBUTING.md`](CONTRIBUTING.md) before opening a Pull Request.

- **Companion OTA Hub (`GantonLauncher`)**: [https://github.com/Holymagi/GantonLauncher](https://github.com/Holymagi/GantonLauncher)
- **Discord** *(Ganton Project / NS3DX+ / CarlNX)*: [https://discord.gg/zmZqHVWUhZ](https://discord.gg/zmZqHVWUhZ)
- **WhatsApp Group**: [https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H](https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H)
- **WhatsApp Channel**: [https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L](https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L)
- **Optional Donation (Tako)**: [https://tako.id/hananookleafproject/gift](https://tako.id/hananookleafproject/gift) — supports **Indonesia & International** payments (Cards, QRIS, e-wallets) *(100% optional — CarlNX will always remain completely free and open-source)*

### Credits
- **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** — Upstream matching C++ decompilation of GTA: San Andreas PC v1.0
- **devkitPro / libnx** — Nintendo Switch homebrew toolchain
- **OpenAL Soft** — Audio playback backend
- **[pl_mpeg](https://github.com/phoboslab/pl_mpeg) (Dominic Szablewski)** — Single-header MIT MPEG-1/MP2 decoder for boot intro videos
- **[MasaGratoR](https://github.com/masagrator)** — SaltyNX & Status Monitor Overlay protocol
- **[Kenney](https://kenney.nl/assets/input-prompts)** — Nintendo Switch input prompt icons (`CC0`)
- **dr_mp3 (mackron)** — Single-header MP3 decoder for User Tracks
- **[Jetpack Downgrader](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases)** — Open-source patch-based PC v1.0 downgrader recommended inside the installer (external link, not bundled)
- **Optional PS2 Visual Effects Assets** (`timecyc.dat`, `SEABED.IPL`, `effects.fxp`, `effectsPC.txd`) — restore the look of the PS2 version. `SEABED.IPL` comes from *PS2 Timecyc & Seabed* by **Kevin**. Know who shared one of the other files? Please open an issue so we can credit them
- **Kishishako Magi / Holymagi (MoeDev / Project Ganton)** — Lead developer, Nintendo Switch port & maintenance
- **[FuraHan](https://github.com/FuraHan) (NS3DX+)** — Co-developer & beta testing (GInput, diagnostic logging reference via `Fura3DXPlus`, **`CarlNX-Mods`** ARM64 ASI Loader / CLEO5 / ModLoader port)
- **Beta Testers & Community** — **Poro**, **Makiii**, **wwwwwe4331**, **Young Fellas**, **Rain (`rainftp`)**, **multifucctional**, **TwinFauza**, **StevensND** (SaltyNX homebrew overlay reference), **Maulana Alif Ramadhan** (Indonesian GXT mod tested on CarlNX), and the Ganton Project / NS3DX+ / CarlNX community
- **Claude** — AI Contributor (porting, architecture, root-cause debugging & code assistance)
- **Gemini** — AI Contributor (debugging, telemetry log analysis, release planning & documentation)

---

## 📄 License

- **CarlNX (Project Ganton)** Nintendo Switch platform layer (`port/linux/`), build scripts, BYOA installer tools (`tools/installer/`), and documentation:
  **Copyright © 2026 Kishishako Magi / Holymagi (Project Ganton)**
- **Upstream Engine Base (`sa_modern`)**:
  Built upon **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** and its contributors.

All original source code and tooling in this repository are free software licensed under the **GNU General Public License v3.0 or later (`GPL-3.0-or-later`)** — see the [LICENSE](LICENSE) file for the full text.

This license does **not** cover, and grants no rights to:
- **Grand Theft Auto: San Andreas**: All original game executables, data, audio, and assets belong to Rockstar Games and Take-Two Interactive. Zero copyrighted game files or ROMs are included in this repository — **strictly BYOA**.
- **Third-party libraries, tools & assets**: Libraries in `thirdparty/` and `port/linux/movie/` (`zlib`, `libpng`, `libjpeg`, `dr_mp3`, `pl_mpeg`, etc.), `devkitPro`/`libnx`, `OpenAL Soft`, **Kenney** Switch input icons (`CC0`), and externally linked tools (such as **Jetpack Downgrader**) remain under their respective licenses.

