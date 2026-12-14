# Contributing to CarlNX

Thank you for your interest in contributing to **CarlNX**! Whether you are fixing crashes, optimizing performance, improving Switch-specific controls, or submitting detailed bug reports and logs, your help is greatly appreciated.

Please read these guidelines carefully before opening an issue or submitting a pull request.

---

## ⚖️ Legal & Asset Policy (Strictly Enforced)

CarlNX follows a strict **BYOA (Bring Your Own Assets)** policy to protect the project and its contributors.

- **DO NOT** commit, upload, or link to any copyrighted *Grand Theft Auto: San Andreas* game files (`.img`, `.txd`, `.dff`, `.mp3`, `.scm`, audio streams, executables, or dumps).
- **DO NOT** include proprietary SDK code or leaked source material in any pull request.
- Any pull request, issue, or comment containing copyrighted assets or piracy links will be closed and removed immediately.

---

## 🛠️ Development Environment

Before submitting code changes, make sure your build environment matches the supported toolchain:

- **Toolchain:** `devkitA64` / `libnx` (via MSYS2 on Windows or native Linux)
- **Graphics Backend:** OpenGL ES 3.2 (Mesa / `libdrm_nouveau`)
- **Audio Backend:** `libnx` `audout` (48kHz Stereo)
- **Target Hardware:** Real Nintendo Switch hardware (Erista / Mariko / OLED) running HorizonOS CFW.
  - *Note:* Emulator testing (Ryujinx/Eden/etc.) is helpful for quick iteration, but **hardware verification on a real Switch is strongly preferred** for PRs touching rendering, streaming, memory, or input.

---

## 📝 Coding & Pull Request Guidelines

CarlNX prioritizes **stability and surgical changes** over massive, risky rewrites.

1. **Keep PRs Focused & Surgical:**
   - One PR should address one specific bug, feature, or optimization.
   - Avoid mixing unrelated refactors, formatting changes, or whitespace-only diffs into a functional PR.
2. **Protect Core Stability:**
   - Be extra careful when modifying asset streaming (`cdstream_linux.cpp` / `pread` + mutex logic), memory allocation, or `libdrm_nouveau` rendering paths.
   - Always test teleporting, heavy interior/exterior transitions, and extended free-roam sessions when touching streaming or rendering code.
3. **Clear Commit Messages:**
   - Use concise, descriptive commit messages (e.g., `fix(input): remap Switch A/B confirm prompts`, `fix(gpu): prevent libdrm_nouveau crash on interior teleport`).
4. **Testing Checklist:**
   Before opening a PR, please verify:
   - [ ] Compiles cleanly with `devkitA64` without introducing new warnings.
   - [ ] Tested on real Nintendo Switch hardware (please state your model, HOS firmware, and `sys-clk` settings if used).
   - [ ] No copyrighted game assets are included in the diff.

---

## 🐛 Reporting Bugs & Performance Issues

Good bug reports help us fix issues much faster. When opening an issue, please include:

- **CarlNX Version:** (e.g., `v0.3.1`, `v0.4.0-dev`, or exact commit hash)
- **Hardware & Environment:**
  - Switch Model (Erista / Mariko / Lite / OLED)
  - HorizonOS Firmware & Atmosphere version
  - SD Card format (**FAT32** is strongly recommended; exFAT corruption issues are not supported)
  - Overclock settings (`sys-clk` CPU/GPU/RAM clocks, or Stock Handheld/Docked)
- **Game Data Source:** Confirm you are using clean **PC v1.0** assets (modded `gta3.img` or non-v1.0 assets are not supported for bug reports).
- **Steps to Reproduce:** Clear, numbered steps to trigger the crash or glitch.
- **Logs (Required for Crashes):** Attach the generated `.log` file from your SD card and any Atmosphere crash report (`atmosphere/crash_reports/`).

---

## 💬 Community & Pre-Release Testing

- If you are participating in closed/dev testing, please respect our **strict anti-leak policy**. Do not redistribute unreleased `.nro` test builds outside authorized channels.
- For major architectural changes or new feature ideas, please open an **Issue** or discuss it with the maintainers first before investing time into a large PR.

Thank you for helping make **CarlNX** better!
