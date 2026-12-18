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
  <a href="https://github.com/Holymagi/CarlNX/releases/tag/v0.4.1-beta">
    <img src="https://img.shields.io/badge/Release-v0.4.1%20BETA-brightgreen?style=for-the-badge&logo=github" alt="v0.4.1 BETA">
  </a>
  <a href="LICENSE">
    <img src="https://img.shields.io/badge/License-GPL--3.0--or--later-orange?style=for-the-badge" alt="GPL-3.0-or-later">
  </a>
  <img src="https://img.shields.io/badge/Platform-Nintendo%20Switch-E60012?style=for-the-badge&logo=nintendoswitch&logoColor=white" alt="Nintendo Switch">
  <img src="https://img.shields.io/badge/Policy-100%25%20Free%20%7C%20BYOA-blue?style=for-the-badge" alt="Free & BYOA">
  <a href="https://discord.gg/zmZqHVWUhZ">
    <img src="https://img.shields.io/badge/Discord-Join%20Community-5865F2?style=for-the-badge&logo=discord&logoColor=white" alt="Discord">
  </a>
</p>

<p>
  <a href="#-download--setup">Download & Setup</a> •
  <a href="#-current-status-v041-beta">Status</a> •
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

## ✨ Highlights (`v0.4.1 BETA`)
- **Controller & Combat Fixes:** Restored Rocket Launcher / Sniper Rifle scoped firing (`ZL` + `ZR`), heat-seeker lock-on, and quick-fire audio; fixed Debug Menu (`L3 + R3`) input bleed; split Vehicle Look Right (`R`) and Handbrake (`A`) with auto-migration; aligned Barbershop, Wardrobe/Gym, Mod Shop, and Wager prompts.
- **Native Intro Splash & Community QR (100% BYOA):** PC Installer `v0.4.1` auto-patches the target `models/txd/loadscs.txd` (`1024×1024` uncompressed BGRA via `carlnx_txd_patcher.py`) so both the CarlNX watermark and sharp 1:1 Community QR render natively through RenderWare without GL blackscreen conflicts.
- **Cleaner PC GUI Installer (`v0.4.1`):** Open-source bilingual (**EN / ID**) Windows installer built without UPX (`--noupx`) to reduce AV false positives, with refined piracy/audio validation (`>= 2.4 GB`, word-boundary checks, `unins000` removed) so clean Steam/downgraded installs pass without false flags.
- **Unified `v0.4.1` Telemetry & Crash-Safe Logging:** Synced startup banner (`CarlNX v0.4.1 BETA`) with automatic `carlnx.log` → `carlnx.prev.log` rotation.
- **58–60 FPS** in Handheld mode (light OC) / **46–52 FPS avg** on stock clock with **8+ hour stress-tested stability**, 338 MP3 User Tracks (`dr_mp3`), optional **PS2 Visual Effects** (zero FPS hit), native `libnx` **HD Rumble**, and **Kenney CC0** Switch icons.

---

## 📊 Current Status (`v0.4.1 BETA`)

| Component | Status | Details |
| :--- | :---: | :--- |
| **Boot & Display** | ✅ | Boots cleanly via Title Takeover; auto-scales **720p Handheld / 1080p Docked**; native RenderWare intro splashes |
| **In-Game / Free Roam** | ✅ | Stable `cdstream` (`pread` + mutex); 58–60 FPS (light OC) / 46–52 FPS avg (stock) |
| **Audio (SFX, Dialogue & Radio)** | ✅ | **OpenAL Soft 1.21.1 + Vorbis** using original PC v1.0 `audio/` files |
| **User Track Player** | ✅ | Supports `.mp3` (`dr_mp3`), `.ogg`, and `.wav` in `user/User Tracks/` |
| **Save / Load & Overwrite** | ✅ | Atomic `sdmc:/` saves — all **8 PC v1.0 slots** (`GTASAsf1..8.b`) & `settings.ini` |
| **PC GUI Installer (`v0.4.1`)** | ✅ | Bilingual **EN / ID** Windows installer (`--noupx`), PC v1.0 & 16-stream (`>= 2.4 GB`) checks, BYOA `loadscs.txd` splash patcher |
| **PS2 Visual Effects** | ✅ | Optional pure-asset pack (`timecyc.dat`, `SEABED.IPL`, `effects.fxp`, `effectsPC.txd`) |
| **Debug & Cheat Menu** | ✅ | Press **`L3 + R3`** — input bleed fixed, zero FPS overhead when closed |
| **Controls, Combat & Rumble** | ✅ | HD Rumble, Switch icons, `ZL` lock-on, scoped weapons (`ZL` + `ZR`), split `R`/`A` vehicle controls & shop prompts |
| **Manual Mods & GXT** | ✅ | Direct file-replacement mods (`gta3.img`, textures, data, `.gxt`) supported |
| **CLEO & ModLoader (`.asi`)** | ❌ | Not yet supported on Switch (awaiting community porting contributors) |
| **Diagnostic Logger & Exit** | ✅ | Crash-safe `user/carlnx.log` (`carlnx.prev.log` rotation) & verified clean exit to `hbmenu` / HOME Menu |
| **Intro / Cutscene Videos** | ⏸️ | Skipped by default (deferred to `v0.5.0` / RC evaluation) |

---

## 🚀 Download & Setup

### Requirements
- Nintendo Switch running **Atmosphere CFW**
- Original **GTA: San Andreas PC v1.0** game files (including all 16 `audio/streams` files, `>= 2.4 GB`)
- **Recommended Storage:** **A2-rated microSD** formatted as **FAT32** for optimal random-read streaming speed and HorizonOS stability
- Official releases distribute **`.nro` only** (firmware-independent, no keygen lock)

### Option 1: PC GUI Installer (Recommended — Windows)
1. Download **`CarlNX_v0.4.1_BETA.zip`** from the [**v0.4.1 BETA GitHub Release**](https://github.com/Holymagi/CarlNX/releases/tag/v0.4.1-beta) and extract it.
2. Copy the `switch/` folder to the root of your Switch microSD card (`sdmc:/switch/CarlNX/gta_sa.nro`).
3. Run **`CarlNX_Installer_v0.4.1.exe`** on Windows (supports live **EN / ID** language toggle).
4. Select your original **GTA: San Andreas PC v1.0** folder and your Switch SD target folder (`sdmc:/switch/CarlNX/`).
   - *Note:* The installer automatically patches the copied `models/txd/loadscs.txd` on your SD card with the CarlNX intro watermark & Community QR (your original PC files are never modified).
5. *(Optional)* Toggle **PS2 Visual Effects** and/or select your **MP3 User Tracks** folder.
6. Launch **CarlNX** via **Title Takeover**!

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
    ├── settings.ini         # Auto-generated on first launch
    ├── carlnx.log           # Runtime diagnostic log (rotates to carlnx.prev.log)
    ├── carlnx_install.log   # Generated by CarlNX Installer
    └── GTASAsf1..8.b        # Savegame slots (PC v1.0 compatible)
```

</details>

### Quick Controls
- **`L3 + R3`**: Open / Close 2-column **Debug & Cheat Menu**
- **`ZL` / `ZR`**: Aim / Lock-On (with 3-triangle NPC health indicator) & Fire *(On-Foot, including scoped weapons)*; Brake/Reverse & Accelerate *(Vehicle)*
- **`L` / `R` / `A` (Vehicle)**: Look Left (`L`), Look Right (`R`), Look Behind (`L + R`), Handbrake (`A`)

---

## 🏗️ Architecture & Building from Source

CarlNX preserves upstream desktop compatibility while isolating Nintendo Switch (`#ifdef __SWITCH__`) code into clean platform layers:
- **Engine & Game Core (`src/Game/`)**: Compiles strictly under `-std=gnu++98` (matching `sa_modern`).
- **HorizonOS C11 Isolation (`port/linux/platform/switch_boot.c`)**: Isolates `libnx` headers, system queries, and `HidVibrationDeviceHandle` HD Rumble behind `extern "C"` hooks to avoid C++98/C11 ABI conflicts.
- **Graphics, Streaming & Audio (`port/linux/`)**: SDL2 + Mesa `libdrm_nouveau` OpenGL ES 3.2 (RWMBR), `pread` + mutex async `cdstream`, OpenAL Soft 1.21.1 + Vorbis + `dr_mp3` User Tracks.
- **Open-Source BYOA Tooling (`tools/installer/`)**: Cross-auditable Python (`CustomTkinter` + `Pillow`) installer and RenderWare `.txd` splash patcher.

### Cross-Compiling `.nro` with devkitPro (`devkitA64`)
Install **devkitPro** (`switch-dev`, `switch-sdl2`, `switch-mesa`, `switch-openal`, `switch-libvorbis`, `switch-libpng`, `switch-libjpeg-turbo`, `switch-zlib`), then run:

```bash
cmake -S port/linux -B build/switch \
  -DCMAKE_TOOLCHAIN_FILE=/opt/devkitpro/cmake/devkitA64.cmake \
  -DGTASA_PORT_AUDIO=openal \
  -DGTASA_PORT_USERTRACKS=drmp3 \
  -DCARLNX_BETA_BUILD=ON

cmake --build build/switch --target gta_sa_nro -j$(nproc)
```

Output binary: `build/switch/gta_sa.nro`. See [`CONTRIBUTING.md`](CONTRIBUTING.md) for code style, branch workflow, and PR guidelines.

---

## 🧩 Mod Support FAQ
- **Do manual file-replacement mods work?**
  **Yes.** Skin/vehicle replacements in `models/gta3.img`, texture edits, data tweaks, and custom `.gxt` language packs work when applied directly to your PC v1.0 files before copying to your Switch. *(Heavy modded setups are DWYOR and typically run around 38–45 FPS.)*
- **Are CLEO and ModLoader (`.asi`) supported?**
  **Not yet.** `.asi` plugins are compiled for Windows x86, so native Switch support requires dedicated porting work from contributors.

---

## 🛡️ Antivirus Notice & SHA-256 Checksums

> [!NOTE]
> **`CarlNX_Installer_v0.4.1.exe` False-Positive Info:** The Windows installer is packaged with **PyInstaller (`--onefile --noupx`)** without a paid code-signing certificate. UPX compression has been disabled in `v0.4.1` to minimize heuristic false positives *(VirusTotal result: `2/69` (`SecureAge` & `SentinelOne Static ML` heuristic/AI))*.
> You can always inspect or run the open-source script directly via Python: [`tools/installer/carlnx_installer.py`](tools/installer/carlnx_installer.py) (and [`tools/installer/carlnx_txd_patcher.py`](tools/installer/carlnx_txd_patcher.py)). Further packaging improvements (`--onedir` / Nuitka) are planned for `v0.5.0`.

| File (`v0.4.1 BETA`) | SHA-256 |
| :--- | :--- |
| `CarlNX_Installer_v0.4.1.exe` | `da14bcdf4168b74a47b4a858b6f1bd61a8d8a5e613b92a91ea6ab9ffd6654529` |
| `switch/CarlNX/gta_sa.nro` | `3a2816806ec931ca1228423dbbed9cc6d49d621e5eeec21a2b98ca1bea167de5` |

---

## 🐞 Known Issues

### Targeted for `v0.5.0`
- Periodic ~2.8s hitches / input lag inside silent interiors such as CJ's house (confirmed port-side audio/streaming stall, not an SD card format issue).
- Minor radio station name formatting quirk in `carlnx.log`.

---

## 🛠️ Roadmap

### Active & Upcoming
- **`v0.5.0 BETA` (Controls, Audio, Interior Stability & Overlays)**
  - [ ] Investigate & fix ~2.8s silent-interior stall (CJ's house); polish `48000Hz` OpenAL / `dr_mp3` User Track sample-rate transitions
  - [ ] Full Joy-Con / Pro Controller 2D radial deadzone calibration & PS2 vs. Modern layout toggle
  - [ ] **SaltyNX** overlay compatibility (FPS / resolution / frame telemetry for Status Monitor & Ultrahand)
  - [ ] Installer AV false-positive mitigation (`--onedir` / Nuitka) & `movies/` playback evaluation
- **`v0.6.0 BETA` (Debug Overhaul & Forwarder Workflow)**
  - [ ] Categorized Debug & Cheat Menu + **Ped Spawner / Player Skin Changer** + persistent config saving
  - [ ] Handheld touchscreen menu support & local user-built **NRO-to-NSP Forwarder** documentation (strictly BYO keys; never distributed here)
- **`v0.7.0 BETA` (Graphics & Frame Pacing)**
  - [ ] Handheld (720p) & Docked (1080p) frame-pacing, render-queue stall reduction, and stock-clock performance tuning
- **`v0.8.0 – v1.0.0` (Feature Freeze, RC & Stable)**
  - [ ] Full storyline mission sweep, custom button remapping, optional **Gyro Aiming** (`libnx` six-axis) evaluation
- **`v1.0.1` (CJK / Multi-Language Support)**
  - [ ] UTF-8/GBK support in `CText` + dynamic TTF font atlas (`stb_truetype` / FreeType)
- **`v1.2.0` (PS2 Menu Style)**
  - [ ] Selective upstream backport of **PlayStation 2 Menu Style** + Display Settings layout with safe GXT fallbacks
- **Long-Term Research**
  - [ ] Evaluate **`deko3d`** graphics backend migration & community-assisted CLEO/ModLoader porting

<details>
<summary><b>Completed Releases (v0.2.0 – v0.4.1 BETA)</b></summary>

- [x] **`v0.2.0 BETA`**: New Game crash fix, real Switch boot, atomic 8-slot `sdmc:/` saves, OpenAL Soft + Vorbis audio, `dr_mp3` User Tracks, Joypad lock + Kenney Switch icons, `carlnx.log`
- [x] **`v0.3.0 – v0.3.1 BETA`**: Native `libnx` HD Rumble, stable `cdstream` (`pread` + mutex) baseline, `CAETrackLoader` double-free fix, clean exit to `hbmenu` / HOME Menu
- [x] **`v0.4.0 BETA`**: Bilingual (**EN / ID**) Windows GUI Installer, optional pure-asset **PS2 Visual Effects**, 2-column **Debug & Cheat Menu** (`L3 + R3`), 3-triangle NPC lock-on health indicator, verified GXT localization support, 8+ hour stress-test stability
- [x] **`v0.4.1 BETA`**: Debug Menu input bleed fix, split vehicle `R`/`A` controls with auto-migration, Barbershop/Mod Shop/Wager prompt fixes, scoped weapon firing (`ZL` + `ZR`) & quick-fire audio fix, unified `0.4.1` version & `carlnx.prev.log` rotation, native RenderWare intro splash & sharp 1:1 Community QR via BYOA TXD patcher, and `--noupx` installer with false-report fixes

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
- **[Kenney](https://kenney.nl/assets/input-prompts)** — Nintendo Switch input prompt icons (`CC0`)
- **dr_mp3 (mackron)** — Single-header MP3 decoder for User Tracks
- **Kishishako Magi / Holymagi (MoeDev / Project Ganton)** — Lead developer, Nintendo Switch port & maintenance
- **[FuraHan](https://github.com/FuraHan) (NS3DX+)** — Contributor & beta testing (GInput, experimental ModLoader/CLEO research)
- **Beta Testers & Community** — **Poro**, **multifucctional**, **StevensND** (SaltyNX tip), **Maulana Alif Ramadhan** (Indonesian GXT mod tested on CarlNX), and the NS3DX+ / CarlNX community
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
