<p align="center">
  <img src="https://files.catbox.moe/51ed1x.jpeg" alt="CarlNX Logo" width="420">
</p>

<h1 align="center">CarlNX (Project Ganton)</h1>

<p align="center">
  <b>Unofficial Native Nintendo Switch (HorizonOS / ARM64) port of Grand Theft Auto: San Andreas (PC v1.0)</b><br>
  Built with C++, <code>libnx</code>, <code>OpenGL ES 3.2 (Mesa)</code>, and <code>OpenAL Soft</code> — based on the <a href="https://github.com/Almamu/sa_modern">Almamu/sa_modern</a> matching decompilation.
</p>

<p align="center">
  <b>🚀 Status: v0.4.0 BETA Released | v0.4.1 BETA In Progress 🚀</b><br>
  Running natively on real Nintendo Switch hardware at 58–60 FPS (light OC) / 46–52 FPS avg (stock clock) with audio, radio, custom MP3 User Tracks, HD Rumble, optional PS2 Visual Effects, Debug & Cheat Menu, and a bilingual Windows GUI Installer.
</p>

---

## ⚠️ Disclaimer & BYOA Policy
- **CarlNX is 100% FREE, non-commercial, and open-source.** Never pay for it or redistribute it behind paywalls/shortlinks.
- **Strict BYOA (Bring Your Own Assets):** No copyrighted Rockstar game assets, no `.nsp` packages, and no Nintendo encryption keys (`prod.keys`) are included in this repository or its releases. You must supply your own legally obtained **GTA: San Andreas PC v1.0** game files.
- **Anti-Piracy Support Policy:** Troubleshooting support is only provided for verified clean PC v1.0 installations. Pirated or heavily modified copies are **DWYOR** (Do With Your Own Risk).
- *"NX"* refers to **Nintendo Switch** (Nintendo's codename for the console) and is not affiliated with any other group.

---

## 📊 Current Status (`v0.4.0 BETA`)

| Component | Status | Notes |
| :--- | :--- | :--- |
| **Boot & Display** | ✅ Working | Boots cleanly via Title Takeover — auto-scales 720p Handheld / 1080p Docked |
| **In-Game / Free Roam** | ✅ Working | Stable `cdstream` (`pread` + mutex) — **58–60 FPS** (Handheld, light OC) / **46–52 FPS** avg (stock clock) on vanilla PC v1.0; passed 8+ hour stability stress test with 338 MP3 User Tracks |
| **Audio (SFX, Dialogue & Radio)** | ✅ Working | **OpenAL Soft 1.21.1 + Vorbis** using original PC v1.0 `audio/` files (Ogg Vorbis radio stuttering resolved) |
| **User Track Player (MP3/OGG/WAV)** | ✅ Working | Powered by `dr_mp3` + Vorbis + WAV from `sdmc:/switch/CarlNX/user/User Tracks/` |
| **Save / Load & Overwrite (`sdmc:/`)** | ✅ Working | Atomic save & overwrite verified on real hardware — all **8 PC v1.0 slots** (`GTASAsf1..8.b`) & `settings.ini` |
| **PC GUI Installer (`v0.4.0`)** | ✅ Working | Bilingual (**EN / ID**) Windows GUI installer with PC v1.0 validation, 16-stream audio check (`>= 3.0 GB`), 4 MB chunked SD copy, and install log verification |
| **PS2 Visual Effects (Optional)** | ✅ Working | Pure-asset overlay (`timecyc.dat`, `SEABED.IPL`, `effects.fxp`, `effectsPC.txd`) installable via PC Installer with **zero FPS overhead** |
| **2-Column Debug & Cheat Menu** | ✅ Working | Press **`L3 + R3`** to toggle — Vehicle Spawner, Safe Teleport, Cheats, Mission/Cutscene Skip, and throttled live telemetry (zero FPS overhead when closed) |
| **Controls, Combat & HD Rumble** | 🔧 Polishing | Native `libnx` HD Rumble, **Kenney CC0** Switch icons, and 3-triangle NPC lock-on health indicator (`ZL`) working; scoped weapon & prompt hotfixes scheduled for `v0.4.1` |
| **GXT Localization & Manual Mods** | ✅ Working | Direct file-replacement mods (`gta3.img`, textures, data, GXT language mods) work when applied to PC v1.0 data first |
| **CLEO & ModLoader (`.asi`)** | ❌ Not Yet | Not currently supported on Switch (experimental / awaiting community contributors to help port) |
| **Diagnostic Logger (`carlnx.log`)** | ✅ Working | Crash-safe logger recording 10s telemetry, OpenAL status, User Tracks, and lifecycle events (`user/carlnx.log`) |
| **Clean Exit / Shutdown** | ✅ Working | Verified clean exit back to `hbmenu` / HOME Menu (`[Lifecycle] Clean shutdown completed`) |
| **Intro Movies / Cutscene Video** | ⏸️ Stubbed | Skipped by default (deferred to `v0.5.0` / RC evaluation) |

---

## 🎮 Requirements
- A Nintendo Switch running **Atmosphere CFW**
- Original **GTA: San Andreas PC v1.0** game files (including all 16 `audio/streams` files, `>= 3.0 GB`)
- **Title Takeover Required:** Hold **`R`** while launching an installed Switch title to open Homebrew Menu with **Full RAM access**. **Applet Mode (Album) is NOT supported.**
- **Recommended Storage:** **A2-rated microSD** formatted as **FAT32** for best random-read streaming speed and HorizonOS stability
- Official releases distribute **`.nro` only** (firmware-independent, no keygen lock)

---

## 🚀 Setup & Installation

### Option 1: CarlNX PC GUI Installer (Recommended — Windows)
1. Download `CarlNX_v0.4.0_BETA.zip` (Closed Beta / Releases) and extract it.
2. Copy the `switch/` folder to the root of your Nintendo Switch microSD card (`sdmc:/switch/CarlNX/gta_sa.nro`).
3. Run **`CarlNX_Installer_v0.4.0.exe`** on Windows (supports live **EN / ID** language toggle).
4. Select your original **GTA: San Andreas PC v1.0** folder and your Switch microSD target folder (`sdmc:/switch/CarlNX/`).
5. *(Optional)* Toggle **PS2 Visual Effects** and/or select a folder for your **MP3 User Tracks**.
6. Launch **CarlNX** via **Title Takeover**!

### Option 2: Manual Folder Structure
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
    ├── User Tracks/         # Place custom .mp3 / .ogg / .wav music here
    ├── settings.ini         # Auto-generated on first launch
    ├── carlnx.log           # Runtime diagnostic log (rotates to carlnx.prev.log)
    ├── carlnx_install.log   # Generated by CarlNX Installer
    └── GTASAsf1..8.b        # Savegame slots (PC v1.0 compatible)
```

### Quick Controls
- **`L3 + R3`**: Open / Close 2-column **Debug & Cheat Menu**
- **`ZL` / `ZR`**: Aim / Lock-On (with 3-triangle NPC health indicator) & Fire

---

## 🧩 Mod Support FAQ
- **Manual file-replacement mods work!** You can install skin/vehicle replacements in `models/gta3.img`, texture edits, data tweaks, or custom `.gxt` language packs directly on your PC v1.0 files before copying them to your Switch. *(Note: Heavy modded setups are DWYOR and may run around 38–45 FPS.)*
- **CLEO & ModLoader (`.asi`) are NOT supported yet.** Because `.asi` plugins are compiled for Windows x86, native Switch support will require dedicated porting work from contributors.

---

## 🛡️ Antivirus False-Positive Notice & SHA-256 Checksums
`CarlNX_Installer_v0.4.0.exe` is packaged with **PyInstaller (`--onefile`)** without a paid Windows code-signing certificate. As a result, overly aggressive heuristic scanners (currently **1/69 on VirusTotal — `SecureAge` only**; Windows Defender and 68 other engines report clean) may flag it as a false positive.

- You can inspect or run the full open-source installer directly from Python: [`tools/installer/carlnx_installer.py`](tools/installer/carlnx_installer.py)
- We plan to evaluate `--onedir` / Nuitka packaging in `v0.5.0` to eliminate false positives.

**`v0.4.0 BETA` Official SHA-256 Checksums:**

| File | SHA-256 |
| :--- | :--- |
| `CarlNX_Installer_v0.4.0.exe` | `b49a783d6439920fbb4932aa86d2681e321693e0487b705c846fb5328c66af68` |
| `switch/CarlNX/gta_sa.nro` | `8fc1e2eac55c04f910adebbb107ef04a2d8e4b2a7e16bbb20e83fa0d45723f59` |

---

## 🐞 Known Issues (`v0.4.0 BETA`)
- **Targeted for `v0.4.1`**:
  - Gameplay movement can still bleed through while the Debug/Cheat Menu (`L3 + R3`) is open.
  - Rocket Launcher & Sniper Rifle open scope on `ZL`, but pressing `ZR` while scoped does not fire; unscoped shots lack firing audio.
  - Barbershop on-screen quit prompt shows `Y` instead of `A` (actual input: `B = select`, `A = quit`).
  - Vehicle `R` button conflict (Look Right + Handbrake).
- **Targeted for `v0.5.0`**:
  - Periodic ~2.8s hitches / input lag inside silent interiors such as CJ's house (confirmed port-side audio/streaming stall, not an SD format issue).
  - Minor header version string / radio station name formatting quirks in `carlnx.log`.

---

## 🛠️ Progress & Roadmap

### Completed (`v0.2.0` – `v0.4.0 BETA`)
- [x] **v0.2.0**: New Game crash fix, real Switch boot, atomic 8-slot `sdmc:/` saves, OpenAL Soft + Vorbis audio, `dr_mp3` User Tracks, Joypad lock + Kenney Switch icons, `carlnx.log`
- [x] **v0.3.0 – v0.3.1**: Native `libnx` HD Rumble, stable `cdstream` (`pread` + mutex) baseline, `CAETrackLoader` double-free fix, clean exit to `hbmenu` / HOME Menu
- [x] **v0.4.0**: Bilingual (**EN / ID**) Windows GUI Installer (`CarlNX_Installer_v0.4.0.exe`), optional pure-asset **PS2 Visual Effects**, 2-column **Debug & Cheat Menu** (`L3 + R3`), 3-triangle NPC lock-on health indicator, verified GXT localization support, 8+ hour stress-test stability

### Upcoming Milestones
- **v0.4.1 BETA (Active)**
  - [ ] Fix Debug Menu input bleed, scoped Rocket Launcher/Sniper firing & unscoped audio, Barbershop/shop `Y`/`A` prompts, and vehicle `R` button conflict
  - [ ] Embedded custom boot intro screens (`JOIN OUR COMMUNITY` QR screen + optional CMake-gated EAX watermark — 100% BYOA)
- **v0.5.0 BETA (Controls, Audio, Overlays & Stability)**
  - [ ] Full Joy-Con / Pro Controller analog deadzone calibration & PS2 vs. Modern layout options
  - [ ] Investigate & fix silent-interior (CJ's house) ~2.8s stall; polish `48000Hz` OpenAL / `dr_mp3` User Track transitions
  - [ ] **SaltyNX** overlay compatibility (FPS / resolution / frame telemetry for Status Monitor & Ultrahand)
  - [ ] Installer AV false-positive mitigation (`--onedir` / Nuitka) & `movies/` playback evaluation
- **v0.6.0 BETA (Debug Overhaul & Forwarder Workflow)**
  - [ ] Categorized Debug & Cheat Menu + **Ped Spawner / Player Skin Changer** + persistent config saving
  - [ ] Local user-built **NRO-to-NSP Forwarder** documentation (strictly BYO keys; never distributed here)
- **v0.7.0 BETA (Graphics & Frame Pacing)**
  - [ ] Handheld (720p) & Docked (1080p) frame-pacing & stock-clock performance tuning
- **v0.8.0 – v1.0.0 (Feature Freeze, RC & Stable)**
  - [ ] Full storyline mission sweep, custom button remapping, optional **Gyro Aiming** (`libnx` six-axis) evaluation
- **v1.0.1 (Multi-Language / CJK Support)**
  - [ ] UTF-8/GBK support in `CText` + dynamic TTF font atlas (`stb_truetype` / FreeType) for CJK/Cyrillic GXT mods
- **v1.2.0 (PS2 Menu Style)**
  - [ ] Selective upstream backport of **PlayStation 2 Menu Style** + Display Settings layout with safe GXT fallbacks
- **Long-Term / Research**
  - [ ] Evaluate **`deko3d`** graphics backend migration & community-assisted CLEO/ModLoader porting

---

## 🐛 Bug Reporting
When reporting crashes, freezes, or audio bugs, please include:
1. Switch firmware / Atmosphere version, microSD card details, and clock profile (stock vs. OC).
2. Clear steps to reproduce the issue.
3. Your `carlnx.log` (and `carlnx.prev.log` if it crashed) plus `carlnx_install.log` from `sdmc:/switch/CarlNX/user/`.

---

## 🤝 Community & Contributing
We welcome **real-hardware Beta Testers** and **C++ / Switch Homebrew Developers**! Please read [`CONTRIBUTING.md`](CONTRIBUTING.md) before opening a Pull Request.
- **Discord** *(hosted in NS3DX+ / CarlNX)*: https://discord.gg/zmZqHVWUhZ
- **WhatsApp Channel**: https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L
- **WhatsApp Group**: https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H

---

## 🙏 Credits
- **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** — Matching C++ decompilation of GTA: San Andreas PC v1.0
- **devkitPro / libnx** — Nintendo Switch homebrew toolchain
- **OpenAL Soft** — Audio playback backend
- **[Kenney](https://kenney.nl/assets/input-prompts)** — Nintendo Switch input prompt icons (CC0)
- **dr_mp3 (mackron)** — Single-header MP3 decoder for User Tracks
- **Kishishako Magi / Holymagi (MoeDev / Project Ganton)** — Lead dev, Switch port & maintenance
- **[FuraHan](https://github.com/FuraHan) (NS3DX+)** — Contributor & beta testing (GInput, experimental ModLoader/CLEO research)
- **Beta Testers & Community** — **Poro**, **multifucctional**, **StevensND** (SaltyNX tip), **Maulana Alif Ramadhan** (Indonesian GXT mod tested on CarlNX), and the NS3DX+ / CarlNX community
- **Claude** — AI Contributor (porting, architecture & code assistance)
- **Gemini** — AI Contributor (debugging, telemetry log analysis & documentation)