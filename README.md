<div align="center">

<img src="https://files.catbox.moe/51ed1x.jpeg" alt="CarlNX Logo" width="420">

<h1>CarlNX (Project Ganton)</h1>

<p>
  <b>🇬🇧 English</b> • <a href="README_ID.md">🇮🇩 Bahasa Indonesia</a>
</p>

<p>
  <b>Open-Source Native Nintendo Switch (HorizonOS / ARM64) Platform Port of Grand Theft Auto: San Andreas (PC v1.0)</b><br>
  Built with C++98 / C11 (<code>libnx</code>), <code>OpenGL ES 3.2 (Mesa)</code>, and <code>OpenAL Soft</code> — based on the <a href="https://github.com/Almamu/sa_modern">Almamu/sa_modern</a> matching decompilation.
</p>

<p>
  <a href="https://github.com/Holymagi/CarlNX/releases/tag/v0.5.0-beta">
    <img src="https://img.shields.io/badge/Release-v0.5.0%20BETA-brightgreen?style=for-the-badge&logo=github" alt="v0.5.0 BETA">
  </a>
  <a href="LICENSE">
    <img src="https://img.shields.io/badge/License-GPL--3.0--or--later-orange?style=for-the-badge&logo=gnu" alt="GPL-3.0-or-later">
  </a>
  <img src="https://img.shields.io/badge/Platform-Nintendo%20Switch-E60012?style=for-the-badge&logo=nintendoswitch&logoColor=white" alt="Nintendo Switch">
  <img src="https://img.shields.io/badge/Policy-100%25%20Free%20%7C%20BYOA-blue?style=for-the-badge" alt="Free & BYOA">
  <a href="https://discord.gg/zmZqHVWUhZ">
    <img src="https://img.shields.io/badge/Discord-Join%20Community-5865F2?style=for-the-badge&logo=discord&logoColor=white" alt="Discord">
  </a>
</p>

<p>
  <a href="#-download--setup">Download & Setup</a> •
  <a href="#-current-status-v050-beta">Status</a> •
  <a href="#-architecture--building-from-source">Build from Source</a> •
  <a href="#-mod-support-faq">Mod FAQ</a> •
  <a href="#-antivirus-notice--sha-256-checksums">SHA-256</a> •
  <a href="#-roadmap">Roadmap</a> •
  <a href="#-community--credits">Credits</a> •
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

## ✨ Highlights (`v0.5.0 BETA`)
- **Silent Interior Fix & True 48 kHz OpenAL Audio:** Eliminated the ~2.8s stutter/input lag in silent interiors (such as CJ's House), auto-configured `alsoft.ini` (`frequency=48000` via `ALSOFT_CONF`) to avoid 44.1 kHz double-resampling, added `dr_mp3` seek-table caching for User Tracks, and fixed truncated radio station names in `carlnx.log`.
- **Calibrated Analog Controls & Layout Toggle:** Added true **2D radial deadzone** with 96% outer saturation and response curves, calibrated analog **`ZL`/`ZR`** triggers, Pad 0 multi-controller merging (Handheld/Docked), `CMenuSystem` face-button release latch, Schmitt-trigger menu/Pause slider guards, and persistent **Control Layout (`MODERN` / `PS2 CLASSIC`)** + **Stick Deadzone (`10%–22%`)** options saved to `settings.ini`.
- **SaltyNX / Status Monitor Overlay Support:** Native C11 `libnx` shared-memory publisher (`switch_saltynx.c`) reporting live **FPS** and **resolution** (`720p` Handheld / `1080p` Docked) to Status Monitor Overlay & Ultrahand when **SaltyNX ≥ 0.7.0** is installed (safe zero-overhead no-op otherwise; toggleable via `SaltyNXOverlay=1` in `settings.ini`).
- **Rebuilt PC GUI Installer (`v0.5.0` `--onedir` `.zip`):** Switched from `--onefile` to `--onedir` (`CarlNX_Installer_v0.5.0_win64.zip`, **19.13 MiB**) with proper Windows PE metadata (`FileVersionInfo`), custom app icon, pruned unused modules, and build-time `1024×1024` splash staging (preserving bit-exact 1:1 Community QR sharpness)—clearing **SentinelOne Static ML** while keeping the bilingual (**EN / ID**) BYOA workflow intact.
- **Proven Performance & Polish:** **58–60 FPS** in Handheld mode (light OC) / **46–52 FPS avg** on stock clock, **8+ hour stress-tested stability**, 338 MP3 User Tracks (`dr_mp3`), optional pure-asset **PS2 Visual Effects** (zero FPS hit), native `libnx` **HD Rumble**, and **Kenney CC0** Switch icons.

---

## 📊 Current Status (`v0.5.0 BETA`)

| Component | Status | Details |
| :--- | :---: | :--- |
| **Boot & Display** | ✅ | Boots cleanly via Title Takeover; auto-scales **720p Handheld / 1080p Docked**; native RenderWare intro splashes |
| **In-Game / Free Roam** | ✅ | Stable `cdstream` (`pread` + mutex); silent interior stalls fixed; 58–60 FPS (light OC) / 46–52 FPS avg (stock) |
| **Audio (SFX, Dialogue & Radio)** | ✅ | **OpenAL Soft 1.21.1** (true `48000 Hz` via auto-`alsoft.ini`) + **Vorbis** using original PC v1.0 `audio/` files |
| **User Track Player** | ✅ | Supports `.mp3` (`dr_mp3` with seek table), `.ogg`, and `.wav` in `user/User Tracks/` |
| **Save / Load & Overwrite** | ✅ | Atomic `sdmc:/` saves — all **8 PC v1.0 slots** (`GTASAsf1..8.b`) & `settings.ini` |
| **PC GUI Installer (`v0.5.0`)** | ✅ | Bilingual **EN / ID** Windows `--onedir` `.zip` (`19.13 MiB`), PE metadata, PC v1.0 & 16-stream (`>= 2.4 GB`) checks, BYOA `loadscs.txd` patcher |
| **Controls, Combat & Rumble** | ✅ | 2D radial deadzone, **`MODERN` / `PS2 CLASSIC`** toggle, calibrated analog `ZL`/`ZR`, HD Rumble, Switch icons & scoped weapons |
| **SaltyNX / Status Monitor** | ✅ | Live FPS & resolution (`720p`/`1080p`) in Status Monitor / Ultrahand (requires SaltyNX ≥ 0.7.0; safe no-op if absent) |
| **PS2 Visual Effects** | ✅ | Optional pure-asset pack (`timecyc.dat`, `SEABED.IPL`, `effects.fxp`, `effectsPC.txd`) |
| **Debug & Cheat Menu** | ✅ | Press **`L3 + R3`** — zero FPS overhead when closed (2-column category & skin-changer overhaul in QA for `v0.6.0`) |
| **Manual Mods & GXT** | ✅ | Direct file-replacement mods (`gta3.img`, textures, data, `.gxt`) supported |
| **CLEO & ModLoader (`.asi`)** | ❌ | Not yet supported on Switch (targeted for `v0.8.0–v1.0.0` research & community collaboration) |
| **Diagnostic Logger & Exit** | ✅ | Crash-safe `user/carlnx.log` (`carlnx.prev.log` rotation, clean radio names) & verified clean exit to `hbmenu` / HOME Menu |
| **Intro / Cutscene Videos** | ⏸️ | Skipped by default (intentionally deferred out of `v0.5.0` to keep `.nro` lean and boot audio/frame timing stable) |

---

## 🚀 Download & Setup

### Requirements
- Nintendo Switch running **Atmosphere CFW**
- Original **GTA: San Andreas PC v1.0** game files (including all 16 `audio/streams` files, `>= 2.4 GB`)
- **Recommended Storage:** **A2-rated microSD** formatted as **FAT32** for optimal random-read streaming speed and HorizonOS stability
- *(Optional)* **SaltyNX ≥ 0.7.0** + Status Monitor Overlay / Ultrahand for live FPS & resolution telemetry
- Official releases distribute **`.nro` only** (firmware-independent, no keygen lock)

### Option 1: PC GUI Installer (Recommended — Windows)
1. Download **`CarlNX_v0.5.0_BETA.zip`** and **`CarlNX_Installer_v0.5.0_win64.zip`** from the [**v0.5.0 BETA GitHub Release**](https://github.com/Holymagi/CarlNX/releases/tag/v0.5.0-beta) and extract both archives.
   - *Important:* Keep the `_internal/` folder inside `CarlNX_Installer_v0.5.0/` alongside `CarlNX_Installer.exe` (do not move the `.exe` out by itself).
2. Run **`CarlNX_Installer.exe`** (supports live **EN / ID** language toggle; auto-detects `gta_sa.nro` if placed beside the folder or in `switch/CarlNX/`).
3. Select your original **GTA: San Andreas PC v1.0** folder and your Switch SD target folder (`sdmc:/switch/CarlNX/`).
   - *Note:* The installer automatically patches the copied `models/txd/loadscs.txd` on your SD card with the CarlNX intro watermark & 1:1 Community QR (your original PC files are never modified).
4. *(Optional)* Toggle **PS2 Visual Effects** and/or select your **MP3 User Tracks** folder.
5. Ensure `sdmc:/switch/CarlNX/gta_sa.nro` is in place, then launch **CarlNX** via **Title Takeover**!

<details>
<summary><b>Option 2: Manual Folder Structure (Click to expand)</b></summary>

```text
sdmc:/switch/CarlNX/
├── gta_sa.nro               # CarlNX homebrew binary
├── anim/                    # [Required] From PC v1.0
├── audio/                   # [Required] CONFIG, SFX, streams from PC v1.0
├── data/                    # [Required] From PC v1.0
├── models/                  # [Required] From PC v1.0
├── movies/                  # [Optional] Skipped by default
├── text/                    # [Required] From PC v1.0 (GXT language mods go here)
└── user/
    ├── User Tracks/         # Custom .mp3 / .ogg / .wav music
    ├── alsoft.ini           # Auto-created (frequency=48000) for OpenAL Soft
    ├── settings.ini         # Auto-generated (ControllerLayout, StickDeadzone, SaltyNXOverlay)
    ├── carlnx.log           # Runtime diagnostic log (rotates to carlnx.prev.log)
    ├── carlnx_install.log   # Generated by CarlNX Installer
    └── GTASAsf1..8.b        # Savegame slots (PC v1.0 compatible)
```

</details>

### Quick Controls
- **`L3 + R3`**: Open / Close 2-column **Debug & Cheat Menu**
- **Options → Controller Setup**: Switch between **`MODERN`** and **`PS2 CLASSIC`** layouts and adjust **`STICK DEADZONE`** (`10% / 14% / 18% / 22%`)
- **`ZL` / `ZR`**: Aim / Lock-On (with 3-triangle NPC health indicator) & Fire *(On-Foot, including scoped weapons)*; Analog Brake/Reverse & Accelerate *(Vehicle)*
- **`L` / `R` / `A` (Vehicle)**: Look Left (`L`), Look Right (`R`), Look Behind (`L + R`), Handbrake (`A`)

---

## 🏗️ Architecture & Building from Source

CarlNX preserves upstream desktop compatibility while isolating Nintendo Switch (`#ifdef __SWITCH__`) code into clean platform layers:
- **Engine & Game Core (`src/Game/`)**: Compiles strictly under `-std=gnu++98` (matching `sa_modern`).
- **HorizonOS C11 Isolation (`port/linux/platform/switch_boot.c`, `switch_saltynx.c`)**: Isolates `libnx` headers, system queries, `HidVibrationDeviceHandle` HD Rumble, and SaltyNX IPC/shared-memory telemetry behind `extern "C"` hooks to avoid C++98/C11 ABI conflicts.
- **Graphics, Streaming & Audio (`port/linux/`)**: SDL2 + Mesa `libdrm_nouveau` OpenGL ES 3.2 (RWMBR), `pread` + mutex async `cdstream`, OpenAL Soft 1.21.1 (`48000 Hz` via `ALSOFT_CONF`) + Vorbis + `dr_mp3` User Tracks.
- **Open-Source BYOA Tooling (`tools/installer/`)**: Cross-auditable Python (`CustomTkinter` + `Pillow`) `--onedir` installer (`build_public.ps1`, `version_info.txt`) and RenderWare `.txd` splash patcher (`carlnx_txd_patcher.py`).

### Cross-Compiling `.nro` with devkitPro (`devkitA64`)
Install **devkitPro** (`switch-dev`, `switch-sdl2`, `switch-mesa`, `switch-openal`, `switch-libvorbis`, `switch-libpng`, `switch-libjpeg-turbo`, `switch-zlib`), then run:

```bash
cmake -S port/linux -B build/switch \
  -DCMAKE_TOOLCHAIN_FILE=/opt/devkitpro/cmake/devkitA64.cmake \
  -DGTASA_PORT_AUDIO=openal \
  -DGTASA_PORT_USERTRACKS=drmp3 \
  -DCARLNX_BETA_BUILD=ON \
  -DGTASA_NRO_VERSION=0.5.0

cmake --build build/switch --target gta_sa_nro -j$(nproc)
```

Output binary: `build/switch/gta_sa.nro`. See [`CONTRIBUTING.md`](CONTRIBUTING.md) for code style, branch workflow, and PR guidelines.

---

## 🧩 Mod Support FAQ
- **Do manual file-replacement mods work?**
  **Yes.** Skin/vehicle replacements in `models/gta3.img`, texture edits, data tweaks, and custom `.gxt` language packs work when applied directly to your PC v1.0 files before copying to your Switch. *(Heavy modded setups are DWYOR and typically run around 38–45 FPS.)*
- **Are CLEO and ModLoader (`.asi`) supported?**
  **Not yet.** `.asi` plugins are compiled for Windows x86, so native Switch support requires dedicated porting work (planned for `v0.8.0–v1.0.0` research & community collaboration).

---

## 🛡️ Antivirus Notice & SHA-256 Checksums

> [!NOTE]
> **`CarlNX_Installer` False-Positive Info:** Starting in `v0.5.0`, the Windows installer is packaged with **PyInstaller `--onedir --noupx`** inside a clean `.zip` archive with populated PE `FileVersionInfo` metadata and pruned native modules. Because it is an open-source build without a paid code-signing certificate, **2/69** aggressive heuristic engines on VirusTotal (`SecureAge`, `Skyhigh (SWG)`) may still flag `CarlNX_Installer.exe`—while **SentinelOne Static ML** and all major antivirus vendors (`BitDefender`, `CrowdStrike`, `Avast`, `AVG`, `Windows Defender`, `ClamAV`, etc.) report **Undetected**.
> You can always inspect or run the open-source Python source directly: [`tools/installer/carlnx_installer.py`](tools/installer/carlnx_installer.py) and [`tools/installer/carlnx_txd_patcher.py`](tools/installer/carlnx_txd_patcher.py).

| File (`v0.5.0 BETA`) | SHA-256 |
| :--- | :--- |
| `CarlNX_v0.5.0_BETA.zip` | `353bfee5798db9736d5dbc7e8c891f85b271db03bf9e769937a957900d67a2a2` |
| `switch/CarlNX/gta_sa.nro` | `8371a320c92071b831a77bb19f208a23fb66384091d10b05fe2c818f72473743` |
| `CarlNX_Installer_v0.5.0_win64.zip` | `7b86d9bfe1715c50e1dc94078d23861667e7451cefba24d29a4729fb518580c2` |
| `CarlNX_Installer_v0.5.0/CarlNX_Installer.exe` | `ed966eec598dd0f58a223d922989d2733707f8eb1bb2dd7670fc0b916a12859b` |

---

## 🐞 Known Issues

### Targeted for `v0.7.0`
- Occasional render-queue (`rq_wait`) frame spikes during map teleports, Camera/Gallery snapshots, or dense rain/alpha scenes (tracked separately from the resolved `v0.5.0` interior audio stall).
- Intro/cutscene `.mpg` movies in `movies/` remain skipped by default to preserve `.nro` size and boot stability.

---

## 🛠️ Roadmap

### Active & Upcoming
- **`v0.6.0 BETA` (Cheat/Debug Overhaul, Skin Changer, Docs & Forwarder)**
  - [ ] Complete 2-column categorized **Debug & Cheat Menu** (`Player`, `Character`, `Wanted`, `Weapons`, `Vehicles`, `World`, `Ped/Traffic`, `Teleport`, `Settings`) + persistent `settings.ini` preferences *(PR #1 in QA)*
  - [ ] **Ped Spawner & Safe Player Skin Changer** (with mandatory `RESTORE CJ`, streaming/clothes crash guards & quick presets) *(PR #1 in QA)*
  - [ ] Handheld **Touchscreen** menu support (`hidGetTouchScreenStates()` in C11) & local user-built **NRO-to-NSP Forwarder** guide (strictly BYO keys; never distributed here)
  - [ ] Full bilingual documentation (`README.md` / `README_ID.md`) & user guide sync
- **`v0.7.0 BETA` (Graphics & Frame Pacing)**
  - [ ] Handheld (720p) & Docked (1080p) frame pacing, `rq_wait` render-queue spike reduction, and stock-clock 60 FPS tuning
- **`v0.8.0 – v1.0.0` (Feature Freeze, CLEO Research, RC & Stable)**
  - [ ] Full storyline mission sweep, custom button remapping, optional **Gyro Aiming** (`HidSixAxisSensorState` in C11), and community-assisted **CLEO** overhaul
- **`v1.0.1` (CJK / Multi-Language Support)**
  - [ ] UTF-8/GBK support in `CText` + dynamic TTF font atlas (`stb_truetype` / FreeType)
- **`v1.2.0` (PS2 Menu Style)**
  - [ ] Selective C++98-safe backport of **PlayStation 2 Menu Style** + Display Settings layout with safe GXT fallbacks
- **Long-Term Research**
  - [ ] Evaluate **`deko3d`** graphics backend migration & ModLoader porting

<details>
<summary><b>Completed Releases (v0.2.0 – v0.5.0 BETA)</b></summary>

- [x] **`v0.2.0 BETA`**: New Game crash fix, real Switch boot, atomic 8-slot `sdmc:/` saves, OpenAL Soft + Vorbis audio, `dr_mp3` User Tracks, Joypad lock + Kenney Switch icons, `carlnx.log`
- [x] **`v0.3.0 – v0.3.1 BETA`**: Native `libnx` HD Rumble, stable `cdstream` (`pread` + mutex) baseline, `CAETrackLoader` double-free fix, clean exit to `hbmenu` / HOME Menu
- [x] **`v0.4.0 BETA`**: Bilingual (**EN / ID**) Windows GUI Installer, optional pure-asset **PS2 Visual Effects**, 2-column **Debug & Cheat Menu** (`L3 + R3`), 3-triangle NPC lock-on health indicator, verified GXT localization support, 8+ hour stress-test stability
- [x] **`v0.4.1 BETA`**: Debug Menu input bleed fix, split vehicle `R`/`A` controls with auto-migration, Barbershop/Mod Shop/Wager prompt fixes, scoped weapon firing (`ZL` + `ZR`) & quick-fire audio fix, unified `0.4.1` version & `carlnx.prev.log` rotation, native RenderWare intro splash & sharp 1:1 Community QR via BYOA TXD patcher, and `--noupx` installer with false-report fixes
- [x] **`v0.5.0 BETA`**: Fixed ~2.8s silent interior stall & radio name logs, true `48000 Hz` OpenAL (`alsoft.ini`), `dr_mp3` seek table, 2D radial deadzone & `MODERN`/`PS2 CLASSIC` layout toggle, calibrated analog `ZL`/`ZR`, native C11 **SaltyNX / Status Monitor** overlay support, and `--onedir` `.zip` installer with PE metadata & pruned payload (`movies/` evaluated & deferred)

</details>

---

## 🐛 Bug Reporting
When opening an issue for crashes, freezes, or audio bugs, please include:
1. Switch firmware / Atmosphere version, microSD card details, and clock profile (stock vs. OC).
2. Clear steps to reproduce the issue.
3. Your `carlnx.log` (and `carlnx.prev.log` if it crashed) plus `carlnx_install.log` from `sdmc:/switch/CarlNX/user/`.

---

## 🤝 Community & Credits

We welcome **real-hardware Beta Testers** and **C++ / Switch Homebrew Developers**! Please read [`CONTRIBUTING.md`](CONTRIBUTING.md) before opening a Pull Request.

- **Discord** *(NS3DX+ / CarlNX)*: [https://discord.gg/zmZqHVWUhZ](https://discord.gg/zmZqHVWUhZ)
- **WhatsApp Channel**: [https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L](https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L)
- **WhatsApp Group**: [https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H](https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H)

### Credits
- **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** — Upstream matching C++ decompilation of GTA: San Andreas PC v1.0
- **devkitPro / libnx** — Nintendo Switch homebrew toolchain
- **OpenAL Soft** — Audio playback backend
- **[MasaGratoR](https://github.com/masagrator)** — SaltyNX & Status Monitor Overlay protocol
- **[Kenney](https://kenney.nl/assets/input-prompts)** — Nintendo Switch input prompt icons (`CC0`)
- **dr_mp3 (mackron)** — Single-header MP3 decoder for User Tracks
- **Kishishako Magi / Holymagi (MoeDev / Project Ganton)** — Lead developer, Nintendo Switch port & maintenance
- **[FuraHan](https://github.com/FuraHan) (NS3DX+)** — Contributor & beta testing (GInput, experimental ModLoader/CLEO research)
- **Beta Testers & Community** — **Poro**, **multifucctional**, **TwinFauza**, **StevensND** (SaltyNX homebrew overlay reference), **Maulana Alif Ramadhan** (Indonesian GXT mod tested on CarlNX), and the NS3DX+ / CarlNX community
- **Claude** — AI Contributor (porting, architecture & code assistance)
- **Gemini** — AI Contributor (debugging, telemetry log analysis & documentation)

---

## 📄 License

- **CarlNX (Project Ganton)** Nintendo Switch platform layer (`port/linux/`), build scripts, BYOA installer tools (`tools/installer/`), and documentation:
  **Copyright © 2026 Kishishako Magi / Holymagi (Project Ganton)**
- **Upstream Engine Base (`sa_modern`)**:
  Built upon **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** and its contributors.

All original source code and tooling in this repository are free software licensed under the **GNU General Public License v3.0 or later (`GPL-3.0-or-later`)** — see the [LICENSE](LICENSE) file for the full text.

This license does **not** cover, and grants no rights to:
- **Grand Theft Auto: San Andreas**: All original game executables, data, audio, and assets belong to Rockstar Games and Take-Two Interactive. Zero copyrighted game files or ROMs are included in this repository — **strictly BYOA**.
- **Third-party libraries & assets**: Libraries in `thirdparty/` (`zlib`, `libpng`, `libjpeg`, `dr_mp3`, etc.), `devkitPro`/`libnx`, `OpenAL Soft`, and **Kenney** Switch input icons (`CC0`) remain under their respective licenses.