<p align="center">
  <img src="https://files.catbox.moe/51ed1x.jpeg" alt="CarlNX Logo" width="420">
</p>

<h1 align="center">CarlNX</h1>

<p align="center">
  <b>Native Nintendo Switch (HorizonOS / ARM64) port of Grand Theft Auto: San Andreas (PC v1.0)</b><br>
  Built with C++, <code>libnx</code>, <code>GLES2</code>, and <code>OpenAL Soft</code> — based on <a href="https://github.com/Almamu/sa_modern">Almamu/sa_modern</a>.
</p>

<p align="center">
  <b>🚧 Status: v0.3.1 BETA Released | v0.4.0 BETA In Final Polish 🚧</b><br>
  This repository is open to the public for transparency and development tracking. Core gameplay, audio, User Tracks, native Switch controls, HD Rumble, bilingual PC installer, clean shutdown, and diagnostic logging are up and running as we finalize v0.4.0 and push toward v1.0.0.
</p>

---

## ⚠️ Disclaimer & BYOA Policy
- **CarlNX is 100% FREE and open-source.** Do not pay for it or redistribute it behind paywalls.
- **Strict BYOA (Bring Your Own Assets):** No copyrighted Rockstar game assets, no `.nsp` packages, and no Nintendo encryption keys (`prod.keys`) are included in this repository or its GitHub Releases. You must supply your own legally obtained **GTA: San Andreas PC v1.0** game files.
- **Anti-Piracy Support Policy:** Support is only provided for verified legal PC v1.0 installations. Modified or pirated copies are **DWYOR** (Do With Your Own Risk) and void troubleshooting support.
- *"NX"* refers to **Nintendo Switch** (Nintendo's codename for the console), and is not affiliated with any other group.

---

## 📊 Current Status
**Booting, running in-game at 50–60 FPS, playing audio/radio & custom MP3 User Tracks, HD Rumble, clean shutdown, and saving/overwriting on real Nintendo Switch hardware!**

| Component | Status | Notes |
| :--- | :--- | :--- |
| **Boot & Main Menu** | ✅ Working | Boots cleanly on real hardware (Title Takeover) with pre-launch Switch boot menu — auto-scales 720p Handheld / 1080p Docked |
| **In-Game / Free Roam** | ✅ Working | Stable `cdstream` (`pread` + mutex) baseline — **50–60 FPS** open-world performance verified across long play sessions (90+ min to 3+ hours) |
| **New Game Crash Fix** | ✅ Fixed | Resolved via `stream.ini` fallback & `FileMgr` NULL guard |
| **Audio (SFX, Dialogue & Radio)** | ✅ Working | Powered by **OpenAL Soft 1.21.1 + Vorbis** using original PC v1.0 `audio/` files (fixed `CAETrackLoader::ReadTrackHeader` double-free) |
| **User Track Player (MP3/OGG/WAV)** | ✅ Working | Powered by `dr_mp3` + Vorbis + WAV from `sdmc:/switch/CarlNX/user/User Tracks/` |
| **Save / Load & Overwrite (`sdmc:/`)** | ✅ Working | Atomic save & overwrite verified on real hardware — supports all **8 PC v1.0 slots** (`GTASAsf1..8.b`) & `settings.ini` |
| **PC GUI Installer (`v0.4.0`)** | ✅ Ready | Bilingual (**EN / ID**) Windows installer with PC v1.0 validation, 16-stream audio check (`>= 3.0 GB`), chunked SD copy, and install log signing |
| **Joy-Con / Pro Controller & UI** | 🔧 Polishing | GInput-style Joypad lock, **Kenney CC0** icons & vehicle R-button conflict fixed; full console remap (`L3` Crouch), Shop/Gym prompts & 3-arrow NPC lock-on HUD in progress for v0.4.0 |
| **HD Rumble & Debug / Cheat Menu** | 🔧 Upgrading | Native `libnx` HD Rumble working; 2-column Debug Menu with Cheats & Mission/Cutscene Skip (zero FPS overhead when closed) in progress for v0.4.0 |
| **Diagnostic Logger (`carlnx.log`)** | ✅ Working | Crash-safe logger recording 10s telemetry, OpenAL status, User Tracks scans, and save activity (`user/carlnx.log`) |
| **ModLoader & Native CLEO** | 🧪 Experimental | Native ModLoader & CLEO scripting engine currently being experimented on (by **[FuraHan](https://github.com/FuraHan)**) |
| **Clean Exit / Shutdown** | ✅ Working | Verified clean return to `hbmenu` / Home Menu (`[Lifecycle] Clean shutdown completed`) |
| **Intro Movies / Cutscene Video** | ⏸️ Stubbed | Currently skipped via null movie backend |

---

## 🎮 Requirements
- A Nintendo Switch running **Atmosphere CFW**
- **GTA: San Andreas PC v1.0** original game files (including full `audio/` streams `>= 3.0 GB` for SFX & Radio)
- **Recommended Storage:** **A2-rated microSD** formatted as **FAT32** for optimal random-read streaming speed and HorizonOS stability *(A1 / exFAT cards may experience brief hitches during interior transitions)*
- Always launch via **Title Takeover** (hold `R` while launching any installed game) — **Full RAM access is required; Applet Mode is NOT supported**
- Public GitHub Releases distribute **`.nro` only** (works across Switch firmware versions without keygen lock)

---

## 🚀 Setup & Installation

### Option 1: CarlNX Installer (Recommended — Windows)
1. Download `CarlNX_Installer_v0.4.0.exe` and the latest `CarlNX` `.nro` release from GitHub Releases.
2. Launch the installer (supports **EN / ID** language toggle in the top bar).
3. Select your original **GTA: San Andreas PC v1.0** folder and your Switch microSD target folder (`sdmc:/switch/CarlNX/`).
4. The installer automatically validates your v1.0 `gta_sa.exe`, verifies all 16 audio streams, checks SD free space, skips unused `movies/`, copies optional `User Tracks` / `ps2_effects`, and writes `carlnx_install.log`.

### Option 2: Manual Folder Structure
Place the release files and your original PC v1.0 game data inside your SD card like this:

```text
sdmc:/switch/CarlNX/
├── gta_sa.nro               # CarlNX homebrew binary
├── icon.jpg                 # Homebrew icon (also embedded in NRO)
├── README.md
├── LICENSE-CarlNX.md
├── anim/                    # [Required] Copy from PC v1.0
├── audio/                   # [Required] CONFIG, SFX, streams from PC v1.0
├── data/                    # [Required] Copy from PC v1.0
├── models/                  # [Required] Copy from PC v1.0
├── movies/                  # [Optional] Skipped by default
├── text/                    # [Required] Copy from PC v1.0
└── user/
    ├── User Tracks/         # Place custom .mp3 / .ogg / .wav music here
    ├── settings.ini         # Auto-generated on first launch
    ├── carlnx.log           # Runtime diagnostic log (rotates to carlnx.prev.log)
    ├── carlnx_install.log   # Generated by CarlNX Installer for support checks
    └── GTASAsf1..8.b        # Savegame slots (PC v1.0 compatible)
```

---

## 🛠️ Progress & Roadmap

### v0.2.0 BETA (Completed)
- [x] Fix crash on New Game (`stream.ini` fallback & `FileMgr` NULL guard)
- [x] Boot into gameplay on real Switch hardware (Grove Street / Free Roam)
- [x] Atomic Save & Overwrite fix on SD card (`sdmc:/switch/CarlNX/user/`, 8 slots PC v1.0 compatible)
- [x] Implement Audio Subsystem via OpenAL Soft 1.21.1 + Vorbis (SFX, dialogue & in-game Radio)
- [x] Fix MP3 User Track scanning & playback (`dr_mp3` + Vorbis + WAV)
- [x] Lock default controls to Joypad (GInput-style Switch mapping + Right Stick camera out of the box)
- [x] Replace PC keyboard/mouse UI labels with Nintendo Switch prompts & **Kenney** Switch button icons
- [x] Add crash-safe diagnostic logger (`carlnx.log`)
- [x] Closed Beta `.nro` release build

### v0.3.0 / v0.3.1 BETA (Completed)
- [x] Native **HD Rumble** support via `libnx` (Joy-Con & Pro Controller — weapons, explosions, melee & vehicle collisions)
- [x] Built-in **Debug Menu**, HUD tools & pre-launch Switch **Boot Menu** for faster hardware testing
- [x] Updated setup scripts (`setup.bat` / `setup.sh`) & Switch menu options
- [x] Finalized `dr_mp3` & `AEUserRadioTrackManager` patches and fixed `CAETrackLoader::ReadTrackHeader` double-free
- [x] Reverted `cdstream` to stable `v0.2.0` (`pread` + mutex) baseline, fixing `v0.3.0` framedrops & random force closes
- [x] Fixed vehicle **R** button input conflict with handbrake
- [x] Verified clean exit back to `hbmenu` / Home Menu

### v0.4.0 BETA (In Final Polish)
- [x] Bilingual (**EN / ID**) Windows GUI Installer (`CarlNX_Installer_v0.4.0.exe`) with PC v1.0 validation, chunked copy & log signature verification
- [ ] Upgraded 2-column **Debug & Cheat Menu** (Cheats + Mission/Cutscene Skip with zero FPS overhead when closed)
- [ ] Investigate and fix ~2-second hitch/stutter during interior transitions (e.g., CJ's house)
- [ ] Fix 3-arrow NPC Lock-On / health indicator behavior tied to gamepad mode handling
- [ ] Refine default console control layout (full Switch remap + `L3` Crouch) & Shop/Gym/Barbershop button prompt icons

### v0.4.1 BETA (Planned)
- [ ] Embedded custom boot intro screens (CarlNX watermark on EAX screen + Discord QR code on NVIDIA screen — 100% BYOA, zero in-game performance impact)

### v0.6.0 BETA (Planned)
- [ ] Optional **NRO-to-NSP Forwarder** workflow (user-built locally with own keys) enabling HOME Menu icon, Switch User Account picker, and native Screenshot / 30s Video Capture

### Future (v1.0.0 & v1.1.0 RC)
- [ ] Switch-style Controller diagram UI in menu (Joy-Con / Pro Controller layout)
- [ ] Optional PS2-style visual effects (post-stability)
- [ ] Experimental native ModLoader & CLEO support (WIP)
- [ ] **v1.1.0 RC:** Migrate graphics backend from OpenGL (Mesa) to **`deko3d`** for drastically lower CPU overhead and smoother stock-clock performance

---

## 🐛 Bug Reporting
If you encounter crashes, freezes, or audio issues, please include:
1. Your Switch firmware / Atmosphere version, microSD type (A1/A2, FAT32/exFAT), and clock speed (stock vs. OC).
2. Steps to reproduce the issue.
3. Your `carlnx.log` (and `carlnx.prev.log` if it crashed on the previous run) plus `carlnx_install.log` (if installed via CarlNX Installer) from `sdmc:/switch/CarlNX/user/`.

---

## 🤝 Contributing & Testing
We are actively looking for **Beta Testers** (real Switch hardware) and **C++ / Switch Homebrew Developers** to help push CarlNX toward v1.0.0!
- **Discord** *(currently hosted in the NS3DX+ server)*: https://discord.gg/zmZqHVWUhZ
- **Beta Testers:** Join the server and **DM me directly** to apply.
- **Developers:** Feel free to open Issues, submit Pull Requests, or reach out on Discord if you'd like to help with OpenGL/`deko3d`, audio, or input refinements.

---

## 🙏 Credits
- **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** — Modernized C++ GTA: San Andreas PC v1.0 codebase
- **devkitPro / libnx** — Nintendo Switch homebrew toolchain
- **OpenAL Soft** — Audio playback backend
- **[Kenney](https://kenney.nl/assets/input-prompts)** — Nintendo Switch input prompt icons (CC0)
- **dr_mp3 (mackron)** — Single-header MP3 decoder for User Tracks
- **Kishishako Magi / Holymagi (MoeDev / Ganton Project)** — Lead dev, Switch port & maintenance
- **[FuraHan](https://github.com/FuraHan) (NS3DX+)** — Contributor (GInput, experimental native ModLoader & CLEO support)
- **Claude** — AI Contributor (porting, architecture & code assistance)
- **Gemini** — AI Contributor (debugging, telemetry log analysis, code & documentation assistance)
