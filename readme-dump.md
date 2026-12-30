<div align="center">

<h1>How to Dump & Prepare GTA: San Andreas PC v1.0 for CarlNX</h1>

<p>
  <b>🇬🇧 English</b> • <a href="readme-dump_ID.md">🇮🇩 Bahasa Indonesia</a> • <a href="readme-dump_ZH.md">🇨🇳 中文</a> • <a href="readme-dump_RU.md">🇷🇺 Русский</a>
</p>

<p>
  <b>Beginner-Friendly Guide for Retail DVD / CD, Steam, and Rockstar Games Launcher (RGL) Copies</b><br>
  Strictly BYOA (Bring Your Own Assets) — step-by-step from your own legal PC copy to a clean folder ready for Nintendo Switch.
</p>

<p>
  <a href="README.md">
    <img src="https://img.shields.io/badge/%E2%86%90%20Back%20to-Main%20README-blue?style=for-the-badge&logo=github" alt="Back to Main README">
  </a>
  <a href="https://github.com/Zalexanninev15/Jetpack-Downgrader/releases">
    <img src="https://img.shields.io/badge/Tool-Jetpack%20Downgrader-2EA44F?style=for-the-badge&logo=github" alt="Jetpack Downgrader">
  </a>
  <a href="https://github.com/Holymagi/CarlNX/releases/tag/v0.9.1">
    <img src="https://img.shields.io/badge/Release-CarlNX%20v0.9.1%20BETA-brightgreen?style=for-the-badge&logo=nintendoswitch&logoColor=white" alt="CarlNX v0.9.1 BETA">
  </a>
</p>

</div>

---

> [!WARNING]
> **Legal & Anti-Piracy Notice (Strictly BYOA)**
> - CarlNX does **NOT** include or link to copyrighted game files, cracked executables, or pirated copies.
> - Only use your **own legally purchased copy** of classic **Grand Theft Auto: San Andreas (PC)**.
> - This guide shows how to locate, copy, and (if needed) downgrade your own PC game files to clean **PC v1.0** so CarlNX can run them on Nintendo Switch.

---

## 📋 Quick Overview: Which Version Do You Have?

Before you start, check which edition of GTA: San Andreas you own:

| Edition | Do You Need to Downgrade? | Recommended Method |
| :--- | :---: | :--- |
| **Classic Retail DVD / CD (v1.0)** | ❌ **No** | Copy game folder directly → run CarlNX Installer |
| **Classic Retail DVD / CD (v1.01 or v2.0)** | ✅ **Yes** | Copy folder → downgrade with **Jetpack Downgrader** |
| **Steam (Classic Edition)** | ✅ **Yes** | Copy folder → downgrade with **Jetpack Downgrader** |
| **Rockstar Games Launcher (Classic Edition)** | ✅ **Yes** | Copy folder → downgrade with **Jetpack Downgrader** |
| **The Definitive Edition (Unreal Engine)** | 🚫 **Not Supported** | Cannot be used with CarlNX |
| **Android / iOS / PS2 / Xbox Copies** | 🚫 **Not Supported** | Only classic **PC v1.0** files work |

> [!TIP]
> **Quick clue to tell Steam/RGL vs. Classic PC v1.0:**
> - **Steam / Rockstar Games Launcher:** The main game executable is usually named **`gta-sa.exe`** (with a **hyphen `-`**).
> - **Retail Disc v1.0 / v1.01 / v2.0:** The main game executable is usually named **`gta_sa.exe`** (with an **underscore `_`**).

---

## 🧰 What You Need

1. A **Windows PC** (Windows 7 or newer).
   - *Jetpack Downgrader requires **.NET Framework 4.8** (already built into modern Windows 10/11).*
   - *Linux / macOS users: You can perform the downgrade inside a Windows VM or Wine/CrossOver, or use a Windows PC once.*
2. At least **~10 GB of free disk space** temporarily (for making a clean working copy without touching your original installation).
3. Your legally installed classic **GTA: San Andreas (PC)** game.
4. *(If downgrading)* [**Jetpack Downgrader**](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases) — open-source MIT patch-based downgrader *(only patches legal copies; never installs pirated files)*.
5. A **microSD card** for your Nintendo Switch (**A2-rated**, formatted as **FAT32** is recommended for fast loading and stability) and a USB card reader for your PC.

---

## Step 1: Find Your Installed Game Folder

Pick the store/edition you own below:

### Option A — Retail DVD / CD (v1.0, v1.01, or v2.0)
1. Install the game normally from your original disc.
2. Right-click the **GTA: San Andreas** shortcut on your Desktop (or in the Start Menu) and click **Open file location**.
   - *Tip: If a Start Menu shortcut opens another shortcut folder, right-click that shortcut once more and select **Open file location** again.*
3. You should see folders named `anim`, `audio`, `data`, `models`, `movies`, and `text`.

### Option B — Steam (Classic Edition)
1. Open **Steam** and go to your **Library**.
2. Right-click **Grand Theft Auto: San Andreas** → **Manage** → **Browse local files**.
   - *(Alternatively: right-click → **Properties** → **Installed Files** → **Browse**.)*
3. File Explorer will open your game folder.
   - Default 64-bit Windows path:
     ```text
     C:\Program Files (x86)\Steam\steamapps\common\Grand Theft Auto San Andreas\
     ```

### Option C — Rockstar Games Launcher (RGL / RGS)
1. Open **Rockstar Games Launcher** and click **Settings** (top-right corner).
2. Under **My installed games**, click **Grand Theft Auto: San Andreas**.
3. Next to **View installation folder**, click **Open**.
   - Default path is typically under:
     ```text
     C:\Program Files\Rockstar Games\Grand Theft Auto San Andreas\
     ```
     *(or inside `C:\Program Files\Rockstar Games\Games\` if installed to the default Games library).*

---

## Step 2: Make a Clean Working Copy (Do NOT Skip!)

> [!IMPORTANT]
> **Never downgrade or edit your original Steam / Rockstar Games Launcher folder directly!**
> Copying first keeps your PC install safe and prevents Steam or RGL from overwriting your downgraded files during an automatic update or repair.

1. Create a simple folder outside `Program Files`, for example:
   ```text
   C:\GTA_SA_Dump\
   ```
   *(Using a short path outside `C:\Program Files` avoids Windows permission errors.)*
2. Select **everything** inside your game folder found in Step 1 (`Ctrl + A`) and **Copy** (`Ctrl + C`).
3. Open `C:\GTA_SA_Dump\` and **Paste** (`Ctrl + V`).
4. Wait until the copy finishes completely (a full classic PC install is typically over `3.5 GB`).

From this point onward, **only touch `C:\GTA_SA_Dump\`** — leave your original folder alone!

---

## Step 3: Downgrade to PC v1.0 (Skip Only If You Already Have Retail v1.0)

If your disc copy is **already clean Retail v1.0**, skip straight to **Step 4**.

If you are using **Steam**, **Rockstar Games Launcher**, **Retail v2.0**, or **Retail v1.01**:

1. Download the latest release of **Jetpack Downgrader** from its official GitHub page:
   - [**Zalexanninev15/Jetpack-Downgrader Releases**](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases)
2. Extract the downloaded archive to a folder (e.g., `C:\JetpackDowngrader\`) and run **`app.exe`**.
   - *Optional:* Switch the GUI language using the language icon (English / Russian).
3. **Stage 1 (Select Game Folder):**
   - Click Stage 1 (or press `Ctrl + O`) and browse to your **working copy**: **`C:\GTA_SA_Dump\`** (NOT the original Steam/RGL folder!).
   - Keep the recommended downgrade checkboxes ticked.
4. **Stage 2 (Modifications) — LEAVE EMPTY!**
   - **Do NOT select any extra mods** here. Leave all mod checkboxes unchecked so your dump stays **100% clean vanilla PC v1.0** for CarlNX.
5. **Stage 3 (Download Patches & Downgrade):**
   - Click Stage 3 (or press `Ctrl + S`).
   - If the tool hasn't downloaded patch files yet, click **Download patches** first and wait for it to finish.
   - Then click **Downgrade**!
6. A console window will show progress. Wait until it finishes without errors and shows the success message.
   - *Tip: If an error appears, make sure `C:\GTA_SA_Dump\` is outside `Program Files`, that you didn't install any mods beforehand, and press `F12` to retry if needed.*

---

## Step 4: Verify Your Clean PC v1.0 Files

Before copying anything to your Switch microSD card, double-check that `C:\GTA_SA_Dump\` has all required folders:

| Folder / File | Status | Notes |
| :--- | :---: | :--- |
| `anim/` | **Required** | Character & gameplay animations |
| `audio/` | **Required** | Contains `CONFIG/`, `SFX/`, and `streams/` |
| `data/` | **Required** | Game tables, map data, `script/main.scm`, `script/SCRIPT.IMG` |
| `models/` | **Required** | `gta3.img`, `gta_int.img`, `cutscene.img`, `player.img`, `coll/`, `txd/` |
| `text/` | **Required** | Subtitles & menus (e.g., `american.gxt`) |
| `movies/` | *Optional* | `Logo.mpg` and `GTAtitles.mpg` (played natively via `pl_mpeg`; safe to omit) |

### Check All 16 Files in `audio/streams/`
Open `C:\GTA_SA_Dump\audio\streams\` and make sure **all 16 files** are present (missing radio/stream files can cause silent audio or fail the installer check):

```text
AA   ADVERTS   AMBIENCE   BEATS   CH   CO   CR   CUTSCENE
DS   HC        MH         MR      NJ   RE   RG   TK
```

> [!NOTE]
> - The installer needs the **`audio`** folder alone to be **`>= 2.4 GB`**. A smaller one is usually a RIP version with audio missing.
> - **You do NOT need `gta_sa.exe` on your Switch SD card** — CarlNX uses its own native ARM64 binary (`gta_sa.nro`). Keep `gta_sa.exe` only in `C:\GTA_SA_Dump\` on your PC so the installer can verify your copy.

---

## Step 5: Copy Files to Your Nintendo Switch microSD Card

Insert your Switch microSD card into your PC (via card reader is fastest and safest). Then choose **one** method:

### Method A: PC GUI Installer (Recommended for Beginners)
1. Download **`CarlNX_v0.8.1_BETA.zip`** from the [CarlNX `v0.8.1` release](https://github.com/Holymagi/CarlNX/releases) and extract **`CarlNX_Installer_v0.8.1_win64.zip`** *(keep the `_internal/` folder next to `CarlNX_Installer.exe`)*.
2. Run **`CarlNX_Installer.exe`** (supports live **EN / ID** language toggle).
3. Select your clean PC v1.0 folder (**`C:\GTA_SA_Dump\`**) as the source and **`sdmc:/switch/CarlNX/`** on your microSD card as the destination.
   - *Tip: The installer automatically checks PC v1.0 & all 16 `audio/streams` files and leaves your PC copy untouched.*
4. After copying completes, download the latest **`gta_sa.nro`** from [**CarlNX `v0.9.1 BETA`**](https://github.com/Holymagi/CarlNX/releases/tag/v0.9.1) and overwrite `sdmc:/switch/CarlNX/gta_sa.nro`.

### Method B: Manual Copy
Copy these folders directly from `C:\GTA_SA_Dump\` into `sdmc:/switch/CarlNX/`:
- `anim/`
- `audio/`
- `data/`
- `models/`
- `text/`
- `movies/` *(optional)*

Then place **`gta_sa.nro`** from the [latest CarlNX release](https://github.com/Holymagi/CarlNX/releases/tag/v0.9.1) inside `sdmc:/switch/CarlNX/`.

Final folder layout on your microSD card:

```text
sdmc:/switch/CarlNX/
├── gta_sa.nro
├── anim/
├── audio/
├── data/
├── models/
├── movies/       (optional)
└── text/
```

---

## Step 6: Launch CarlNX Correctly on Switch

1. Safely eject the microSD card from your PC and insert it back into your Nintendo Switch.
2. Boot into **Atmosphère CFW**.
3. **Hold the `R` button** while launching any installed game/title to open Homebrew Menu in **Title Takeover (Full RAM)** mode.
   - ⚠️ **Do NOT launch CarlNX from the Album (Applet Mode)** — it does not have enough RAM and is not supported.
4. Select **CarlNX** and wait for the Arcade-Style Boot Check screen to verify your files.
   - All required files should display **`OK`** in white!
5. *(Optional)* Delete your temporary `C:\GTA_SA_Dump\` folder on PC only after verifying the game runs cleanly on your Switch — or keep it as a clean backup for future mods or updates!

---

## ❓ Beginner Troubleshooting FAQ

- **Why does my game folder have *Unreal Engine* / `Gameface` folders?**
  You installed **GTA: San Andreas – The Definitive Edition**. CarlNX only supports the **classic** PC version (`2005` release / Steam Classic / RGL Classic).
- **CarlNX shows a yellow caution box (`CAUTION : BOOT ERROR 01`) with a `1710 Hz` beep!**
  One or more required files are listed in red as **`MISSING`** (for example `MODELS/GTA3.IMG`). Re-copy the missing file(s) from `C:\GTA_SA_Dump\` to `sdmc:/switch/CarlNX/` and make sure your microSD transfer was not interrupted.
- **Steam or Rockstar Games Launcher complains after I downgraded!**
  This happens if you ran Jetpack Downgrader on your original folder instead of a copy. Use **Verify integrity of game files** in Steam / RGL to restore your original PC installation, then copy it to `C:\GTA_SA_Dump\` before downgrading.
- **Jetpack Downgrader won't open or throws permission errors.**
  Install **.NET Framework 4.8**, verify you downloaded the tool from the [official GitHub](https://github.com/Zalexanninev15/Jetpack-Downgrader/releases), and make sure `C:\GTA_SA_Dump\` is **not** inside `C:\Program Files`.
- **Radio music or voice dialogue is missing.**
  Check `sdmc:/switch/CarlNX/audio/streams/` and make sure all 16 files (`AA` through `TK`) are present and intact.
- **Game freezes or refuses to boot with out-of-memory errors.**
  Always launch via **Title Takeover** (hold **`R`** on an installed Switch title), never through the Album / Applet Mode.
- **Still need help?**
  Post your `sdmc:/switch/CarlNX/user/carlnx.log` (and `carlnx_install.log` if you used the installer) in the [CarlNX Discord](https://discord.gg/zmZqHVWUhZ) — note that troubleshooting is only provided for clean, legally obtained PC v1.0 files.

---

<div align="center">
  <a href="README.md">← Back to Main README</a> •
  <a href="https://github.com/Holymagi/CarlNX/releases/tag/v0.9.1">Download CarlNX v0.9.1 BETA</a> •
  <a href="https://discord.gg/zmZqHVWUhZ">Discord Support</a>
</div>
