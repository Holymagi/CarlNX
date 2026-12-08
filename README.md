<p align="center">
  <img src="https://files.catbox.moe/x90hh6.jpg" alt="CarlNX Logo" width="420">
</p>

<h1 align="center">CarlNX</h1>

<p align="center">
  <b>Native Nintendo Switch (HorizonOS / ARM64) port of Grand Theft Auto: San Andreas (PC v1.0)</b><br>
  Built with C++, <code>libnx</code>, <code>GLES2</code>, and <code>OpenAL Soft</code> — based on <a href="https://github.com/Almamu/sa_modern">Almamu/sa_modern</a>.
</p>

<p align="center">
  <b>🚧 Status: Active Development (Pre-Beta / WIP) 🚧</b><br>
  This repository is open to the public for transparency and development tracking. Expect rough edges while native Switch controls, UI prompts, and final stability checks are being wrapped up for the Beta release.
</p>

---

## ⚠️ Disclaimer
- **CarlNX is 100% FREE and open-source.** Do not pay for it or redistribute it behind paywalls.
- **No copyrighted game assets are included** in this repository. You must supply your own legally obtained **GTA: San Andreas PC v1.0** game files.
- *"NX"* refers to **Nintendo Switch** (Nintendo's codename for the console), and is not affiliated with any other group.

---

## 📊 Current Status (WIP / Pre-Beta)
**Booting, running in-game, playing audio/radio, and saving/loading on real Nintendo Switch hardware!**

| Component | Status | Notes |
| :--- | :--- | :--- |
| **Boot & Main Menu** | ✅ Working | Boots cleanly on real hardware (Title Takeover) |
| **In-Game / Free Roam** | ✅ Working | Tested in Grove Street & Free Roam — **46–60 FPS on stock Switch clock** (smoother with light OC via `sys-clk`) |
| **New Game Crash Fix** | ✅ Fixed | Resolved via `stream.ini` fallback & `FileMgr` NULL guard |
| **Audio (SFX, Dialogue & Radio)** | ✅ Working | Powered by **OpenAL Soft 1.21.1 + Vorbis** using original PC v1.0 `audio/` files (with missing-folder safety guard) |
| **Save / Load (`sdmc:/`)** | ✅ Working | Verified on real hardware SD card — supports all **8 PC v1.0 slots** (`user/GTASAsf1.b` – `GTASAsf8.b`) & `gta_sa.set` |
| **Joy-Con / Pro Controller & UI** | 🔧 WIP | Implementing GInput-style Joypad lock (Right Stick camera), Switch button labels, and **Kenney** Nintendo Switch input prompt icons |
| **ModLoader & Native CLEO** | 🧪 Experimental | Native ModLoader & CLEO scripting engine currently being experimented on (by **[FuraHan](https://github.com/FuraHan)**) |
| **Clean Exit / Shutdown** | ⏳ Testing | Verifying clean return to `hbmenu` / Home Menu |
| **User Track Player (MP3)** | ⏸️ Deferred | `dr_mp3` decoder integrated in code, but track scanning currently hangs — fix planned post-beta |
| **Intro Movies / Cutscene Video** | ⏸️ Stubbed | Currently skipped via null movie backend |

---

## 🎮 Requirements
- A Nintendo Switch running **Atmosphere CFW**
- **GTA: San Andreas PC v1.0** original game files (including `audio/` for SFX & Radio)
- Always launch via **Title Takeover** (hold `R` while launching any installed game) — **Applet Mode is NOT supported**

---

## 📁 Folder Structure
Place the `.nro` and your original PC v1.0 game files inside your SD card like this:

```text
sdmc:/switch/CarlNX/
├── gta_sa.nro          # (or CarlNX.nro)
├── anim/
├── audio/              # CONFIG, SFX, streams from PC v1.0
├── data/
├── models/
├── movies/
├── text/
├── user/               # Save files (GTASAsf1.b–8.b) & settings (gta_sa.set)
└── ... (remaining PC v1.0 root files)
```

---

## 🛠️ Progress & Roadmap

### Core & Stability
- [x] Fix crash on New Game (`stream.ini` fallback & `FileMgr` NULL guard)
- [x] Boot into gameplay on real Switch hardware (Grove Street / Free Roam — 46–60 FPS stock clock)
- [x] Verify Save & Load functionality on SD card (`sdmc:/switch/CarlNX/user/`, 8 slots PC v1.0 compatible)
- [ ] Verify clean exit back to `hbmenu` / Home Menu

### Audio & Controls
- [x] Implement Audio Subsystem via OpenAL Soft 1.21.1 + Vorbis (SFX, dialogue & in-game Radio)
- [ ] Lock default controls to Joypad (GInput-style Switch mapping + Right Stick camera out of the box)
- [ ] Replace PC keyboard/mouse UI labels with Nintendo Switch prompts & **Kenney** Switch button icons
- [ ] Fix MP3 User Track scanning hang (`dr_mp3` — post-beta)

### Polish, Modding & Release
- [ ] Switch-style Controller diagram UI in menu (Joy-Con / Pro Controller layout)
- [ ] Optional PS2-style visual effects (post-stability)
- [ ] Experimental native ModLoader & CLEO support (WIP)
- [ ] Beta Test `.nro` release build

---

## 💬 Community & Testing
Want to follow CarlNX development or apply as a tester?
- **Discord** *(still hosted in the NS3DX+ server for now)*: https://discord.gg/zmZqHVWUhZ
- **Alpha / Beta Testers:** Join the server and **DM me directly** to apply.

---

## 🙏 Credits
- **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** — Modernized C++ GTA: San Andreas PC v1.0 codebase
- **devkitPro / libnx** — Nintendo Switch homebrew toolchain
- **OpenAL Soft** — Audio playback backend
- **[Kenney](https://kenney.nl/assets/input-prompts)** — Nintendo Switch input prompt icons (CC0)
- **dr_mp3 (mackron)** — Single-header MP3 decoder for User Tracks
- **Holymagi (MoeDev)** — Lead dev, Switch port & maintenance
- **[FuraHan](https://github.com/FuraHan) (NS3DX+)** — Contributor (GInput, experimental native ModLoader & CLEO support)
