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
  <a href="https://github.com/Holymagi/CarlNX/releases">
    <img src="https://img.shields.io/badge/Release-v0.6.0%20BETA-brightgreen?style=for-the-badge&logo=github" alt="v0.6.0 BETA">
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
    <img src="https://img.shields.io/badge/Support-Tako-FF5E5B?style=for-the-badge" alt="Support on Tako">
  </a>
</p>

<p>
  <a href="#-download--setup">Download & Setup</a> •
  <a href="#-current-status-v060-beta--v070-progress">Status</a> •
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

## ✨ Highlights

### Live Release (`v0.6.0 BETA`)
- **2-Column Debug, Cheat & Skin Changer Overhaul (`L3 + R3`):** Rebuilt master-detail overlay with live world/skin preview, categorized native `CCheat` coverage (`PLAYER`, `CHARACTER`, `WANTED`, `WEAPONS`, `VEHICLES`, `WORLD`, `PED / TRAFFIC`, `TELEPORT`, `AUDIO`, `SETTINGS`), **Ped Spawner & Safe Player Skin Changer** (with mandatory `RESTORE CJ` & crash guards), and persistent `settings.ini` preferences.
- **On-Foot Radio ("Walkman Mode") & User Tracks Hardening:** Listen to any radio station or custom MP3 User Tracks while on foot via the **`AUDIO`** Debug Menu tab without allocating extra OpenAL sources or breaking interior/outdoor ambience. Includes vehicle enter/exit station carryover (`RS_POLICE_BAND` fallback), decoder-ready skip guards, and `GetBeatInfo` User Track crash/FPS-cap fixes.
- **Native Handheld Touchscreen Navigation:** Dedicated C11 `libnx` touch input (`hidGetTouchScreenStates()`) routed cleanly through `CarlNXTouch.cpp` for Pause/Main menus (taps & sliders), Pause Map (drag pan, 2-finger pinch zoom, long-press waypoint), Debug Menu (tabs, two-tap actions, scroll, value stepping), and intro skip. Strictly ignored during normal gameplay and Docked mode, with the PC frontend mouse cursor hidden on Switch.
- **Critical Render-Queue Heap Corruption Fix:** Resolved an intermittent memory overwrite in `ES2Shader::Select()` (reserved at 2,048 bytes with dynamic queue growth and `[RenderQueue] OVERRUN` safety logging — verified across multi-hour real-Switch soak tests with zero crashes/overruns).
- **Local NRO-to-NSP Forwarder Guide & Proven Foundation:** Includes a concise, legal-safe, local-only bring-your-own-keys guide ([`docs/nro-to-nsp-forwarder.md`](docs/nro-to-nsp-forwarder.md)), silent interior audio fix, 2D radial deadzone + `MODERN`/`PS2 CLASSIC` layout toggle, native C11 **SaltyNX / Status Monitor** telemetry, HD Rumble, and **Kenney CC0** Switch icons.

### Coming in `v0.7.0 BETA` (PRs #1–#3 Hardware-Verified / PR #4 Next)
- **Diagnostic Logging & Crash Reports Overhaul (Merged):** Non-blocking 64 KB RAM logger on core 2 (eliminates periodic 10s SD flush hitches), privacy-safe Switch hardware/emulator fingerprint, startup config/path audit, full `stderr`/OpenAL/GL/pool error capture, and `__libnx_exception_handler` crash dumps with `.nro`-relative `addr2line` offsets & 32 breadcrumbs.
- **Boot Intro Video Restoration (Merged):** Lightweight MIT **`pl_mpeg`** MPEG-1/MP2 playback for user-supplied `movies/Logo.mpg` and `movies/GTAtitles.mpg` with aspect-preserved black bars, 150 ms drift-safe skip latch, clean HOME-quit teardown, and single-line BYOA fallback when missing (verified on Switch V2 stock Handheld clocks with **0 dropped frames**).
- **Frame Pacing & Audio Polish (Hardware QA Passed):** Lowrider/rhythm minigame SD track-header caching (fixing the sustained 16–17 FPS drop back to smooth 30 FPS), non-blocking radio retuning track requests, native Switch **`48000 Hz`** OpenAL SDL output wrapper, single-call in-place Camera Gallery readback (eliminating 1.1s photo freezes), `rq_wait` breakdown profiling, and sleep/wake delta filtering.

---

## 📊 Current Status (`v0.6.0 BETA` & `v0.7.0` Progress)

| Component | Status | Details |
| :--- | :---: | :--- |
| **Boot & Display** | ✅ | Boots cleanly via Title Takeover; auto-scales **720p Handheld / 1080p Docked**; native RenderWare intro splashes |
| **Intro Videos (`Logo.mpg` / `GTAtitles.mpg`)** | ✅ | Restored on `main` (`v0.7.0`) via pinned MIT `pl_mpeg` (0 dropped frames on Switch V2 stock clocks; BYOA fallback if omitted) |
| **In-Game / Free Roam** | ✅ | Stable `cdstream` (`pread` + mutex); render-queue heap overrun fixed; **58–60 FPS** (light OC) / **46–52 FPS avg** (stock) |
| **Audio (SFX, Dialogue & Radio)** | ✅ | **OpenAL Soft 1.21.1** + **Vorbis** using original PC v1.0 `audio/` files; silent interior stalls fixed; native `48000 Hz` & retuning stall fixes verified on hardware (`v0.7.0`) |
| **Walkman Mode (On-Foot Radio)** | ✅ | Reuses native radio stream on foot (`AUDIO` tab in Debug Menu), interior ambience yield, vehicle carryover & `settings.ini` persistence |
| **User Track Player** | ✅ | `.mp3` (`dr_mp3` + seek table), `.ogg`, `.wav` in `user/User Tracks/`; guarded rapid skip & `GetBeatInfo` FPS/crash fix |
| **Handheld Touchscreen** | ✅ | Native C11 `libnx` touch for Pause/Main menus, Map (pan/pinch/waypoint) & Debug Menu; hidden PC cursor; no-op in gameplay & Docked |
| **Debug, Cheat & Skin Menu** | ✅ | Press **`L3 + R3`** — 2-column master-detail menu, full `CCheat` suite, **Ped Spawner & Safe Skin Changer** (`RESTORE CJ`), zero FPS hit when closed |
| **Save / Load & Overwrite** | ✅ | Atomic `sdmc:/` saves — all **8 PC v1.0 slots** (`GTASAsf1..8.b`) & `settings.ini` (100% PC v1.0 compatible) |
| **Controls, Combat & Rumble** | ✅ | 2D radial deadzone, **`MODERN` / `PS2 CLASSIC`** toggle, calibrated analog `ZL`/`ZR`, HD Rumble, Switch icons & scoped weapons |
| **SaltyNX / Status Monitor** | ✅ | Live FPS & resolution (`720p`/`1080p`) in Status Monitor / Ultrahand directly from `gta_sa.nro` (requires SaltyNX ≥ 0.7.0) |
| **Diagnostic Logger & Crash Reports** | ✅ | Crash-safe `user/carlnx.log` (`carlnx.prev.log` rotation); non-blocking core-2 writer + `__libnx_exception_handler` offsets merged on `main` (`v0.7.0`) |
| **PC GUI Installer (`v0.5.0`)** | ✅ | Compatible with `v0.6.0 BETA`; bilingual **EN / ID** Windows `--onedir` `.zip` (`19.13 MiB`), PE metadata, PC v1.0 & 16-stream (`>= 2.4 GB`) checks, BYOA `loadscs.txd` patcher |
| **PS2 Visual Effects** | ✅ | Optional pure-asset pack (`timecyc.dat`, `SEABED.IPL`, `effects.fxp`, `effectsPC.txd`) — zero FPS hit |
| **Manual Mods & GXT** | ✅ | Direct file-replacement mods (`gta3.img`, textures, data, `.gxt`) supported |
| **CLEO & ModLoader (`.asi`)** | ❌ | Not yet supported on Switch (**CLEO `.cs`** targeted for **`v1.0.0-RC1`** after `v0.8.0` vanilla feature freeze; ModLoader long-term research) |

---

## 🚀 Download & Setup

### Requirements
- Nintendo Switch running **Atmosphere CFW**
- Original **GTA: San Andreas PC v1.0** game files (including all 16 `audio/streams` files, `>= 2.4 GB`)
- **Recommended Storage:** **A2-rated microSD** formatted as **FAT32** for optimal random-read streaming speed and HorizonOS stability
- *(Optional)* **SaltyNX ≥ 0.7.0** + Status Monitor Overlay / Ultrahand for live FPS & resolution telemetry (works directly from `gta_sa.nro`)
- Official releases distribute **`.nro` only** (firmware-independent, no keygen lock). If you want a HOME Menu shortcut, follow our local-only, bring-your-own-keys guide in [`docs/nro-to-nsp-forwarder.md`](docs/nro-to-nsp-forwarder.md).

### Option 1: PC GUI Installer (Recommended — Windows)
1. Download **`CarlNX_v0.6.0_BETA.zip`** and **`CarlNX_Installer_v0.5.0_win64.zip`** from [**GitHub Releases**](https://github.com/Holymagi/CarlNX/releases), then extract both archives.
   - *Upgrading from an older CarlNX build?* Simply overwrite `sdmc:/switch/CarlNX/gta_sa.nro` with the latest `.nro`; no full reinstall is needed.
   - *Important:* Keep the `_internal/` folder alongside `CarlNX_Installer.exe` (do not move the `.exe` out by itself).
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
├── movies/                  # [Optional] Logo.mpg & GTAtitles.mpg from PC v1.0 (played in v0.7.0+)
├── text/                    # [Required] From PC v1.0 (GXT language mods go here)
└── user/
    ├── User Tracks/         # Custom .mp3 / .ogg / .wav music
    ├── alsoft.ini           # Auto-created OpenAL Soft config
    ├── settings.ini         # Auto-generated (Controls, Deadzone, SaltyNX, Walkman, Debug Menu)
    ├── carlnx.log           # Runtime diagnostic log (rotates to carlnx.prev.log)
    ├── carlnx_install.log   # Generated by CarlNX Installer
    └── GTASAsf1..8.b        # Savegame slots (PC v1.0 compatible)
```

</details>

### Quick Controls
- **`L3 + R3`**: Open / Close 2-column **Debug, Cheat, Skin & Walkman (`AUDIO`) Menu**
- **Handheld Touchscreen**: Tap Pause/Main menus & sliders; drag to pan, 2-finger pinch to zoom, and long-press for waypoints on the Map; tap tabs/items & drag-scroll inside the Debug Menu
- **Options → Controller Setup**: Switch between **`MODERN`** and **`PS2 CLASSIC`** layouts and adjust **`STICK DEADZONE`** (`10% / 14% / 18% / 22%`)
- **`ZL` / `ZR`**: Aim / Lock-On (with 3-triangle NPC health indicator) & Fire *(On-Foot, including scoped weapons)*; Analog Brake/Reverse & Accelerate *(Vehicle)*
- **`L` / `R` / `A` (Vehicle)**: Look Left (`L`), Look Right (`R`), Look Behind (`L + R`), Handbrake (`A`)

---

## 🏗️ Architecture & Building from Source

CarlNX preserves upstream desktop compatibility while isolating Nintendo Switch (`#ifdef __SWITCH__`) code into clean platform layers:
- **Engine & Game Core (`src/Game/`)**: Compiles strictly under `-std=gnu++98` (matching `sa_modern`), including `CarlNXDebugMenu`, `CarlNXWalkman`, and `CarlNXTouch`.
- **HorizonOS C11 Isolation (`port/linux/platform/switch_boot.c`, `switch_saltynx.c`, `switch_diag.c`)**: Isolates `libnx` headers, system/hardware fingerprint queries, `__libnx_exception_handler` crash dumps, `HidVibrationDeviceHandle` HD Rumble, `hidGetTouchScreenStates()` touchscreen polling, and SaltyNX IPC/shared-memory telemetry behind `extern "C"` hooks to avoid C++98/C11 ABI conflicts.
- **Graphics, Streaming, Video & Audio (`port/linux/`)**: SDL2 + Mesa `libdrm_nouveau` OpenGL ES 3.2 (RWMBR with hardened uniform queue reservations & dynamic growth), `pread` + mutex async `cdstream`, OpenAL Soft 1.21.1 (`ALSOFT_CONF`) + Vorbis + `dr_mp3` User Tracks, and pinned MIT `pl_mpeg` (`port/linux/movie/`) for intro playback.
- **Open-Source BYOA Tooling (`tools/installer/`)**: Cross-auditable Python (`CustomTkinter` + `Pillow`) `--onedir` installer (`build_public.ps1`, `version_info.txt`) and RenderWare `.txd` splash patcher (`carlnx_txd_patcher.py`).

### Cross-Compiling `.nro` with devkitPro (`devkitA64`)
Install **devkitPro** (`switch-dev`, `switch-sdl2`, `switch-mesa`, `switch-openal`, `switch-libvorbis`, `switch-libpng`, `switch-libjpeg-turbo`, `switch-zlib`), then run:

```bash
cmake -S port/linux -B build/switch \
  -DCMAKE_TOOLCHAIN_FILE=/opt/devkitpro/cmake/devkitA64.cmake \
  -DGTASA_PORT_AUDIO=openal \
  -DGTASA_PORT_USERTRACKS=drmp3 \
  -DCARLNX_BETA_BUILD=ON \
  -DGTASA_NRO_VERSION=0.7.0

cmake --build build/switch --target gta_sa_nro -j$(nproc)
```

Output binary: `build/switch/gta_sa.nro`. See [`CONTRIBUTING.md`](CONTRIBUTING.md) for code style, branch workflow, and PR guidelines.

---

## 🧩 Mod Support FAQ
- **Do manual file-replacement mods work?**
  **Yes.** Skin/vehicle replacements in `models/gta3.img`, texture edits, data tweaks, and custom `.gxt` language packs work when applied directly to your PC v1.0 files before copying to your Switch. *(Heavy modded setups are DWYOR and typically run around 38–45 FPS.)*
- **Are CLEO and ModLoader (`.asi`) supported?**
  **Not yet.** `.asi` plugins are compiled for Windows x86, so native Switch support requires dedicated ARM64 porting work — native **CLEO `.cs`** support is scheduled for **`v1.0.0-RC1`** (built on top of the frozen `v0.8.0` vanilla baseline in collaboration with **FuraHan**), while ModLoader remains long-term research.

---

## 🛡️ Antivirus Notice & SHA-256 Checksums

> [!NOTE]
> **`CarlNX_Installer` False-Positive Info:** Starting in `v0.5.0`, the Windows installer is packaged with **PyInstaller `--onedir --noupx`** inside a clean `.zip` archive with populated PE `FileVersionInfo` metadata and pruned native modules. Because it is an open-source build without a paid code-signing certificate, a couple of aggressive heuristic engines on VirusTotal may still flag `CarlNX_Installer.exe`—while **SentinelOne Static ML** and major antivirus vendors (`BitDefender`, `CrowdStrike`, `Avast`, `AVG`, `Windows Defender`, `ClamAV`, etc.) report **Undetected**.
> You can always inspect or run the open-source Python source directly: [`tools/installer/carlnx_installer.py`](tools/installer/carlnx_installer.py) and [`tools/installer/carlnx_txd_patcher.py`](tools/installer/carlnx_txd_patcher.py).

| File (`v0.6.0 BETA` — Live Release Checksums) | SHA-256 |
| :--- | :--- |
| `CarlNX_v0.6.0_BETA.zip` | `64d6b8f036fb40bc2b53cd7eb63edb56cf7098e68239f12fdc84b2319d5a3a2f` |
| `switch/CarlNX/gta_sa.nro` | `87fb1c72159865435e47fce3044005f4cc06b453a173304ddce44a8f45753b7a` |
| `CarlNX_Installer_v0.5.0_win64.zip` *(compatible)* | `7b86d9bfe1715c50e1dc94078d23861667e7451cefba24d29a4729fb518580c2` |

---

## 🐞 Known Issues

### Being Resolved in `v0.7.0 BETA`
- Occasional short hitches while driving fast through San Fierro, caused by texture uploads on Mesa/nouveau (`v0.7.0` profiling confirmed shader compiles are not involved) — texture-upload pacing targeted for `v0.8.0`.
- Rare cutscene / beat-track load handoff waits inside `AudioEngine.cpp` (monitored during `v0.7.0` hardware QA).
- In `v0.6.0 BETA` (fixed in upcoming `v0.7.0`): Lowrider/rhythm minigame 16–17 FPS drop, radio retuning stalls, `44100 Hz` OpenAL initialization, 1.1 s Camera Gallery photo freeze, 10s log flush hitches, and skipped intro `.mpg` videos.

---

## 🛠️ Roadmap

### Active & Upcoming
- **`v0.7.0 BETA` (Diagnostic Logging, Intro Videos, Performance/Audio Polish & Cheats — PR #4 Next, Then Release)**
  - [x] **PR #1 — Diagnostic Logging Overhaul (`carlnx.log`)**: Startup path & config audit, privacy-safe Switch hardware vs. emulator fingerprint, 64 KB non-blocking core-2 writer thread, engine/OpenAL/GL error capture, and `__libnx_exception_handler` crash offsets
  - [x] **PR #2 — Boot Intro Video Restoration**: Pinned MIT `pl_mpeg` playback of `movies/Logo.mpg` & `movies/GTAtitles.mpg` with BYOA fallback and drift-safe controller/touchscreen skip (verified 0 dropped frames on Switch V2 stock clocks)
  - [x] **PR #3 — Frame Pacing & Audio Polish *(Hardware QA Passed)***: Lowrider/beat minigame 30 FPS track-header caching, non-blocking radio retuning, native `48000 Hz` OpenAL SDL wrapper, single-call Camera Gallery readback, `rq_wait` shader/upload profiling, and sleep/SD-write logging hygiene
  - [ ] **PR #4 — PC Cheat Keyboard & Vehicle Spawner**: Native Switch keyboard (`swkbd`) entry for official PC v1.0 cheat codes, completed vehicle spawn cheats, and a Quick Vehicle & Motorcycle Spawner in the Debug Menu
- **`v0.8.0 BETA RC` (Controls & Vanilla Feature Freeze)**
  - [ ] **PR #1 — Custom Button Remapping**: Per-mode On-Foot & Vehicle remapping persisted in `settings.ini` with dynamic Switch prompt icons
  - [ ] **PR #2 — Optional Gyro Aiming**: C11 `libnx` six-axis sensor aiming (`HidSixAxisSensorState`, OFF by default) for free-aim & scoped weapons
  - [ ] **PR #3 — Storyline Mission Sweep**: End-to-end vanilla storyline/minigame stabilization and 100% PC v1.0 save compatibility freeze
- **`v1.0.0-RC1` → `v1.0.0 Stable` (CLEO Integration & Release Candidate)**
  - [ ] **Native ARM64 CLEO `.cs` Support**: Built cleanly on top of the frozen `v0.8.0` vanilla baseline in collaboration with **FuraHan**, with CLEO error logging, crash breadcrumbs, and vanilla/mod isolation toggle
- **`v1.0.1` (CJK / Multi-Language Support)**
  - [ ] UTF-8/GBK support in `CText` + dynamic TTF font atlas (`stb_truetype` / FreeType)
- **`v1.2.0` (PS2 Menu Style)**
  - [ ] Selective C++98-safe backport of **PlayStation 2 Menu Style** + Display Settings layout with safe GXT fallbacks
- **Long-Term Research**
  - [ ] Evaluate **`deko3d`** graphics backend migration, Opus User Tracks codec support, & ModLoader porting

<details>
<summary><b>Completed Releases (v0.2.0 – v0.6.0 BETA)</b></summary>

- [x] **`v0.2.0 BETA`**: New Game crash fix, real Switch boot, atomic 8-slot `sdmc:/` saves, OpenAL Soft + Vorbis audio, `dr_mp3` User Tracks, Joypad lock + Kenney Switch icons, `carlnx.log`
- [x] **`v0.3.0 – v0.3.1 BETA`**: Native `libnx` HD Rumble, stable `cdstream` (`pread` + mutex) baseline, `CAETrackLoader` double-free fix, clean exit to `hbmenu` / HOME Menu
- [x] **`v0.4.0 BETA`**: Bilingual (**EN / ID**) Windows GUI Installer, optional pure-asset **PS2 Visual Effects**, 2-column **Debug & Cheat Menu** (`L3 + R3`), 3-triangle NPC lock-on health indicator, verified GXT localization support, 8+ hour stress-test stability
- [x] **`v0.4.1 BETA`**: Debug Menu input bleed fix, split vehicle `R`/`A` controls with auto-migration, Barbershop/Mod Shop/Wager prompt fixes, scoped weapon firing (`ZL` + `ZR`) & quick-fire audio fix, unified `0.4.1` version & `carlnx.prev.log` rotation, native RenderWare intro splash & sharp 1:1 Community QR via BYOA TXD patcher, and `--noupx` installer with false-report fixes
- [x] **`v0.5.0 BETA`**: Fixed ~2.8s silent interior stall & radio name logs, `alsoft.ini` OpenAL config, `dr_mp3` seek table, 2D radial deadzone & `MODERN`/`PS2 CLASSIC` layout toggle, calibrated analog `ZL`/`ZR`, native C11 **SaltyNX / Status Monitor** overlay support, and `--onedir` `.zip` installer with PE metadata & pruned payload
- [x] **`v0.6.0 BETA`**: 2-column Debug/Cheat Menu overhaul + Ped Spawner & Safe Skin Changer (`RESTORE CJ`), Walkman Mode (on-foot radio) + User Tracks skip & `GetBeatInfo` hardening, native Handheld Touchscreen navigation + hidden PC cursor, `ES2Shader::Select()` render-queue heap overrun fix, local BYO-keys NRO-to-NSP Forwarder guide & legacy binary cleanup

</details>

---

## 🐛 Bug Reporting
When opening an issue for crashes, freezes, or audio bugs, please include:
1. Switch firmware / Atmosphere version, microSD card details, and clock profile (stock vs. OC).
2. Clear steps to reproduce the issue.
3. Your `carlnx.log` (and `carlnx.prev.log` + Atmosphère crash report if it crashed) plus `carlnx_install.log` from `sdmc:/switch/CarlNX/user/`.

---

## 🤝 Community, Support & Credits

We welcome **real-hardware Beta Testers** and **C++ / Switch Homebrew Developers**! Please read [`CONTRIBUTING.md`](CONTRIBUTING.md) before opening a Pull Request.

- **Discord** *(NS3DX+ / CarlNX)*: [https://discord.gg/zmZqHVWUhZ](https://discord.gg/zmZqHVWUhZ)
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
- **Kishishako Magi / Holymagi (MoeDev / Project Ganton)** — Lead developer, Nintendo Switch port & maintenance
- **[FuraHan](https://github.com/FuraHan) (NS3DX+)** — Contributor & beta testing (GInput, diagnostic logging reference via `Fura3DXPlus`, CLEO/ModLoader research)
- **Beta Testers & Community** — **Poro**, **multifucctional**, **TwinFauza**, **StevensND** (SaltyNX homebrew overlay reference), **Maulana Alif Ramadhan** (Indonesian GXT mod tested on CarlNX), and the NS3DX+ / CarlNX community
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
- **Third-party libraries & assets**: Libraries in `thirdparty/` and `port/linux/movie/` (`zlib`, `libpng`, `libjpeg`, `dr_mp3`, `pl_mpeg`, etc.), `devkitPro`/`libnx`, `OpenAL Soft`, and **Kenney** Switch input icons (`CC0`) remain under their respective licenses.
