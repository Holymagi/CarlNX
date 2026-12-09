================================================================================
                          CarlNX (v0.2.0 BETA)
       Native Nintendo Switch (HorizonOS / ARM64) Port of GTA: San Andreas
================================================================================

Built with C++, libnx, GLES2, and OpenAL Soft -- based on Almamu/sa_modern.

Status: v0.2.0 BETA (Active Development / Closed Beta)
This repository is open to the public for transparency and development tracking.
Core gameplay, audio, User Tracks, native Switch controls, and diagnostic
logging are up and running while we polish stability toward v1.0.0.

--------------------------------------------------------------------------------
DISCLAIMER
--------------------------------------------------------------------------------
- CarlNX is 100% FREE and open-source. Do not pay for it or redistribute it
  behind paywalls.
- No copyrighted game assets are included in this repository or release. You
  must supply your own legally obtained GTA: San Andreas PC v1.0 game files.
- "NX" refers to Nintendo Switch (Nintendo's codename for the console), and is
  not affiliated with any other group.

--------------------------------------------------------------------------------
CURRENT STATUS (v0.2.0 BETA)
--------------------------------------------------------------------------------
Booting, running in-game, playing audio/radio & custom MP3 User Tracks, and
saving/overwriting on real Nintendo Switch hardware!

- Boot & Main Menu         : [Working] Clean boot on real hardware (Title
                             Takeover), auto-scales 720p Handheld / 1080p Docked
- In-Game / Free Roam      : [Working] Tested in Grove Street & Free Roam --
                             46-60 FPS on stock Switch clock (smoother with
                             light OC via sys-clk)
- New Game Crash Fix       : [Fixed] Resolved via stream.ini fallback & FileMgr
                             NULL guard
- Audio (SFX & Radio)      : [Working] OpenAL Soft 1.21.1 + Vorbis using
                             original PC v1.0 audio/ files
- User Track Player        : [Working] dr_mp3 + Vorbis + WAV from
                             sdmc:/switch/CarlNX/user/User Tracks/
- Save / Load & Overwrite  : [Working] Atomic save & overwrite verified on real
                             hardware -- supports all 8 PC v1.0 slots
                             (GTASAsf1..8.b) & settings.ini
- Joy-Con / Pro & UI       : [Working] GInput-style Joypad lock (R-Stick camera
                             out of the box), native Kenney CC0 Switch button
                             icons, and UNBOUND/ESC menu fix
- Diagnostic Logger        : [Working] Crash-safe logger recording 10s
                             telemetry, OpenAL status, User Tracks scans, and
                             save activity to user/carlnx.log
- ModLoader & Native CLEO  : [Experimental] Native ModLoader & CLEO scripting
                             engine (by FuraHan)
- Clean Exit / Shutdown    : [Testing] Verifying clean return to hbmenu / Home
- Intro Movies / Cutscenes : [Stubbed] Currently skipped via null movie backend

--------------------------------------------------------------------------------
REQUIREMENTS
--------------------------------------------------------------------------------
- A Nintendo Switch running Atmosphere CFW
- GTA: San Andreas PC v1.0 original game files (including audio/ for SFX & Radio)
- Always launch via Title Takeover (hold R while launching any installed game)
  -- Full RAM access is required; Applet Mode is NOT supported.

--------------------------------------------------------------------------------
FOLDER STRUCTURE (SD CARD)
--------------------------------------------------------------------------------
Place the release files and your original PC v1.0 game data on your SD card:

sdmc:/switch/CarlNX/
|-- gta_sa.nro               (CarlNX v0.2.0 BETA homebrew binary)
|-- icon.jpg                 (Homebrew icon, also embedded in NRO)
|-- README.txt
|-- LICENSE-CarlNX.md
|-- anim/                    [Required] Copy from PC v1.0
|-- audio/                   [Required] CONFIG, SFX, streams from PC v1.0
|-- data/                    [Required] Copy from PC v1.0
|-- models/                  [Required] Copy from PC v1.0
|-- movies/                  [Optional] Copy from PC v1.0
|-- text/                    [Required] Copy from PC v1.0
`-- user/
    |-- User Tracks/         (Place custom .mp3 / .ogg / .wav music here)
    |-- settings.ini         (Auto-generated on first launch)
    |-- carlnx.log           (Diagnostic log; rotates to carlnx.prev.log)
    `-- GTASAsf1..8.b        (Savegame slots, PC v1.0 compatible)

--------------------------------------------------------------------------------
PROGRESS & ROADMAP
--------------------------------------------------------------------------------
[v0.2.0 BETA - Completed]
[x] Fix crash on New Game (stream.ini fallback & FileMgr NULL guard)
[x] Boot into gameplay on real Switch hardware (Grove Street / Free Roam)
[x] Atomic Save & Overwrite fix on SD card (8 slots PC v1.0 compatible)
[x] Implement Audio Subsystem via OpenAL Soft 1.21.1 + Vorbis
[x] Fix MP3 User Track scanning & playback (dr_mp3 + Vorbis + WAV)
[x] Lock default controls to Joypad (GInput-style + R-Stick camera)
[x] Replace PC UI labels with Nintendo Switch prompts & Kenney button icons
[x] Add crash-safe diagnostic logger (carlnx.log)
[x] Closed Beta .nro release build

[v0.3.0 BETA - Up Next]
[ ] Fix long freezes in CJ's house / interiors on real hardware (stock clocks)
    using carlnx.log telemetry
[ ] Native HD Rumble support via libnx (Joy-Con & Pro Controller)
[ ] Stability hotfixes & memory/I/O cleanup from v0.2.0 tester logs
[ ] Verify clean exit back to hbmenu / Home Menu

[Future - v1.0.0 & v1.1.0 RC]
[ ] Switch-style Controller diagram UI in menu (Joy-Con / Pro Controller)
[ ] Optional PS2-style visual effects (post-stability)
[ ] Experimental native ModLoader & CLEO support (WIP)
[ ] v1.1.0 RC: Migrate graphics backend from OpenGL (Mesa) to deko3d for
    drastically lower CPU overhead and smoother stock-clock performance

--------------------------------------------------------------------------------
BUG REPORTING
--------------------------------------------------------------------------------
If you encounter crashes, freezes, or audio issues, please include:
1. Your Switch firmware / Atmosphere version and clock speed (stock vs. OC).
2. Steps to reproduce the issue.
3. Your carlnx.log (and carlnx.prev.log if it crashed on the previous run)
   from sdmc:/switch/CarlNX/user/.

--------------------------------------------------------------------------------
COMMUNITY & TESTING
--------------------------------------------------------------------------------
Want to follow CarlNX development or apply as a tester?
- Discord (hosted in the NS3DX+ server): https://discord.gg/zmZqHVWUhZ
- Alpha / Beta Testers: Join the server and DM me directly to apply.

--------------------------------------------------------------------------------
CREDITS
--------------------------------------------------------------------------------
- Almamu/sa_modern    : Modernized C++ GTA: San Andreas PC v1.0 codebase
                        (https://github.com/Almamu/sa_modern)
- devkitPro / libnx   : Nintendo Switch homebrew toolchain
- OpenAL Soft         : Audio playback backend
- Kenney              : Nintendo Switch input prompt icons (CC0)
                        (https://kenney.nl/assets/input-prompts)
- dr_mp3 (mackron)    : Single-header MP3 decoder for User Tracks
- Holymagi (MoeDev)   : Lead dev, Switch port & maintenance
- FuraHan (NS3DX+)    : Contributor (GInput, experimental ModLoader & CLEO)
                        (https://github.com/FuraHan)
