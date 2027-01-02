<div align="center">

<img src="https://files.catbox.moe/51ed1x.jpeg" alt="CarlNX Logo" width="420">

<h1>CarlNX (Project Ganton)</h1>

<p>
  <b>🇬🇧 English</b> • <a href="README_ID.md">🇮🇩 Bahasa Indonesia</a> • <a href="README_ZH.md">🇨🇳 中文</a> • <a href="README_RU.md">🇷🇺 Русский</a>
</p>

<p>
  <b>A native ARM64 Nintendo Switch (<code>libnx</code>) port of Grand Theft Auto: San Andreas (PC v1.0)</b><br>
  Free, open source, and strictly BYOA: you bring your own game files.<br>
  Based on the <a href="https://github.com/Almamu/sa_modern">Almamu/sa_modern</a> matching decompilation.
</p>

<p>
  <a href="https://github.com/Holymagi/CarlNX/releases/tag/v1.0.2">
    <img src="https://img.shields.io/badge/Release-v1.0.2%20Stable-brightgreen?style=for-the-badge&logo=github" alt="v1.0.2 Stable">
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
    <img src="https://img.shields.io/badge/Support-Tako%20(Worldwide%20%2F%20PayPal)-FF5E5B?style=for-the-badge&logo=heart&logoColor=white" alt="Support on Tako (Worldwide & Indonesia)">
  </a>
  <a href="https://ko-fi.com/gantonproject">
    <img src="https://img.shields.io/badge/Support-Ko--fi-FF6433?style=for-the-badge&logo=kofi&logoColor=white" alt="Support on Ko-fi">
  </a>
</p>

<p>
  <a href="#requirements">Requirements</a> •
  <a href="#installation">Installation</a> •
  <a href="#features">Features</a> •
  <a href="#controls">Controls</a> •
  <a href="#settingsini">settings.ini</a> •
  <a href="#troubleshooting--faq">Troubleshooting</a> •
  <a href="#reporting-a-bug">Report a Bug</a> •
  <a href="#building-from-source">Build</a> •
  <a href="#community--credits">Credits</a>
</p>

</div>

---

CarlNX runs the PC version of San Andreas directly on the Switch as a homebrew app (`gta_sa.nro`). It is not an emulator, a streaming client, or the Mobile / Definitive Edition port. The game code is compiled for the Switch's ARM64 processor and uses `libnx`, OpenGL ES (Mesa), and OpenAL Soft.

> [!WARNING]
> **No game files are included.** CarlNX contains no Rockstar Games / Take-Two Interactive data, executables, `.nsp` packages, or keys. You need your own legally obtained copy of GTA: San Andreas for PC.
>
> CarlNX is free. If you paid for it, you were scammed. "NX" is only Nintendo's codename for the Switch; the project is not affiliated with any other group.

---

## Requirements

### Console
- A Nintendo Switch running **Atmosphère**.
- A microSD card formatted as **FAT32**, A2-rated if possible, with about 5 GB free. Avoid **exFAT**: on homebrew consoles it is much more prone to corrupted files after a crash or a sudden power-off.
- Launch through **Title Takeover**, not the Album. See [Launching](#launching).

### Game files
> [!IMPORTANT]
> **Use clean, unmodified files from the original PC version 1.0.**

| Your copy | Works? |
| :--- | :--- |
| Original PC **v1.0**, clean and without mods | ✅ Yes |
| Your own PC v1.01 / v2.0 disc, Steam, or Rockstar Games Launcher copy | ✅ After downgrading it to v1.0. See the [dump guide](readme-dump.md) |
| "Ripped", "repack", or "lite" copies, or packs with mods already installed | ❌ No. Audio and other files are often missing, shrunk, or changed |
| Android, iOS, PS2, or Xbox version | ❌ No |
| The Trilogy – The Definitive Edition | ❌ No |

A complete `audio` folder is at least 2.4 GB and has all 16 files in `audio/streams`.

**New to this?** The step-by-step dump guide covers DVD, Steam, and Rockstar Games Launcher copies: [🇬🇧 English](readme-dump.md) • [🇮🇩 Bahasa Indonesia](readme-dump_ID.md) • [🇨🇳 中文](readme-dump_ZH.md) • [🇷🇺 Русский](readme-dump_RU.md)

---

## Installation

### First install, with the PC installer (Windows)
The installer checks your PC copy, including the sound files, and copies it to the SD card together with `gta_sa.nro`.

1. Download `CarlNX_v1.0.0.zip` from the [v1.0.0 release](https://github.com/Holymagi/CarlNX/releases/tag/v1.0.0). Extract it, then extract `CarlNX_Installer_v1.0.0_win64.zip` inside it. Keep the `_internal` folder next to `CarlNX_Installer.exe`.
2. Run `CarlNX_Installer.exe`. Choose your clean PC v1.0 folder and the target folder `sdmc:/switch/CarlNX/`. Your PC files are never changed; the copy on the SD card gets a CarlNX notice on its loading screen (`models/txd/loadscs.txd`).
3. Download `gta_sa.nro` from the [v1.0.2 release](https://github.com/Holymagi/CarlNX/releases/tag/v1.0.2) and replace `sdmc:/switch/CarlNX/gta_sa.nro` with it. The installer is still version `v1.0.0`, and the `gta_sa.nro` it copies is too.

**Linux (x86-64):** [`tools/installer/build_linux.sh`](tools/installer/build_linux.sh) builds the same installer as an `.AppImage` and a `.tar.gz` (needs `podman` or `docker`).

### First install, by hand
Copy the folders from your clean PC v1.0 game so the SD card looks like this:

```text
sdmc:/switch/CarlNX/
├── gta_sa.nro               # CarlNX, from the release page
├── anim/                    # Required
├── audio/                   # Required: CONFIG, SFX, and streams
├── data/                    # Required
├── models/                  # Required
├── text/                    # Required
├── movies/                  # Optional: Logo.mpg and GTAtitles.mpg
├── carlnx_benchmark.txt     # Created by the benchmark
└── user/                    # Created on the first start
    ├── GTASAsf1..8.b        # Save games, compatible with PC v1.0
    ├── settings.ini         # CarlNX settings
    ├── carlnx.log           # Diagnostic log, plus carlnx.prev.log to prev4.log
    ├── carlnx_shaders.txt   # Shaders to prepare at the next start
    ├── alsoft.ini           # OpenAL Soft settings
    ├── Gallery/             # Photos from the in-game camera
    └── User Tracks/         # Your own .mp3, .ogg, and .wav music
```

### Updating
Back up `sdmc:/switch/CarlNX/user/`, then replace `gta_sa.nro`. Your game files, settings, and saves stay as they are.

You can also update over Wi-Fi without a PC with [**GantonLauncher**](https://github.com/Holymagi/GantonLauncher), which checks each download's SHA-256.

### Launching
1. Hold **`R`** while starting any installed game, and keep holding it until the Homebrew Menu opens. This is **Title Takeover**, and it gives CarlNX the console's full memory (about 3.2 GB).
2. Choose **CarlNX**.

> [!IMPORTANT]
> **Don't start CarlNX from the Album (Applet Mode).** Only about 400 MB of memory is available there, so it is not supported. The boot screen's `UNIT MODE CHECK` line should say `TITLE TAKEOVER`.

For a HOME Menu icon, make your own forwarder with [this guide](docs/nro-to-nsp-forwarder.md). Official releases only contain the `.nro`.

---

## What's New in v1.0.2

- **Crash fixed:** opening a car mod shop on foot from the Debug Menu (`CARMOD1`, `CARMOD2`, `CARMOD3`) no longer closes the game.
- **FPS bar, `DETAILS`:** a new line with the GPU's time per frame, its peak, and the MSAA level the graphics driver really uses. While `DETAILS` is on, `carlnx.log` records them too, so performance reports say more.
- **Wheel effects:** tyre smoke, sand, dust, and water spray are now drawn with fewer, denser particles on the Switch, to give the GPU less to draw.

---

## Features

### Game
- The PC v1.0 game with all **8 save slots**, compatible with PC v1.0 saves.
- The original intro videos, if you copy the `movies` folder.
- Proportional **16:9 widescreen** HUD, radar, menus, and map.

### CarlNX Signature Sky
- CarlNX's own sky colours for each city, hour, and weather. Choose `CARLNX` or `VANILLA PC` in `Options → Display → SKY THEME` (`SkyTheme` in [settings.ini](#settingsini)). Your `timecyc.dat` is never changed.

![Sky colours from 02:00 to 22:30 in 13 kinds of weather, side by side: Vanilla PC, original PS2, and CarlNX](https://imglink.cc/cdn/JPosqrq2Gd.png)

*Calculated sky colours. Left: Vanilla PC. Middle: original PS2. Right: CarlNX, with 0% colour clipping (Vanilla PC 38.5%, PS2 10.0%).*

### Handheld and Docked
- Works in both modes and handles docking and undocking while you play.
- The game starts at 1280×720. You can choose 1920×1080 in the Display settings.
- **Touchscreen** in handheld mode for the menus, the map (drag, pinch to zoom, long-press for a waypoint), and the Debug Menu.
- `VSYNC` on or off, and a frame limiter: 25, 30, 60, 90, 120, 140, 300, or off.

### Controllers
- **Controller Setup** screen with Joy-Con and Pro Controller pictures, and automatic detection.
- Two layouts, **MODERN** and **PS2 CLASSIC**, with separate button remapping on foot and in vehicles.
- **HD Rumble** with left / right direction and its own feel for weapons, crashes, explosions, and vehicles. Strength: 50%, 75%, or 100%.
- **Gyro aiming** for free aim and scoped weapons (off by default).

### Audio
- **OpenAL Soft** at 48 kHz: effects, dialogue, and all radio stations.
- **User Tracks**: put `.mp3`, `.ogg`, or `.wav` files in `user/User Tracks/`.
- **Walkman Mode**: listen to the radio on foot.

### Debug Menu (`L3 + R3`)
- Cheats, weapons, vehicles, weather, time, game speed, and a keyboard for PC cheat codes.
- 101 story missions, interiors, 35 teleports, and 31 story character skins.
- **Freecam** for photos and videos: tripod mode, 24 CJ poses, zoom, roll, slow motion, and a clean screen.
- **Benchmark**: 5 fixed passes with average FPS, 1% low, time per frame for the game, render thread, and GPU, stutters with their cause, and what limits the frame rate. The report is saved to `carlnx_benchmark.txt`.
- **Upscaler / Sharpening** (experimental, off by default): AMD CAS, SGSR v1, and FSR 1.0. The HUD and menus stay at full resolution.

### Boot and Shutdown Screens
- An arcade-style **boot check** shows the console, firmware, game files, and sound output. It continues after 10 seconds, or press `A` / `+`. `L3 + R3` opens a sound test.
- If important files are missing, a caution screen names them and beeps.
- The **shutdown check** shows what was saved and stopped, for about 2 seconds, and marks failures in red.

### Diagnostics
- **`user/carlnx.log`** records the console, settings, memory, performance, stutters, and errors. The four previous sessions are kept too.
- A crash writes addresses to the log that developers can trace with `gta_sa.elf.symbols.txt`.
- Clock speeds are only read. CarlNX never changes your `sys-clk` settings.
- Optional live FPS and resolution in Status Monitor, through **SaltyNX** 0.7.0 or newer.

### Performance
Built-in benchmark results from `v1.0.0-rc2` on two Switch V2 consoles, at 1280×720 with VSYNC and the frame limiter off:

| Average FPS | Handheld, 1020 / 307 / 1331 MHz, SGSR v1 | Docked, 1020 / 768 / 1600 MHz, AMD CAS |
| :--- | ---: | ---: |
| Grove Street | 57.9 | 55.9 |
| Vinewood | 42.9 | 41.4 |
| Downtown Los Santos | 47.3 | 52.7 |
| Gant Bridge | 86.6 | 80.2 |
| Las Venturas Strip | 37.8 | 32.7 |

Clocks are CPU / GPU / RAM. In most places the CPU sets the limit, so a lower resolution or an upscaler helps less than you might expect. For an even pace, set the frame limiter to 30.

---

## Controls

| Input | Action |
| :--- | :--- |
| `L3 + R3` | Open or close the Debug Menu |
| `ZL` / `ZR` on foot | Aim / fire |
| `ZL` / `ZR` in a vehicle | Brake and reverse / accelerate |
| `L` / `R` / `L + R` in a vehicle | Look left / right / behind |
| `A` in a vehicle | Handbrake |

These are the MODERN defaults. Change them in `Options → Controller Setup → Redefine Controls`.

<details>
<summary><b>Freecam controls</b></summary>

Start it from `Debug Menu → FREECAM`.

| Input | Action |
| :--- | :--- |
| `MINUS` | Switch between moving the camera and controlling CJ (tripod) |
| `R3` | In tripod mode, keep the camera on CJ |
| `X` | Time: 1.0x, 0.5x, 0.25x, frozen |
| `Y` | Hide or show the overlay |
| `D-pad ←/→` | Previous / next CJ pose |
| `D-pad ↑/↓` | Zoom |
| `L + D-pad ←/→` | Rotate CJ |
| `L + D-pad ↑/↓` | Step through the pose |
| `R + D-pad ←/→` | Roll the camera |
| `R + D-pad ↑/↓` | Pause or loop the pose / reset zoom and roll |

</details>

---

## settings.ini

`sdmc:/switch/CarlNX/user/settings.ini` is created on the first start. Most of these are also in the game's menus. Edit the file only while the game is closed.

| Setting | Default | Values |
| :--- | :---: | :--- |
| `SaltyNXOverlay` | `0` | `1` sends FPS and resolution to Status Monitor. Needs SaltyNX 0.7.0 or newer. Files from `v0.8.0` or older may still have `1` |
| `Renderer` | `gles2` | OpenGL ES, the only renderer in the Switch build. Leave it as it is |
| `StreamingBudgetMB` | `0` | Memory for loading the world. `0` is automatic (up to 128 MB); `50`–`256` sets it by hand |
| `VSync` | `1` | `0` turns it off |
| `SkyTheme` | `1` | The sky colours: `1` is CarlNX's own, `0` is PC's. Also `Options → Display → SKY THEME`. With a modded `timecyc.dat` the mod's colours are always used |
| `FrameLimit` | – | Written by `Options → Display → Advanced → Frame Limiter`, which starts at 30. Change it there, not here |
| `FXAA` | `0` | `1` turns on edge smoothing |
| `Vibration` | `1` | `0` turns HD Rumble off |
| `VibrationStrength` | `75` | `50`, `75`, or `100` |
| `ControllerLayout` | `0` | `0` MODERN, `1` PS2 CLASSIC |
| `StickDeadzone` | `14` | `6`–`30` (%) |
| `CameraSensitivity`, `AimSensitivity` | `100` | `50`–`200` (%) |
| `GyroAim` | `0` | `1` turns on gyro aiming |
| `GyroSensitivity` | `100` | `50`–`300` (%) |
| `GyroInvertY` | `0` | `1` inverts up and down |
| `ShowFPS` | `1` | The FPS bar: `1` is one line, `2` adds where the time goes, the GPU's time, the MSAA level, the clocks, the temperature and the memory. `0` hides it and turns off the performance lines in `carlnx.log`. Keep it on when reporting a problem |
| `DbgUpscaler` | `0` | `0` turns the experimental upscaler off, for example if it causes trouble |

---

## Troubleshooting / FAQ

### The game crashes at the main menu, and the log says `pread failed on AUDIO\SFX\GENRL`
CarlNX found the sound file but could not read it. The usual reasons are:
- a damaged `audio` folder, from an interrupted copy or an SD card with errors
- files from a ripped, repacked, modded, or different version of the game
- `audio/CONFIG` and `audio/SFX` coming from two different copies

**Check these sizes** (on Windows: right-click the file → Properties → *Size*, not *Size on disk*):

| Clean PC v1.0 file | Exact size |
| :--- | ---: |
| `audio/SFX/GENRL` | 25,170,572 bytes (24.0 MB) |
| `audio/CONFIG/BankLkup.dat` | 8,520 bytes (8.32 KB) |
| `audio/CONFIG/BankSlot.dat` | 216,902 bytes (211 KB) |
| `audio/CONFIG/PakFiles.dat` | 468 bytes |

**To fix it:**
1. Delete the whole `sdmc:/switch/CarlNX/audio/` folder. Your saves are in `user/` and are not affected.
2. Copy the complete `audio` folder again from a clean PC v1.0 copy. Don't mix files from different copies.
3. Eject the card safely, and check the sizes on the card.
4. If the error comes back with the right sizes, the card is the likely cause. Back it up, check it for errors, and format it as **FAT32** or try another card.

### Which microSD card should I use?
Use a genuine card from a known brand:
- **Format:** **FAT32**, not exFAT.
- **Class:** **A1** or **A2**. Choose **A2** for the best performance while you play: the game reads many small files as you move around.
- **Speed rating:** **U3 / V30**.

Avoid generic or counterfeit cards and cards without an A1 or A2 mark (sometimes called "A0"). They can fail while the game is reading, which shows up as I/O errors on audio files such as `AUDIO\SFX\GENRL`, stutter, or a crash.

### It closes at start, or runs out of memory
You probably started it from the Album. Use [Title Takeover](#launching).

### The boot screen shows `CAUTION : BOOT ERROR`
Game files are missing. The screen names them. Copy them from your clean PC v1.0 folder to `sdmc:/switch/CarlNX/`.

### There is no sound, or the radio is silent
Check that `audio/streams` has all 16 files and that the `audio` folder is at least 2.4 GB. Ripped copies often lack the radio and dialogue.

### Can I use mods?
Get the game running with clean files first. After that:
- **File replacements** (`gta3.img`, textures, data, `.gxt` text) can work, at your own risk. Please don't report bugs from a modded copy.
- **CLEO, ModLoader, and ASI** plugins for Windows can't run on the Switch. The separate, experimental [CarlNX-Mods](https://github.com/Holymagi/CarlNX-Mods) project has ARM64 versions, made with FuraHan. A mod package only works with the exact CarlNX release it was built for.

### Known issues
- The first visit to an area can stutter briefly while new shaders and textures are prepared.
- In Freecam's tripod mode, the sniper rifle, RPG, and camera can't be used, and distant detail drops if CJ walks far away.
- Blowing up the airliner from the Debug Menu during a flight cutscene can lock the HUD and `+` button until another activity resets them.
- SGSR v1 and FSR 1.0 have not been tested in docked mode.

---

## Reporting a Bug

Search the [existing issues](https://github.com/Holymagi/CarlNX/issues) first, then open a new one with:

1. **`sdmc:/switch/CarlNX/user/carlnx.log`, attached as a file. This is required.** A new log is made at every start, so copy it before you launch the game again. If you already did, attach `carlnx.prev.log`.
2. Your CarlNX version, Switch model, firmware, and Atmosphère version, whether you were handheld or docked, and any overclock.
3. What you did, what you expected, and what happened. A photo or short video helps.
4. For performance problems, `carlnx_benchmark.txt`. For crashes, the report in `sdmc:/atmosphere/crash_reports/` too.

> [!CAUTION]
> **Never name, link, or share game download sites, repacks, or game files** in issues, comments, or pull requests. Such posts are removed. Support is only for clean copies of PC v1.0.

---

## Building from Source

Install devkitPro with `switch-dev`, `switch-sdl2`, `switch-mesa`, `switch-openal`, `switch-libvorbis`, `switch-libpng`, `switch-libjpeg-turbo`, and `switch-zlib`. Then, in the devkitPro shell:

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
  -DCARLNX_BETA_BUILD=OFF \
  -DGTASA_NRO_VERSION=1.0.2

cmake --build build/switch --target gta_sa_nro -j$(nproc)
```

The result is `build/switch/gta_sa.nro`.

| Folder | Contents |
| :--- | :--- |
| `src/Game/` | The game's code, in C++98, with Switch changes behind `#ifdef __SWITCH__` |
| `port/linux/platform/` | The platform layer. `libnx` calls are kept in C11 files such as `switch_boot.c` and `switch_diag.c` |
| `port/linux/renderer/` | The OpenGL ES renderer |
| `tools/installer/` | The PC installer, in Python |

Read [`CONTRIBUTING.md`](CONTRIBUTING.md) before opening a pull request.

---

## Checksums

The size and SHA-256 of `gta_sa.nro` and `gta_sa.elf.symbols.txt` are on the [v1.0.2 release page](https://github.com/Holymagi/CarlNX/releases/tag/v1.0.2). You only need the symbols file for crash reports and mods.

| File | Size | SHA-256 |
| :--- | ---: | :--- |
| `gta_sa.nro` (v1.0.2) | 13,642,865 bytes | `a688888163c9f420302d77a0652b13ad3634b4d6b7a7d4f14f0faf58b3de1b8f` |
| `gta_sa.elf.symbols.txt` (v1.0.2) | 2,947,423 bytes | `cb4fd854cab92e7e49693ecacb33d4d832b4c8300cf5c4c65409d3e1f0df8b7b` |

<details>
<summary><b>PC installer (v1.0.0) checksums and antivirus notice</b></summary>

The Windows installer is open source, made with PyInstaller, and not code-signed, so some antivirus programs may flag it by mistake. You can read or run the source yourself: [`tools/installer/carlnx_installer.py`](tools/installer/carlnx_installer.py).

| File | Size | SHA-256 |
| :--- | ---: | :--- |
| `CarlNX_v1.0.0.zip` | 22.20 MiB | `b55092d678a6180a63f831ca4bd3c1672d0dbb5182d631ed68cd2845a16fae44` |
| `CarlNX_Installer_v1.0.0_win64.zip` | 15.54 MiB | `953a5047e6689ee1b0221711564a207830f2db1d31c51144261fe92d84cef085` |
| `CarlNX_Installer.exe` | 3.37 MiB | `d128a752bf5962b013615e90359b7f971b342d9011cdeb5db43721165f3cd235` |

</details>

---

## Roadmap

- **`v1.0.3`**: Chinese, Japanese, and Korean text support
- **`v1.2.0`**: optional PlayStation 2 menu style
- **Research**: a `deko3d` renderer, Opus User Tracks, and more CarlNX-Mods tools

Changes in earlier versions are on the [releases page](https://github.com/Holymagi/CarlNX/releases).

---

## Community & Credits

- **Discord** (Ganton Project / NS3DX+ / CarlNX): [discord.gg/zmZqHVWUhZ](https://discord.gg/zmZqHVWUhZ)
- **WhatsApp**: [group](https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H) • [channel](https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L)
- **Donations** (optional): [Tako](https://tako.id/hananookleafproject/gift) — works worldwide, not just in Indonesia (supports international payments via PayPal and Visa/Mastercard via PayPal, as well as Indonesian/regional e-wallets and QRIS). CarlNX will always be free.
- **Ko-fi** (optional donations): [ko-fi.com/gantonproject](https://ko-fi.com/gantonproject)

### Team
- **Kishishako Magi / Holymagi (MoeDev / Project Ganton)** — lead developer, Switch port and maintenance
- **[FuraHan](https://github.com/FuraHan) (NS3DX+)** — co-developer and tester (GInput, diagnostic logging reference via `Fura3DXPlus`, CarlNX-Mods)
- **Testers and community** — Poro, Makiii, wwwwwe4331, Young Fellas, Rain (`rainftp`), multifucctional, TwinFauza, StevensND (SaltyNX homebrew overlay reference), Maulana Alif Ramadhan (Indonesian GXT mod tested on CarlNX), and everyone in the Ganton Project / NS3DX+ / CarlNX community
- **Claude** and **Gemini** — AI contributors (code, debugging, log analysis, and documentation)

### Built with
- **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** — the matching decompilation of GTA: San Andreas PC v1.0
- **devkitPro / libnx** — Switch homebrew toolchain
- **OpenAL Soft** — audio
- **[pl_mpeg](https://github.com/phoboslab/pl_mpeg)** (Dominic Szablewski) — intro videos
- **dr_mp3** (mackron) — MP3 User Tracks
- **[AMD FidelityFX](https://github.com/GPUOpen-Effects) CAS and FSR 1.0** (MIT), **[Snapdragon GSR](https://github.com/SnapdragonGameStudios/snapdragon-gsr)** (Qualcomm, BSD-3-Clause) — upscaler shaders ([licences](docs/third-party.md))
- **[MasaGratoR](https://github.com/masagrator)** — SaltyNX and Status Monitor
- **[Kenney](https://kenney.nl/assets/input-prompts)** — Switch button icons (CC0)
- **[Jetpack Downgrader](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases)** — PC v1.0 downgrader (linked, not included)

---

## License

The CarlNX platform layer (`port/linux/`), build scripts, installer, and documentation are **Copyright © 2026 Kishishako Magi / Holymagi (Project Ganton)**. The engine is built on [Almamu/sa_modern](https://github.com/Almamu/sa_modern) and its contributors' work.

All original source code and tools here are free software under the **GNU General Public License v3.0 or later** (`GPL-3.0-or-later`). See [LICENSE](LICENSE).

The licence does **not** cover:
- **Grand Theft Auto: San Andreas.** The game, its executables, data, and audio belong to Rockstar Games and Take-Two Interactive. None of it is in this repository.
- **Third-party libraries, tools, and assets**, which keep their own licences.
