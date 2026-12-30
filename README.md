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
  <a href="https://github.com/Holymagi/CarlNX/releases/tag/v0.9.1">
    <img src="https://img.shields.io/badge/Release-v0.9.1%20BETA-brightgreen?style=for-the-badge&logo=github" alt="v0.9.1 BETA">
  </a>
  <a href="https://github.com/Holymagi/GantonLauncher/releases">
    <img src="https://img.shields.io/badge/OTA%20Updater-GantonLauncher-0070D1?style=for-the-badge&logo=nintendoswitch&logoColor=white" alt="GantonLauncher">
  </a>
  <a href="readme-dump.md">
    <img src="https://img.shields.io/badge/Guide-Dump%20GTA%20SA%20PC%20v1.0-2EA44F?style=for-the-badge&logo=readthedocs&logoColor=white" alt="How to Dump GTA SA PC v1.0">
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
  <a href="readme-dump.md">Dump Guide</a> •
  <a href="#-download--setup">Download & Setup</a> •
  <a href="#-current-status-v091-beta">Status</a> •
  <a href="#%EF%B8%8F-architecture--building-from-source">Build from Source</a> •
  <a href="#-mod-support-faq">Mod FAQ</a> •
  <a href="#%EF%B8%8F-antivirus-notice--sha-256-checksums">SHA-256</a> •
  <a href="#%EF%B8%8F-roadmap">Roadmap</a> •
  <a href="#-community-support--credits">Credits</a> •
  <a href="#-license">License</a>
</p>

</div>

---

> [!WARNING]
> **Disclaimer, BYOA & Anti-Piracy Policy**
> - **100% FREE, Non-Commercial & Open-Source (`GPL-3.0-or-later`):** Never pay for CarlNX or redistribute it behind paywalls/shortlinks.
> - **Strictly BYOA (Bring Your Own Assets):** Zero copyrighted game data files from Rockstar Games / Take-Two Interactive, game executables, `.nsp` packages, or `prod.keys` are included in this repository or in the `v0.9.1 BETA` release files. You must supply your own legally obtained **GTA: San Andreas PC v1.0** files.
> - **Support Scope:** Troubleshooting support is only provided for verified clean PC v1.0 installations. Pirated or heavily modded copies are **DWYOR** (Do With Your Own Risk).
> - *"NX"* refers strictly to **Nintendo Switch** (Nintendo's codename for the console) and is not affiliated with any other group.

> [!IMPORTANT]
> **Title Takeover Required:** Always hold **`R`** while launching an installed Switch title to enter Homebrew Menu with **Full RAM access**. **Applet Mode (Album) is NOT supported.**

---

## ✨ Highlights (`v0.9.1 BETA`)

### What's New in `v0.9.1 BETA`
- **Smoother Gameplay:** 85 common shaders are now made behind the loading screen instead of mid-game, and the ones you run into later are remembered for the next start (`user/carlnx_shaders.txt`). Small textures are kept ready in advance, and the 30 FPS lock no longer jumps above 30 after a stutter.
- **Experimental Upscalers (OFF by default):** `Debug Menu → SETTINGS → Upscaler / Sharpening` offers **SGSR v1** and **FSR 1.0** (3D scene at 67%, then upscaled) and **AMD CAS** (sharpening only). HUD, menus, and text always stay at full resolution. In one benchmark run on a Switch V2 (handheld, game at 1080p, overclocked), SGSR v1 raised Gant Bridge from `42.7` to `60.0 FPS`; places limited by the CPU gain less.
- **Arcade-Style Boot Check:** Shows your console, firmware, game files, and sound output at every start. It continues after 10 seconds, or press `A` / `+` to skip. `L3 + R3` opens a sound test. If game files are missing, a caution screen lists them and beeps.
- **Better Benchmark Reports:** Time per frame for the game, render thread, and GPU, what limits the frame rate, each long stutter with its cause, and the upscaler in use.

### From `v0.9.0 RC`
- **Controller Setup UI & Auto-Detect:** Redesigned visual controller diagrams for **Joy-Con (Handheld / Dual)** and **Pro Controller** with dynamic callouts for both **`MODERN`** and **`PS2 CLASSIC`** layouts. Live **`AUTO`** detection updates diagrams and sub-menu labels (`JOY-CON SETTINGS` / `PRO CON SETTINGS`) on hot-swap, with left-stick inversion consolidated into `INVERT LEFT STICK` (`OFF / X / Y / BOTH`).
- **Native `libnx` HD Rumble Overhaul:** Upgraded to dual-band (`low` + `high` frequency) HD Rumble with smooth per-frame attack–decay envelopes, per-controller amplitude soft-caps, distinct profiles per weapon/event (light & heavy firearms, melee, collisions, explosions, trains, subtle vehicle engine), **Stereo L/R** directional panning, **`VIBRATION STRENGTH`** (`LOW 50%` / `NORMAL 75%` / `STRONG 100%`) with instant test pulses, and automatic anti-stuck shutoff on Pause, HOME/Sleep, and controller hot-swap.
- **Freecam Photo & Video Mode:** Includes **Tripod / Control CJ Mode (`MINUS`)** with optional **Track CJ (`R3`)**, **24 vanilla BYOA CJ poses** with frame scrub/freeze (`L + D-pad ↑/↓`) and heading rotation even while frozen (`L + D-pad ←/→`), Zoom/FOV (`D-pad ↑/↓`), camera roll (`R + D-pad ←/→`), **Time Scale** (`1.0x / 0.5x / 0.25x / Freeze`), **Clean HUD (`Y`)**, and full state/save-safety guards (automatically exits before saving so slow-mo never leaks into `GTASAsf*.b`).
- **Benchmark Mode (5 Passes):** Located under `Debug Menu → SETTINGS → Run Benchmark (5 Passes)`. Runs 5 deterministic passes (Grove Street, Vinewood, Downtown LS, Gant Bridge Rain/Fog, Las Venturas Strip Night) with scene warmup, a **GTA V-style 3-zone overlay** (exit hint `B`, live segmented FPS bar, `AVG / 1% Low / ms`, dynamic Streaming RAM bar), **read-only hardware telemetry** (Switch model `V1 Erista / V2 Mariko / Lite / OLED` or Emulator, HOS version, live CPU/GPU/RAM clocks via `GetClockRate` only — never touches `sys-clk`), full results summary table, auto-export to `sdmc:/switch/CarlNX/carlnx_benchmark.txt`, and Anti-"Blue Hell" restoration.

### From `v0.8.1 BETA` & `v0.8.0 BETA`
- **Proper 16:9 Widescreen:** HUD, radar, menu text, and pause map retain their proportional 4:3 geometry on 16:9 screens (`WIDESCREEN` ON by default).
- **Expanded Debug Menu (`L3 + R3`):** 101 story missions, 31 story character skins, interiors, 35 teleport spots, real-time console clock sync, and `Cancel Mission`.
- **Custom Button Remapping & Optional Gyro Aiming:** Per-mode On-Foot & Vehicle remaps for `MODERN` and `PS2 CLASSIC` saved in `settings.ini`, plus six-axis motion aiming for free-aim & scoped weapons (OFF by default).
- **Smoother Streaming & Faster Quit:** Dynamic streaming budget up to 128 MB, Mesa texture/upload buffer reuse, sub-second exit to HOME Menu, missing-file diagnostic screen, and 5-file log rotation.
- **Optional Mod Support (`CarlNX-Mods` — EXPERIMENTAL):** Opt-in ARM64 ASI Loader, sandboxed CLEO5, and ModLoader in the `v0.8.1` PC GUI Installer (off by default).

### Companion Hub & Proven Foundation
- **OTA Updates Without a PC ([`GantonLauncher`](https://github.com/Holymagi/GantonLauncher)):** Open-source Switch homebrew launcher & SHA-256 verified auto-updater for Project Ganton releases. Update `gta_sa.nro` directly over Wi-Fi with atomic swaps & automatic rollback — strictly BYOA.
- **Boot Intro Videos & Audio Hardening:** Native MIT [**`pl_mpeg`**](https://github.com/phoboslab/pl_mpeg) MPEG-1/MP2 playback (`0` dropped frames on Switch V2 stock clocks), `48000 Hz` OpenAL Soft output, non-blocking radio retuning, Lowrider locked `30.0 FPS` beat-header cache, Walkman Mode (on-foot radio), and `dr_mp3` User Tracks.
- **Native Handheld Touchscreen & Native PC Cheat Keyboard:** `hidGetTouchScreenStates()` navigation for menus/map/Debug Menu, plus C11 `libnx` `swkbd` entry for official PC v1.0 cheat codes.
- **Core Diagnostics & Forwarder Guide:** Core-2 non-blocking 64 KB RAM logger, `__libnx_exception_handler` crash dumps (`addr2line` offsets), optional SaltyNX telemetry, **Kenney CC0** Switch icons, and local BYO-keys NRO-to-NSP guide ([`docs/nro-to-nsp-forwarder.md`](docs/nro-to-nsp-forwarder.md)).

---

## 📊 Current Status (`v0.9.1 BETA`)

| Component | Status | Details |
| :--- | :---: | :--- |
| **Boot & Display** | ✅ | Boots cleanly via Title Takeover; auto-scales **720p Handheld / 1080p Docked**; proportional 16:9 Widescreen HUD/radar/map; native RenderWare intro splashes |
| **Intro Videos (`Logo.mpg` / `GTAtitles.mpg`)** | ✅ | Native playback via pinned MIT `pl_mpeg` (0 dropped frames on Switch V2 stock clocks; BYOA fallback if omitted) |
| **In-Game / Free Roam & Minigames** | ✅ | Stable `cdstream` (`pread` + mutex); **58–60 FPS** (light OC) / **46–52 FPS avg** (stock); Lowrider minigame locked **30.0 FPS**; Camera Gallery **142–153 ms** |
| **Audio (SFX, Dialogue & Radio)** | ✅ | **OpenAL Soft 1.21.1** + **Vorbis** using PC v1.0 `audio/`; native **`48000 Hz`** output; non-blocking radio retuning (`openal main=0 ms`) & silent interior stalls fixed |
| **Walkman Mode & User Tracks** | ✅ | On-foot radio (`AUDIO` tab in Debug Menu) + `.mp3` (`dr_mp3` + seek table), `.ogg`, `.wav` in `user/User Tracks/` |
| **Controls, UI, Gyro & HD Rumble** | ✅ | Visual **Controller Setup UI** with **AUTO** Joy-Con/ProCon detection, **`MODERN` / `PS2 CLASSIC`**, per-mode remapping, optional **Gyro Aiming**, and dual-band **Stereo L/R HD Rumble** (`VIBRATION STRENGTH`) |
| **Freecam Photo & Video Mode** | ✅ | Tripod / Control CJ (`MINUS`), Track CJ (`R3`), **24 vanilla CJ poses**, frame scrub/freeze, zoom/roll, Time Scale (`1.0x–Freeze`), Clean HUD (`Y`), and save-safety guards |
| **Benchmark Mode & Telemetry** | ✅ | 5-pass GTA V-style benchmark (`Debug Menu → SETTINGS`), live FPS/RAM bars, read-only Switch model / HOS / CPU-GPU-RAM clock telemetry, auto-saved `carlnx_benchmark.txt` |
| **Boot Check Screen** | ✅ | Arcade-style check at every start (10 s, `A` / `+` to skip), sound test (`L3 + R3`), and a caution screen with a beep if game files are missing |
| **Upscaler / Sharpening** | 🧪 | **EXPERIMENTAL**, off by default (`Debug Menu → SETTINGS`): **SGSR v1**, **FSR 1.0**, **AMD CAS**; native-resolution HUD. Tested in Handheld on Switch V2, not in Docked yet |
| **Handheld Touchscreen** | ✅ | Native C11 `libnx` touch for Pause/Main menus, Map (pan/pinch/waypoint) & Debug Menu; hidden PC cursor; no-op in gameplay & Docked |
| **Debug, Cheat, Skin & Spawner Menu** | ✅ | Press **`L3 + R3`** — 2-column overlay, native `swkbd` PC cheat input, 17 vehicle cheats + Jetpack, **Quick Spawner** (`46` IDs), **Ped Spawner & Skin Changer** (31 story skins + `RESTORE CJ`), **Mission Selector** (101), **Interiors**, & 35 teleports |
| **Save / Load & Overwrite** | ✅ | Atomic `sdmc:/` saves — all **8 PC v1.0 slots** (`GTASAsf1..8.b`) & `settings.ini` (100% PC v1.0 compatible) |
| **SaltyNX / Status Monitor** | ✅ | Live FPS & resolution (`720p`/`1080p`) directly from `gta_sa.nro` (requires SaltyNX ≥ 0.7.0 and `SaltyNXOverlay=1` in `settings.ini`; off by default) |
| **Diagnostic Logger & Crash Reports** | ✅ | Non-blocking core-2 64 KB logger (`user/carlnx.log`, 5-file rotation), HW/emulator fingerprint, sleep filter & `__libnx_exception_handler` `addr2line` offsets |
| **PC GUI Installer (`v0.8.1`)** | ✅ | Remains at **`v0.8.1`** (EN/ID Windows `--onedir` `.zip`, PC v1.0 & 16-stream checks, **Tako**, **Jetpack Downgrader**, anti-scam `loadscs.txd` patcher). After installing, replace `gta_sa.nro` with **`v0.9.1 BETA`** |
| **OTA Auto-Updater (`GantonLauncher`)** | ✅ | Companion native Switch hub ([`Holymagi/GantonLauncher`](https://github.com/Holymagi/GantonLauncher)) for PC-less, SHA-256 verified `.nro` updates over Wi-Fi |
| **Manual Mods & GXT** | ✅ | Direct file-replacement mods (`gta3.img`, textures, data, `.gxt`) supported |
| **CLEO & ModLoader (`CarlNX-Mods`)** | 🧪 | **EXPERIMENTAL**, optional, off by default. Separate [`CarlNX-Mods`](https://github.com/Holymagi/CarlNX-Mods) package (ARM64 ASI Loader `CarlNX-ASI.nro`, sandboxed `CLEO5` & `ModLoader` with **FuraHan**); vanilla `gta_sa.nro` stays clean |

---

## 🚀 Download & Setup

> [!TIP]
> **New to dumping GTA: San Andreas PC files?** Follow our step-by-step beginner guide covering **Retail DVD / CD**, **Steam**, and **Rockstar Games Launcher (RGL)**:
>
> [![How to Dump GTA SA PC v1.0](https://img.shields.io/badge/Beginner%20Guide-How%20to%20Dump%20GTA%20SA%20PC%20v1.0%20(DVD%20%7C%20Steam%20%7C%20RGL)-2EA44F?style=for-the-badge&logo=readthedocs&logoColor=white)](readme-dump.md)
>
> Also available in: [🇬🇧 English](readme-dump.md) • [🇮🇩 Bahasa Indonesia](readme-dump_ID.md) • [🇨🇳 中文](readme-dump_ZH.md) • [🇷🇺 Русский](readme-dump_RU.md)

### Requirements
- Nintendo Switch running **Atmosphere CFW**
- Original **GTA: San Andreas PC v1.0** game files (including all 16 `audio/streams` files; the `audio` folder alone is `>= 2.4 GB`)
  - *Have a licensed 1.01, 2.0 DVD, Steam, or Rockstar Games Launcher PC copy?* Follow [**`readme-dump.md`**](readme-dump.md) using the open-source patch-based [**Jetpack Downgrader**](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases) (also linked inside the installer).
- **Recommended Storage:** **A2-rated microSD** formatted as **FAT32** for optimal random-read streaming speed and HorizonOS stability.
- *(Optional)* **SaltyNX ≥ 0.7.0** + Status Monitor Overlay / Ultrahand for live FPS & resolution telemetry (set `SaltyNXOverlay=1` in `settings.ini`).
- Official releases distribute **`.nro` only** (firmware-independent, no keygen lock). For a HOME Menu shortcut, follow [`docs/nro-to-nsp-forwarder.md`](docs/nro-to-nsp-forwarder.md).

### Option 1: Upgrading Existing Installations (`v0.9.1 BETA` — `.nro` Only)
1. Download **`gta_sa.nro`** from the [**`v0.9.1 BETA` GitHub Release**](https://github.com/Holymagi/CarlNX/releases/tag/v0.9.1).
2. Copy and overwrite `sdmc:/switch/CarlNX/gta_sa.nro` on your microSD card (your game assets, `settings.ini`, and `GTASAsf1..8.b` saves remain untouched).
3. Launch **CarlNX** via **Title Takeover** (hold `R` on an installed title).

### Option 2: First-Time Setup via PC GUI Installer (Windows)
> The PC GUI Installer remains at **`v0.8.1`** — no installer rebuild was required for `v0.9.1 BETA`.
> **Linux (x86-64):** [`tools/installer/build_linux.sh`](tools/installer/build_linux.sh) builds the same installer as an `.AppImage` and a `.tar.gz` (needs `podman` or `docker`).
1. Download **`CarlNX_v0.8.1_BETA.zip`** from the [`v0.8.1` release](https://github.com/Holymagi/CarlNX/releases) and extract **`CarlNX_Installer_v0.8.1_win64.zip`** (keep `_internal/` alongside `CarlNX_Installer.exe`).
2. Run **`CarlNX_Installer.exe`** (live **EN / ID** toggle), select your clean **GTA: San Andreas PC v1.0** folder and target `sdmc:/switch/CarlNX/` folder (optionally add MP3 User Tracks).
  - *Note:* The installer patches the copied `models/txd/loadscs.txd` on your SD card with the CarlNX intro watermark, anti-scam notice, and Community QR (your original PC files are never modified).
3. Download **`gta_sa.nro`** from [**`v0.9.1 BETA`**](https://github.com/Holymagi/CarlNX/releases/tag/v0.9.1) and overwrite `sdmc:/switch/CarlNX/gta_sa.nro`.
4. Launch **CarlNX** via **Title Takeover**!

### Option 3: Update Directly on Switch Without a PC (`GantonLauncher`)
Once your PC v1.0 assets are on your microSD card, update `gta_sa.nro` over Wi-Fi:
1. Download **`GantonLauncher.nro`** from [**Holymagi/GantonLauncher Releases**](https://github.com/Holymagi/GantonLauncher/releases) and place it at `sdmc:/switch/GantonLauncher/GantonLauncher.nro`.
2. Launch **GantonLauncher** via **Title Takeover (Full RAM)**, connect to Wi-Fi, and press **`X` (CHECK UPDATE)** to download and apply SHA-256 verified binary updates safely.

<details>
<summary><b>Option 4: Manual Folder Structure (Click to expand)</b></summary>

```text
sdmc:/switch/CarlNX/
├── gta_sa.nro               # CarlNX v0.9.1 BETA homebrew binary
├── anim/                    # [Required] From PC v1.0
├── audio/                   # [Required] CONFIG, SFX, streams from PC v1.0
├── data/                    # [Required] From PC v1.0
├── models/                  # [Required] From PC v1.0
├── movies/                  # [Optional] Logo.mpg & GTAtitles.mpg from PC v1.0 (native pl_mpeg playback)
├── text/                    # [Required] From PC v1.0 (GXT language mods go here)
├── carlnx_install.log       # Generated by CarlNX Installer
├── carlnx_benchmark.txt     # Auto-saved 5-pass Benchmark Mode report
└── user/
    ├── Gallery/             # In-game camera photos
    ├── User Tracks/         # Custom .mp3 / .ogg / .wav music
    ├── alsoft.ini           # Auto-created OpenAL Soft config
    ├── settings.ini         # Auto-generated (Controls, Deadzone, HD Rumble, SaltyNX, Walkman, Debug Menu)
    ├── carlnx.log           # Non-blocking runtime diagnostic log (rotation: carlnx.prev.log .. prev4.log)
    ├── carlnx_shaders.txt   # Auto-saved list of shaders to prepare at the next start
    └── GTASAsf1..8.b        # Savegame slots (PC v1.0 compatible)
```

</details>

### Quick Controls
- **`L3 + R3`**: Open / Close 2-column **Debug, Cheat, Skin, Walkman (`AUDIO`), Freecam & Benchmark Menu**
  - **`SETTINGS → Run Benchmark (5 Passes)`**: Launch the standardized 5-pass GTA V-style benchmark (`B` to abort cleanly)
  - **`SETTINGS → Upscaler / Sharpening`**: `OFF` / `AMD CAS` / `SGSR v1` / `FSR 1.0` (experimental)
  - **`PLAYER → Enter PC Cheat Code (Keyboard)`**: Type official PC v1.0 cheat codes via native Switch `swkbd`
- **Freecam Photo & Video Mode** *(via Debug Menu → `FREECAM`)*:
  - **`MINUS`**: Toggle **Camera Mode ↔ Control CJ (Tripod)** (`R3` toggles **Track CJ** in Tripod mode)
  - **`X`**: Cycle **Time Scale** (`1.0x → 0.5x → 0.25x → Freeze`) | **`Y`**: Toggle **Clean HUD**
  - **`D-pad ←/→`**: Cycle 24 CJ poses | **`D-pad ↑/↓`**: Zoom (FOV) | **`L + D-pad ←/→`**: Rotate CJ | **`L + D-pad ↑/↓`**: Scrub pose frame | **`R + D-pad ←/→`**: Camera Roll | **`R + D-pad ↑/↓`**: Pause/Loop pose & Reset zoom/roll
- **Options → Controller Setup**: Visual **Joy-Con / ProCon** diagrams (`AUTO` detect), **`MODERN` / `PS2 CLASSIC`**, **`VIBRATION STRENGTH`**, **`STICK DEADZONE`**, **`INVERT LEFT STICK`**, **`Redefine Controls`**, and **`GYRO AIMING`**.
- **Handheld Touchscreen**: Tap Pause/Main menus & sliders; drag to pan, 2-finger pinch to zoom, and long-press for waypoints on the Map; tap & drag-scroll inside the Debug Menu.
- **`ZL` / `ZR`**: Aim / Lock-On (3-triangle NPC health indicator) & Fire *(On-Foot, including scoped weapons)*; Analog Brake/Reverse & Accelerate *(Vehicle)*.
- **`L` / `R` / `A` (Vehicle)**: Look Left (`L`), Look Right (`R`), Look Behind (`L + R`), Handbrake (`A`).

---

## 🏗️ Architecture & Building from Source

CarlNX preserves upstream desktop compatibility while isolating Nintendo Switch (`#ifdef __SWITCH__`) code into clean platform layers:
- **Engine & Game Core (`src/Game/`)**: Compiles strictly under `-std=gnu++98` (matching `sa_modern`), including `CarlNXDebugMenu`, `CarlNXWalkman`, `CarlNXTouch`, `CarlNXPose`, and `CarlNXBenchmark`.
- **HorizonOS C11 Isolation (`port/linux/platform/switch_boot.c`, `switch_pcb.c`, `switch_saltynx.c`, `switch_diag.c`)**: Isolates `libnx` headers, system/hardware fingerprint & read-only `clkrst`/HOS queries, `__libnx_exception_handler` crash dumps, `swkbd` PC cheat keyboard, `SDL_OpenAudioDevice` `48000 Hz` link-time wrap, dual-band `HidVibrationDeviceHandle` HD Rumble, `hidGetTouchScreenStates()` touchscreen polling, and SaltyNX telemetry behind `extern "C"` hooks to avoid C++98/C11 ABI conflicts.
- **Graphics, Streaming, Video & Audio (`port/linux/`)**: SDL2 + Mesa `libdrm_nouveau` OpenGL ES 3.2 (RWMBR with hardened uniform queue reservations & upload buffer pool), `pread` + mutex async `cdstream`, OpenAL Soft 1.21.1 (`ALSOFT_CONF`) + Vorbis + `dr_mp3` User Tracks, and pinned MIT `pl_mpeg` (`port/linux/movie/`).
- **Open-Source BYOA Tooling (`tools/installer/`)**: Cross-auditable Python (`CustomTkinter` + `Pillow`) `--onedir` installer and RenderWare `.txd` splash patcher (`carlnx_txd_patcher.py`).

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
  -DGTASA_NRO_VERSION=1.0.0-rc2

cmake --build build/switch --target gta_sa_nro -j$(nproc)
```

Output binary: `build/switch/gta_sa.nro`. See [`CONTRIBUTING.md`](CONTRIBUTING.md) for code style, branch workflow, and PR guidelines.

---

## 🧩 Mod Support FAQ
- **Do manual file-replacement mods work?**
  **Yes.** Skin/vehicle replacements in `models/gta3.img`, texture edits, data tweaks, and custom `.gxt` language packs work when applied directly to your PC v1.0 files before copying to your Switch. *(Heavy modded setups are DWYOR and typically run around 38–45 FPS.)*
- **Are CLEO and ModLoader (`.asi`) supported?**
  **In active development / EXPERIMENTAL.** Standard Windows x86 `.asi` plugins cannot run natively on Switch; the separate [`CarlNX-Mods`](https://github.com/Holymagi/CarlNX-Mods) repository provides native ARM64 ports of **Ultimate ASI Loader** (`CarlNX-ASI.nro`), sandboxed **CLEO5**, and **ModLoader** in collaboration with **FuraHan**. A mod package must match the exact `gta_sa.nro` and `gta_sa.elf.symbols.txt` release it was built for — always back up your saves first.

---

## 🛡️ Antivirus Notice & SHA-256 Checksums

### `v0.9.1 BETA` Binary (Current Release)
| File (`v0.9.1 BETA`) | Size | SHA-256 |
| :--- | :---: | :--- |
| `gta_sa.nro` | `12.99 MiB` (`13,622,385` bytes) | `a7c5e079ae1bdf52c1457d0310355b8328feffe2cad1089a8ac042132bd6cd4d` |
| `gta_sa.elf.symbols.txt` *(for crash reports & mods, not needed to play)* | `2.80 MiB` (`2,941,059` bytes) | `683779fb757cae584b02fcb9c17a6c95d9517c12c5ffb50eee29f1852a3d197f` |

<details>
<summary><b>v0.8.1 BETA PC GUI Installer Checksums & Antivirus Notice (Click to expand)</b></summary>

> [!NOTE]
> **`CarlNX_Installer` False-Positive Info:** The Windows installer is packaged with **PyInstaller `--onedir --noupx`** inside a clean `.zip` archive with populated PE `FileVersionInfo` metadata. Because it is an open-source build without a paid code-signing certificate, a couple of heuristic engines on VirusTotal may still flag `CarlNX_Installer.exe` (reported **Undetected** on SentinelOne Static ML, BitDefender, CrowdStrike, Avast, AVG, Windows Defender, and ClamAV). You can always inspect or run the Python source directly: [`tools/installer/carlnx_installer.py`](tools/installer/carlnx_installer.py).

| File (`v0.8.1 BETA`) | Size | SHA-256 |
| :--- | :---: | :--- |
| `CarlNX_v0.8.1_BETA.zip` *(bundle)* | `21.98 MiB` | `876af8862d256cc8588f73f7ea271c4ca3419f00aadd3c77a210ab758308ada3` |
| `CarlNX_Installer_v0.8.1_win64.zip` *(inside bundle)* | `15.53 MiB` | `c8bc40bd0c40f0950d0fe6ea80789f7efa04cbb3671e7fe7f0439238fc233948` |
| `CarlNX_Installer.exe` *(inside installer ZIP)* | `3.36 MiB` | `1bbccceb4ae53cf48f8e878eb18ec9b0db78a8ddc9bc82d1db9d66b2fbacf5f1` |
| `gta_sa.nro` *(v0.8.1)* | `12.77 MiB` | `c85fb50cc464f137fd0fa674588485a939265b43416a0e0308302beb3c814285` |
| `gta_sa.elf.symbols.txt` *(v0.8.1, for mods)* | `2.78 MiB` | `6096ec7edf5d720c5b7cb8c37f2847977e6cb2f933ef2f4724f2a3777b8af8b6` |

</details>

---

## 🐞 Known Issues
- Occasional short hitches during rapid teleports or driving fast through San Fierro, caused by Mesa/nouveau texture & buffer uploads (reduced by the upload buffer pool, texture reuse, and 128 MB streaming budget).
- In Freecam Tripod mode, Sniper, RPG, and Camera weapons require first-person view and cannot be fired while tripod-locked; distant world detail naturally drops if CJ moves far from the camera.
- Blowing up the airliner from the Debug Menu during a flight cutscene can leave the HUD and Start button locked until another activity resets them.
- The experimental upscalers have not been tested in Docked mode yet, including docking or undocking while one is on. If one causes trouble, set `DbgUpscaler=0` in `settings.ini`.
- `CarlNX-Mods` is experimental and requires matching release symbols.

---

## 🛠️ Roadmap

### Active & Upcoming
- **`v0.9.1 BETA` (Smoother Gameplay, Boot Check & Experimental Upscalers) — Last Feature Update Before `v1.0.0`**
  - [x] **Shader & Texture Preparation**: 85 built-in shaders, a per-player shader list, and a stock of small textures against stutters
  - [x] **Arcade-Style Boot Check**: Console and game file check, sound test, and missing-file caution screen with a beep
  - [x] **Experimental Upscalers (OFF by default)**: AMD CAS, SGSR v1, and FSR 1.0 in the Debug Menu *(Frame Generation intentionally skipped due to Tegra X1 hardware limits)*
  - [x] **Feature Freeze**: Only bug fixes from here to `v1.0.0`
- **`v1.0.0 RC1 – RC3` (Release Candidates)**
  - [ ] **Two Small Options (in testing)**: `VSYNC` in `Options → Display → Advanced`, and `Upscaler Mode` (QUALITY 67% / BALANCED 59% / PERF 50% / ULTRA 33%) for SGSR v1 and FSR 1.0 in the Debug Menu
  - [ ] **Full Hardware Stress & QA Sweep**: Long-session testing across Switch V1/V2/Lite/OLED, 100% PC v1.0 save compatibility, storyline missions, minigames, and sleep/wake stability
  - [ ] **Critical Blocker Fixes Only**: Clean stabilization passes without architectural changes
- **`v1.0.0 Stable` (First Stable Release)**
  - [ ] **Production-Ready Native Switch Port**: Final stable `gta_sa.nro` baseline + BYOA installer & Launch Trailer
  - [ ] **Official `CarlNX-Mods` Companion Ecosystem**: Sandboxed native ARM64 **CLEO5**, **ModLoader**, and **Ultimate ASI Loader** (`CarlNX-ASI.nro`) in collaboration with **FuraHan**
- **Post-`v1.0.0` (`v1.0.1` / `v1.2.0` & Long-Term)**
  - [ ] **`v1.0.1`**: CJK / Multi-Language UTF-8/GBK support in `CText` + dynamic TTF font atlas (`stb_truetype` / FreeType)
  - [ ] **`v1.2.0`**: Full C++98-safe **PlayStation 2 Menu Style** & Display Settings layout with GXT fallbacks
  - [ ] **Long-Term Research**: Evaluate **`deko3d`** graphics backend migration, **Opus** User Tracks codec, & expanded `CarlNX-Mods` tooling

<details>
<summary><b>Completed Releases (v0.2.0 – v0.9.0 RC)</b></summary>

- [x] **`v0.9.0 RC`**: Controller Setup UI with auto-detect, dual-band & Stereo L/R HD Rumble (`VIBRATION STRENGTH`), Freecam Photo & Video Mode (24 vanilla CJ poses), and 5-pass Benchmark Mode with read-only telemetry
- [x] **`v0.8.1 BETA`**: Proper 16:9 Widescreen Fix, expanded Debug Menu (101 missions, 31 story skins, interiors, 35 teleports, Freecam), 128 MB streaming & texture reuse, sub-second quit, missing-file screen, 5-file log rotation, and optional `CarlNX-Mods` PC installer support
- [x] **`v0.8.0 BETA`**: Per-mode On-Foot & Vehicle button remapping, optional `libnx` six-axis Gyro Aiming, Mesa 64 KB texture upload buffer pool, controller disconnect/pause & lifecycle hardening
- [x] **`v0.7.0 BETA`**: Core-2 non-blocking diagnostic logging + HW/emulator fingerprint + `__libnx_exception_handler` crash offsets, pinned MIT `pl_mpeg` intro video playback (0 dropped frames), Lowrider 30.0 FPS beat-header cache + `48000 Hz` OpenAL wrap + non-blocking radio retuning + Camera Gallery 142–153 ms readback, native `swkbd` PC cheat input + 17 vehicle cheats + `SPAWNER` tab (`46` IDs), and `v0.7.0` public installer (**Tako**, **Jetpack Downgrader**, anti-scam splash)
- [x] **`v0.6.0 BETA`**: 2-column Debug/Cheat Menu overhaul + Ped Spawner & Safe Skin Changer (`RESTORE CJ`), Walkman Mode (on-foot radio) + User Tracks hardening, native Handheld Touchscreen navigation, `ES2Shader::Select()` heap overrun fix, and NRO-to-NSP Forwarder guide
- [x] **`v0.5.0 BETA`**: Fixed ~2.8s silent interior stall, `alsoft.ini`, `dr_mp3` seek table, 2D radial deadzone & `MODERN`/`PS2 CLASSIC` toggle, calibrated analog `ZL`/`ZR`, SaltyNX telemetry, and `--onedir` `.zip` installer
- [x] **`v0.4.0 – v0.4.1 BETA`**: Bilingual (**EN / ID**) Windows GUI Installer, 2-column Debug & Cheat Menu (`L3 + R3`), 3-triangle NPC lock-on health indicator, scoped weapon firing, BYOA TXD splash patcher & `--noupx` installer
- [x] **`v0.2.0 – v0.3.1 BETA`**: Real Switch boot, atomic 8-slot `sdmc:/` saves, OpenAL Soft + Vorbis audio, `dr_mp3` User Tracks, Kenney Switch icons, native `libnx` HD Rumble, stable `cdstream` (`pread` + mutex), and clean exit

</details>

---

## 🐛 Bug Reporting
When opening an issue for crashes, freezes, or performance/audio bugs, please include:
1. Switch model, firmware / Atmosphere version, microSD card details, and clock profile (stock vs. OC).
2. Clear steps to reproduce the issue.
3. Your `carlnx.log` (and `carlnx.prev.log` + Atmosphère crash report if it crashed) from `sdmc:/switch/CarlNX/user/`, plus `carlnx_benchmark.txt` (if performance-related) or `carlnx_install.log` from `sdmc:/switch/CarlNX/`.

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
- **[AMD FidelityFX](https://github.com/GPUOpen-Effects) CAS & FSR 1.0** (`MIT`) and **[Snapdragon GSR](https://github.com/SnapdragonGameStudios/snapdragon-gsr) (Qualcomm)** (`BSD-3-Clause`) — Shaders of the experimental upscalers ([`docs/third-party.md`](docs/third-party.md))
- **[Kenney](https://kenney.nl/assets/input-prompts)** — Nintendo Switch input prompt icons (`CC0`)
- **dr_mp3 (mackron)** — Single-header MP3 decoder for User Tracks
- **[Jetpack Downgrader](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases)** — Open-source patch-based PC v1.0 downgrader recommended inside the installer (external link, not bundled)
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
- **Grand Theft Auto: San Andreas**: All original game executables, data, audio, and assets belong to Rockstar Games and Take-Two Interactive. Zero copyrighted game data files or ROMs are included in this repository — **strictly BYOA**.
- **Third-party libraries, tools & assets**: Libraries in `thirdparty/` and `port/linux/movie/` (`zlib`, `libpng`, `libjpeg`, `dr_mp3`, `pl_mpeg`, etc.), `devkitPro`/`libnx`, `OpenAL Soft`, **Kenney** Switch input icons (`CC0`), and externally linked tools (such as **Jetpack Downgrader**) remain under their respective licenses.
