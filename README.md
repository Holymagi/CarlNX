<p align="center">
  <img src="https://files.catbox.moe/51ed1x.jpeg" alt="CarlNX Logo" width="420">
</p>

<h1 align="center">CarlNX</h1>

<p align="center">
  <b>Native Nintendo Switch (HorizonOS / ARM64) port of Grand Theft Auto: San Andreas (PC v1.0)</b><br>
  Built with C++, <code>libnx</code>, <code>GLES2</code>, and <code>OpenAL Soft</code> — based on <a href="https://github.com/Almamu/sa_modern">Almamu/sa_modern</a>.
</p>

<p align="center">
  <b>🚧 Status: v0.2.0 BETA Released | v0.3.0 BETA In Active Development 🚧</b><br>
  This repository is open to the public for transparency and development tracking. Core gameplay, audio, User Tracks, native Switch controls, HD Rumble, and diagnostic logging are up and running while we polish stability and features toward v0.3.0 and v1.0.0.
</p>

---

## ⚠️ Disclaimer
- **CarlNX is 100% FREE and open-source.** Do not pay for it or redistribute it behind paywalls.
- **No copyrighted game assets are included** in this repository or release. You must supply your own legally obtained **GTA: San Andreas PC v1.0** game files.
- *"NX"* refers to **Nintendo Switch** (Nintendo's codename for the console), and is not affiliated with any other group.

---

## 📊 Current Status (v0.2.0 BETA → v0.3.0 WIP)
**Booting, running in-game, playing audio/radio & custom MP3 User Tracks, HD Rumble, and saving/overwriting on real Nintendo Switch hardware!**

| Component | Status | Notes |
| :--- | :--- | :--- |
| **Boot & Main Menu** | ✅ Working | Boots cleanly on real hardware (Title Takeover) with pre-launch Switch boot menu — auto-scales 720p Handheld / 1080p Docked |
| **In-Game / Free Roam** | ✅ Working | Tested in Grove Street & Free Roam — **46–60 FPS on stock Switch clock** (smoother with light OC via `sys-clk`) |
| **New Game Crash Fix** | ✅ Fixed | Resolved via `stream.ini` fallback & `FileMgr` NULL guard |
| **Audio (SFX, Dialogue & Radio)** | ✅ Working | Powered by **OpenAL Soft 1.21.1 + Vorbis** using original PC v1.0 `audio/` files *(minor radio skipping being fixed in v0.3.0)* |
| **User Track Player (MP3/OGG/WAV)** | ✅ Working | Powered by `dr_mp3` + Vorbis + WAV from `sdmc:/switch/CarlNX/user/User Tracks/` |
| **Save / Load & Overwrite (`sdmc:/`)** | ✅ Working | Atomic save & overwrite verified on real hardware — supports all **8 PC v1.0 slots** (`GTASAsf1..8.b`) & `settings.ini` |
| **Joy-Con / Pro Controller & UI** | 🔧 Polishing | GInput-style Joypad lock & **Kenney CC0** icons working; natural console layout, Shop/Gym prompts & NPC lock-on HUD arriving in v0.3.0 |
| **HD Rumble & Debug Menu** | ✅ Implemented | Native `libnx` HD Rumble (weapons, explosions, vehicle impacts, melee) & in-game Debug Menu / HUD tools added in `main` *(testing for v0.3.0)* |
| **Diagnostic Logger (`carlnx.log`)** | ✅ Working | Crash-safe logger recording 10s telemetry, OpenAL status, User Tracks scans, and save activity (`user/carlnx.log`) |
| **ModLoader & Native CLEO** | 🧪 Experimental | Native ModLoader & CLEO scripting engine currently being experimented on (by **[FuraHan](https://github.com/FuraHan)**) |
| **Clean Exit / Shutdown** | ⏳ Testing | Verifying clean return to `hbmenu` / Home Menu |
| **Intro Movies / Cutscene Video** | ⏸️ Stubbed | Currently skipped via null movie backend |

---

## 🎮 Requirements
- A Nintendo Switch running **Atmosphere CFW**
- **GTA: San Andreas PC v1.0** original game files (including `audio/` for SFX & Radio)
- Always launch via **Title Takeover** (hold `R` while launching any installed game) — **Full RAM access is required; Applet Mode is NOT supported**

---

## 📁 Folder Structure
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
├── movies/                  # [Optional] Copy from PC v1.0
├── text/                    # [Required] Copy from PC v1.0
└── user/
    ├── User Tracks/         # Place custom .mp3 / .ogg / .wav music here
    ├── settings.ini         # Auto-generated on first launch
    ├── carlnx.log           # Diagnostic log (rotates to carlnx.prev.log)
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

### v0.3.0 BETA (In Progress)
- [x] Native **HD Rumble** support via `libnx` (Joy-Con & Pro Controller — weapons, explosions, melee & vehicle collisions)
- [x] Built-in **Debug Menu**, HUD tools & pre-launch Switch **Boot Menu** for faster hardware testing
- [x] Updated setup scripts (`setup.bat` / `setup.sh`) & Switch menu options
- [ ] Fix NPC Lock-On health indicator triangles not rendering on Switch OpenGL backend
- [ ] Refine default console control layout (natural Switch mapping + `L3` Crouch)
- [ ] Fix mismatched Shop/Gym/Barbershop button prompt icons
- [ ] Fix long freezes in interiors / free roam & radio audio skipping on stock clocks using `carlnx.log` telemetry
- [ ] Verify clean exit back to `hbmenu` / Home Menu

### Future (v1.0.0 & v1.1.0 RC)
- [ ] Switch-style Controller diagram UI in menu (Joy-Con / Pro Controller layout)
- [ ] Optional PS2-style visual effects (post-stability)
- [ ] Experimental native ModLoader & CLEO support (WIP)
- [ ] **v1.1.0 RC:** Migrate graphics backend from OpenGL (Mesa) to **`deko3d`** for drastically lower CPU overhead and smoother stock-clock performance

---

## 🐛 Bug Reporting
If you encounter crashes, freezes, or audio issues, please include:
1. Your Switch firmware / Atmosphere version and clock speed (stock vs. OC).
2. Steps to reproduce the issue.
3. Your `carlnx.log` (and `carlnx.prev.log` if it crashed on the previous run) from `sdmc:/switch/CarlNX/user/`.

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
- **Holymagi (MoeDev)** — Lead dev, Switch port & maintenance
- **[FuraHan](https://github.com/FuraHan) (NS3DX+)** — Contributor (GInput, experimental native ModLoader & CLEO support)
