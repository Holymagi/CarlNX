# Project Ganton Installer

Copies the files of your own PC game to the SD card of your Switch, for the two ports of Project Ganton:

| Game | Port | Folder on the SD card |
|---|---|---|
| GTA: San Andreas (PC v1.0) | [CarlNX](https://github.com/Holymagi/CarlNX) | `switch/CarlNX` |
| GTA III (PC) | [LibertyNX](https://github.com/Holymagi/LibertyNX) | `switch/LibertyNX` |

It works offline, contains no game files, and never changes your PC copy. Saves and settings already on the SD card stay as they are.

## How to use it

1. Put `gta_sa.nro` (CarlNX) or `LibertyNX.nro` (LibertyNX) next to the installer. Without it, only the game files are copied and you add the `.nro` yourself.
2. Start the installer and choose the card of your game.
3. Choose the PC game folder. For a disc, install the game on the PC first, then choose that folder.
4. Choose the SD card. If exactly one Switch card is plugged in, it is filled in already. The root of the card is enough; the installer makes the `switch` folder itself.
5. Press the **Install** button.

`Advanced Options` has Auto-Detect, the language (EN / ID), your own music for User Tracks, and CarlNX-Mods.

### Linux

Download the `.AppImage`, allow it to run, then start it:

```
chmod +x ProjectGanton_Installer_*_linux-x86_64.AppImage
./ProjectGanton_Installer_*_linux-x86_64.AppImage
```

If it says that FUSE is missing, add `--appimage-extract-and-run` to the second line, or use the `.tar.gz`. Put the `.nro` next to the `.AppImage` file itself.

At the end the installer waits until all data is on the card ("Syncing data to SD card… do not unplug"). This can take minutes with a slow card. Eject the card when it says that the port is installed.

## What the installer checks

| Result | Meaning |
|---|---|
| `Files Verified` | All the files are there and the version is right. |
| `Needs v1.0` | San Andreas from Steam or Rockstar. Downgrade a copy of the folder to v1.0 first. |
| `Unsupported` | It can be installed, but bug reports are not accepted: the copy is modded, or looks unofficial. |
| `Incomplete` | Files are missing or cut, so it can't be installed. The window names them. |

A copy counts as unofficial only when the name of a known repack or piracy site is in the name of its folder, or in the files next to the game's `.exe`. The `.exe` itself is never used as proof, because a legal downgrade can leave the same one. `Files Verified` is about the files and does not prove a purchase.

The classic PC versions are sold in [Grand Theft Auto: The Trilogy](https://store.rockstargames.com/game/buy-grand-theft-auto-the-trilogy) on the Rockstar Games Store.

## Run or build it from the source

Needs Python 3.10 or later with `customtkinter` and `pillow`:

```
python carlnx_installer.py
```

- Windows: `build_public.ps1` makes the program's folder and its `.zip`. It needs the exact versions in `requirements-windows.txt`: `py -m pip install -r requirements-windows.txt`. With `-CheckOnly` it only checks them.
- Linux (x86-64): `build_linux.sh` makes an `.AppImage` and a `.tar.gz` (needs `podman` or `docker`).
- GitHub: [`installer.yml`](../../.github/workflows/installer.yml) makes both for each tag and puts them into its draft release.
- Tests: `python carlnx_installer.py --self-test report.json`

## Support the project

Everything here is free. If you would like to help: [Ko-fi](https://ko-fi.com/gantonproject) · [Tako](https://tako.id/hananookleafproject/gift)
