# Contributing to CarlNX

Thank you for your interest in contributing to **CarlNX**! Whether you are fixing crashes, optimizing performance, improving Nintendo Switch controls, or submitting detailed hardware bug reports and logs, your help is greatly appreciated.

Please read these guidelines carefully before opening an issue or submitting a pull request.

---

## ⚖️ Legal & Asset Policy (Strictly Enforced)

CarlNX follows a strict **BYOA (Bring Your Own Assets)** policy to protect the project and its contributors.

- **DO NOT** commit, upload, or link to any copyrighted *Grand Theft Auto: San Andreas* game files (`.img`, `.txd`, `.dff`, `.mp3`, `.scm`, audio streams, executables, or dumps).
- **DO NOT** include proprietary SDK code, console keys (`prod.keys`), or leaked source material in any pull request.
- Any pull request, issue, or comment containing copyrighted assets or piracy links will be closed and removed immediately.

---

## 🛠️ Development Environment & Build Stack

Before submitting code changes, make sure your build environment matches the supported Nintendo Switch toolchain:

- **Toolchain:** `devkitA64` / `libnx` (via MSYS2 on Windows or native Linux)
- **Graphics Backend:** OpenGL ES 3.2 via Mesa (`libdrm_nouveau`) + RWMBR (`gles2`)
- **Audio Backend:** OpenAL Soft (`48 kHz` Stereo via SDL audio wrapper) + Vorbis / `dr_mp3` (User Tracks)
- **Video Backend:** `pl_mpeg` (MIT) for intro movies (`Logo.mpg`, `GTAtitles.mpg`)
- **Target Execution:** Real Nintendo Switch hardware (Erista / Mariko / Lite / OLED) running HorizonOS CFW under **Title Takeover** (*Applet Mode is unsupported*).
  - *Note:* Emulator testing (e.g., Ryujinx/Eden) is useful for quick UI checks, but **real Switch hardware verification is required** for PRs touching rendering, streaming, memory, audio, gyro/input, or system applets.

### Building the Switch `.nro`

```bash
# Configure (verify devkitA64 toolchain, audio/usertracks, and SDL2 paths in your environment)
cmake -S port/linux -B build/switch \
  -DCMAKE_TOOLCHAIN_FILE=/opt/devkitpro/cmake/devkitA64.cmake \
  -DGTASA_PORT_AUDIO=openal \
  -DGTASA_PORT_USERTRACKS=drmp3 \
  -DCARLNX_BETA_BUILD=ON

# Build .elf + .nacp + .nro
cmake --build build/switch --target gta_sa_nro -j$(nproc)
```

---

## ⚙️ Hard Platform & Coding Constraints

Because CarlNX targets HorizonOS (`aarch64-none-elf`) on top of the `sa_modern` C++ codebase, please strictly follow these rules:

1. **Strict `-std=gnu++98` in C++ Files:**
   - Core game and platform `.cpp` units compile as `-std=gnu++98`. Do **not** use C++11+ syntax (`nullptr`, `auto`, `constexpr`, `override`, `final`, lambdas, or range-based `for`). Use `NULL` instead of `nullptr`.
2. **Isolate `<switch.h>` to C11 Bridges:**
   - **Never** `#include <switch.h>` inside any `.cpp` file (`alignas(8)` breaks C++98 compilation).
   - Place all `libnx` calls (gyro/SixAxis, `swkbd`, Controller Support Applet, HD Rumble, touch, sysinfo, SaltyNX) in C11 `.c` files under `port/linux/platform/` (e.g., `switch_boot.c`) and expose them via `extern "C"` in `platform.h`.
3. **HorizonOS Cooperative Threading:**
   - Equal-priority threads do not time-slice on Switch, and `SetThreadPriority` is a no-op. Avoid spin-waits and never hold audio/stream locks across blocking I/O, decode, or OpenAL calls.
4. **Switch Filesystem & Window Safety:**
   - `rename()` on `sdmc:/` fails with `EEXIST` if the destination file already exists — always `remove()`/`unlink()` the destination first.
   - Never call `consoleInit()`, `SDL_SetWindowSize()`, or `SDL_SetWindowFullscreen()` after window creation (`NWindow 0xF59` crash).
   - Always suspend/reset frame delta and debounce menu input after blocking HorizonOS applets (`swkbd`, Controller Support) or console sleep.

---

## 📝 Pull Request Guidelines

CarlNX prioritizes **stability and surgical changes** over risky rewrites.

1. **Keep PRs Focused & Surgical:**
   - One PR should address one specific bug, feature, or optimization.
   - Avoid mixing unrelated refactors, formatting changes, or whitespace-only diffs into a functional PR.
   - Do not commit build outputs (`.nro`, `.elf`, `.zip`), personal IDE configs, or local hardware log folders.
2. **Protect Core Stability & Save Compatibility:**
   - Be extra careful when modifying asset streaming (`cdstream_linux.cpp`), memory allocation, audio threads (`AEStreamThread.cpp`), or `RWMBR` / `libdrm_nouveau` rendering paths.
   - Do not break vanilla PC v1.0 `GTASAsf*.b` save compatibility.
3. **Clear Commit Messages:**
   - Use concise, descriptive commit messages (e.g., `feat(input): add optional Switch gyro aiming`, `fix(gpu): pace texture upload bursts on stock clocks`).
4. **Testing Checklist:**
   Before opening a PR, please verify:
   - [ ] Compiles cleanly with `devkitA64` (`-std=gnu++98` respected) with zero new warnings.
   - [ ] Tested on real Nintendo Switch hardware under Title Takeover (state your Switch model, HOS/AMS version, controller mode, and `sys-clk` clocks).
   - [ ] Verified clean startup, interior/exterior transitions, sleep/wake or HOME return, and clean shutdown.
   - [ ] No copyrighted game assets or local/private files are included in the diff.

---

## 🐛 Reporting Bugs & Performance Issues

Detailed bug reports help us diagnose issues much faster. When opening an issue, please include:

- **CarlNX Version:** (e.g., `v0.7.0 BETA`, `v0.8.0-dev`, or exact commit hash)
- **Hardware & Environment:**
  - Switch Model (Erista / Mariko / Lite / OLED)
  - HorizonOS Firmware & Atmosphere version (and sysMMC vs emuMMC)
  - Launch method (confirm **Title Takeover**, not Applet Mode)
  - SD Card format (**FAT32** is strongly recommended; exFAT corruption issues are not supported)
  - Clock settings (`sys-clk` CPU/GPU/RAM clocks, or Stock Handheld/Docked)
- **Game Data Source:** Confirm you are using clean **PC v1.0** assets (modded `gta3.img` or non-v1.0 assets are not supported for bug reports).
- **Steps to Reproduce:** Clear, numbered steps to trigger the crash, freeze, or glitch.
- **Diagnostic Logs (Required):** Attach `carlnx.log` (and `carlnx.prev.log` if the crash happened on the previous boot) from `sdmc:/switch/CarlNX/`, plus any Atmosphere crash report (`atmosphere/crash_reports/`).

---

## 💬 Community & Pre-Release Testing

- If you are participating in closed/dev testing, please respect our **strict anti-leak policy**. Do not redistribute unreleased `.nro` test builds outside authorized channels.
- For major architectural changes or new feature ideas, please open an **Issue** or discuss it with the maintainers first before investing time into a large PR.

Thank you for helping make **CarlNX** better!
