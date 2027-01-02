import ctypes
import hashlib
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import threading
import time
import tkinter
import webbrowser
from dataclasses import dataclass, field
from datetime import datetime, timezone
from tkinter import filedialog, messagebox
from typing import Callable, Dict, List, Optional, Set, Tuple

import customtkinter as ctk

try:
    import winreg
except ImportError:
    winreg = None

try:
    from PIL import Image, ImageTk
except ImportError:
    Image = ImageTk = None

try:
    from carlnx_txd_patcher import patch_loadscs_txd
except ImportError:
    patch_loadscs_txd = None


# ==============================================================================
# 1. KONFIGURASI & KONSTANTA
# ==============================================================================
class AppConfig:
    APP_NAME = "Project Ganton Installer"
    APP_VERSION = "v1.0.2"
    DISCORD_INVITE_URL = "https://discord.gg/zmZqHVWUhZ"
    KOFI_URL = "https://ko-fi.com/gantonproject"
    TAKO_URL = "https://tako.id/hananookleafproject/gift"
    DOWNGRADE_TOOLS_URL = "https://github.com/Zalexanninev15/Jetpack-Downgrader/releases"
    # Versi klasik III, Vice City & San Andreas (bukan Definitive Edition)
    STORE_URL = "https://store.rockstargames.com/game/buy-grand-theft-auto-the-trilogy"

    # Bisa di-override saat build lewat env var CARLNX_LOG_SALT
    LOG_SIGNING_SALT = os.environ.get("CARLNX_LOG_SALT", "GANTON_RC_2026_SIG_V1")
    DEV_PROFILE_ENABLED = os.environ.get("CARLNX_DEV_PROFILE", "0") == "1"

    COPY_CHUNK_BYTES = 4 * 1024 * 1024  # 4 MB chunk agar progress bar halus & responsif
    DISK_SAFETY_MARGIN_BYTES = 64 * 1024 * 1024  # Buffer aman 64 MB di SD Card
    MIN_STREAM_BYTES = 1 * 1024 * 1024  # 1 MB per stasiun radio (cegah dummy / 0 KB)

    # --- GTA: SAN ANDREAS ---
    # gta_sa.exe v1.0 dengan SecuROM sudah dilepas: hasil downgrade Steam/Rockstar, atau salinan disc dengan exe no-CD
    V10_EXE_SIZES = {14383616, 14386176}
    # gta_sa.exe v1.0 lain, termasuk exe disc asli yang masih memakai SecuROM (AS & Eropa)
    V10_EXE_MD5 = {
        "9f2d711dbf1fbbcda5ff9418a2cc1ef5",
        "e7697a085336f974a4a6102a51223960",
        "91a9f6611addfb46682b56f9e247db84",
        "9369501599574d19ac93de41547c4ec1",
    }

    # File inti selain audio. Yang sering dibuang versi RIP: cutscene (cuts.img) dan audio
    SA_REQUIRED_FILES = (
        "anim/anim.img", "anim/cuts.img", "anim/ped.ifp", "data/default.dat", "data/gta.dat", "data/script/main.scm",
        "data/script/script.img", "data/Paths/carrec.img", "models/cutscene.img", "models/fonts.txd", "models/gta3.img",
        "models/gta_int.img", "models/player.img", "text/american.gxt", "audio/CONFIG/StrmPaks.dat",
        "audio/CONFIG/TrakLkup.dat",
    )

    # 16 file stream wajib di audio/streams/
    REQUIRED_BASE_STREAMS = ["AA", "ADVERTS", "AMBIENCE", "BEATS", "CUTSCENE"]
    REQUIRED_RADIO_STREAMS = ["CH", "CO", "CR", "DS", "HC", "MH", "MR", "NJ", "RE", "RG", "TK"]
    REQUIRED_STREAMS = REQUIRED_BASE_STREAMS + REQUIRED_RADIO_STREAMS
    MIN_AUDIO_DIR_GB = 2.4              # Minimal 2.4 GB total folder audio (cegah versi RIP)

    # audio/CONFIG PC v1.0: ukuran tetap, engine memakai 710 bank (12 byte per bank di BankLkup.dat)
    AUDIO_CONFIG_SIZES = {"BankLkup.dat": 8520, "BankSlot.dat": 216902, "PakFiles.dat": 468}
    # audio/SFX sesuai urutan PakFiles.dat. Ukuran tiap file harus sama dengan akhir bank terakhirnya di BankLkup.dat
    SFX_FILES = ["FEET", "GENRL", "PAIN_A", "SCRIPT", "SPC_EA", "SPC_FA", "SPC_GA", "SPC_NA", "SPC_PA"]
    SFX_BANK_HEADER_BYTES = 4804
    V10_GENRL_BYTES = 25170572

    # --- GTA III --- daftar yang sama dengan AssetCheck.cpp & StreamedNameTable di LibertyNX
    III_REQUIRED_FILES = (
        "models/gta3.img", "models/gta3.dir", "models/fonts.txd", "models/frontend.txd", "models/menu.txd",
        "models/hud.txd", "models/particle.txd", "models/coll/peds.col", "models/generic/arrow.dff",
        "models/generic/zonecylb.dff", "anim/ped.ifp", "anim/cuts.img", "anim/cuts.dir", "txd/loadsc0.txd",
        "text/american.gxt", "audio/sfx.raw", "audio/sfx.sdt", "data/main.scm", "data/carcols.dat", "data/cullzone.dat",
        "data/fistfite.dat", "data/handling.cfg", "data/object.dat", "data/particle.cfg", "data/ped.dat",
        "data/pedgrp.dat", "data/pedstats.dat", "data/surface.dat", "data/timecyc.dat", "data/water.dat",
        "data/waterpro.dat", "data/weapon.dat", "data/paths/flight.dat", "data/paths/flight2.dat",
        "data/paths/flight3.dat", "data/paths/flight4.dat", "data/paths/tracks.dat", "data/paths/tracks2.dat",
    )
    # File peta lainnya disebut di dua file ini
    III_LEVEL_FILES = ("data/default.dat", "data/gta3.dat")
    III_LEVEL_KEYWORDS = {"IDE", "IPL", "TEXDICTION", "MODELFILE", "HIERFILE", "COLFILE", "MAPZONE"}
    III_RADIO = ("head", "class", "kjah", "rise", "lips", "game", "msx", "flash", "chat")
    III_AUDIO = III_RADIO + tuple(
        """
        police city water comopen subopen jb bet l1_lg l2_dsb l3_dm l4_pap l5_tfb j0_dm2 j1_lfl j2_kcl j3_vh j4_eth
        j5_dst j6_tbj t1_tol t2_tpu t3_mas t4_tat t5_bf s0_mas s1_pf s2_ctg s3_rtc s5_lrq s4_bdba s4_bdbb s2_ctg2
        s4_bdbd s5_lrqb s5_lrqc a1_sso a2_pp a3_ss a4_pdr a5_k2ft k1_kbo k2_gis k3_ds k4_shi k5_sd r0_pdr2 r1_sw r2_ap
        r3_ed r4_gf r5_pb r6_mm d1_stog d2_kk d3_ado d5_es d7_mld d4_gta d4_gta2 d6_sts a6_bait a7_etg a8_ps a9_asd
        k4_shi2 c1_tex el_ph1 el_ph2 el_ph3 el_ph4 yd_ph1 yd_ph2 yd_ph3 yd_ph4 hd_ph1 hd_ph2 hd_ph3 hd_ph4 hd_ph5 mt_ph1
        mt_ph2 mt_ph3 mt_ph4 miscom end lib_a1 lib_a2 lib_a lib_b lib_c lib_d l2_a j4t_1 j4t_2 j4t_3 j4t_4 j4_a j4_b j4_c
        j4_d j4_e j4_f j6_1 j6_a j6_b j6_c j6_d t4_a s1_a s1_a1 s1_b s1_c s1_c1 s1_d s1_e s1_f s1_g s1_h s1_i s1_j s1_k
        s1_l s3_a s3_b el3_a mf1_a mf2_a mf3_a mf3_b mf3_b1 mf3_c mf4_a mf4_b mf4_c a1_a a3_a a5_a a4_a a4_b a4_c a4_d
        k1_a k3_a r1_a r2_a r2_b r2_c r2_d r2_e r2_f r2_g r2_h r5_a r6_a r6_a1 r6_b lo2_a lo6_a yd2_a yd2_b yd2_c yd2_c1
        yd2_d yd2_e yd2_f yd2_g yd2_h yd2_ass yd2_ok h5_a h5_b h5_c ammu_a ammu_b ammu_c door_1 door_2 door_3 door_4
        door_5 door_6 t3_a t3_b t3_c k1_b cat1
        """.split()
    )

    # --- DETEKSI SALINAN TIDAK RESMI ---
    # Hanya nama situs/grup repack yang dihitung sebagai bukti, dan hanya di nama folder, nama file, serta file teks di
    # root game. gta_sa.exe tidak pernah menjadi bukti: hasil downgrade Steam/Rockstar yang sah memakai exe yang sama.
    # Titik, garis, dan spasi dianggap sama ("igg-games" = "igg games").
    PIRACY_STRONG = {
        "steamunlocked", "igg games", "igggames", "oceanofgames", "ocean of games", "fitgirl", "dodi repack",
        "dodi repacks", "ovagames", "kuyhaa", "bagas31", "yasir252", "skidrow", "skidrowreloaded", "elamigos",
        "piratebay", "the pirate bay", "thepiratebay", "razor1911", "gta extreme indonesia",
    }
    PIRACY_STRONG_FOLDER = {"hoodlum", "repack", "repacks"}     # hanya jika menjadi nama folder game
    PIRACY_STRONG_RELEASE_FILE = {"hoodlum", "codex", "repack"}  # hanya jika menjadi nama file .nfo / .url
    # Kata yang juga muncul di catatan biasa: dicatat di log, tidak pernah memunculkan peringatan
    PIRACY_WEAK = {"torrent", "codex", "repack", "hoodlum", "cracked by", "dodi", "gtaind"}
    ALLOWED_SOURCES = {"tendoku", "darknsp"}

    MOD_FOLDERS_EXACT = {"cleo", "modloader", "samp", "moonloader", "scripts", "asi"}
    MOD_FILES_EXACT = {"samp.exe", "enbseries.ini", "d3d8.dll", "d3d9.dll", "modloader.asi", "cleo.asi"}
    MOD_FILE_EXTENSIONS = {".asi", ".cs", ".cleo", ".lua", ".sf"}
    MOD_NAME_HINTS = {"extreme", "modpack", "gta indo", "gta extreme"}

    GAMES = {
        "SA": {
            "title": "GTA: San Andreas",
            "emblem": "emblem_carlnx.png",
            "exe_name": "gta_sa.exe",
            # movies/ tidak disalin
            "folders": ("anim", "audio", "data", "models", "text"),
            "root_files": ("stream.ini",),
            "skip_files": frozenset(),
            "optional_movies": False,
            "steam_folder": "Grand Theft Auto San Andreas",
            "registry": (
                (r"Rockstar Games\Grand Theft Auto San Andreas", "InstallFolder"),
                (r"Rockstar Games\GTA San Andreas\Installation", "ExePath"),
            ),
            "install_folders": ("Grand Theft Auto San Andreas", "GTA San Andreas"),
            "accent": "#12A673", "accent_hover": "#0E8A5F", "accent_text": "#3DDC9F", "card_bg": "#0E211C",
        },
        "III": {
            "title": "GTA III",
            "emblem": "emblem_libertynx.png",
            "exe_name": "gta3.exe",
            "folders": ("anim", "audio", "data", "models", "text", "txd"),
            "root_files": (),
            # Cache tekstur & kartu grafis milik PC (ratusan MB): LibertyNX membuat versinya sendiri saat pertama dibuka
            "skip_files": frozenset({"models/txd.img", "models/txd.dir", "data/caps.dat"}),
            "optional_movies": True,
            "steam_folder": "Grand Theft Auto 3",
            "registry": ((r"Rockstar Games\Grand Theft Auto III", "InstallFolder"),),
            "install_folders": ("Grand Theft Auto III", "GTAIII", "GTA III"),
            "accent": "#2F7DF6", "accent_hover": "#2567D1", "accent_text": "#7DB2FF", "card_bg": "#0F1B33",
        },
    }

    # release_sha256: file dari rilis resmi. Hasil cek hanya dicatat di log, build lain tetap boleh dipasang
    BUILD_PROFILES = {
        "Standard (CarlNX)": {
            "game": "SA",
            "port_name": "CarlNX",
            "port_version": "v1.0.2",
            "nro_name": "gta_sa.nro",
            "symbols_name": "gta_sa.elf.symbols.txt",
            "folder_name": "CarlNX",
            "install_log": "carlnx_install.log",
            "game_log": "carlnx.log",
            "release_sha256": {
                "gta_sa.nro": "a688888163c9f420302d77a0652b13ad3634b4d6b7a7d4f14f0faf58b3de1b8f",
                "gta_sa.elf.symbols.txt": "cb4fd854cab92e7e49693ecacb33d4d832b4c8300cf5c4c65409d3e1f0df8b7b",
            },
            "dev_only": False,
        },
        "Standard (LibertyNX)": {
            "game": "III",
            "port_name": "LibertyNX",
            "port_version": "v0.1.0",
            "nro_name": "LibertyNX.nro",
            "symbols_name": "LibertyNX.elf.symbols.txt",
            "folder_name": "LibertyNX",
            "install_log": "libertynx_install.log",
            "game_log": "libertynx.log",
            "release_sha256": {
                "LibertyNX.nro": "f0848555d5f4aedd3da5634cdd617cf0ffd82d85e9f2de124221ab7a47ff9b9b",
                "LibertyNX.elf.symbols.txt": "a2307a07232e44f31fdf1fc79b8985dbb4af91448bac87d4a3d201c21040d681",
            },
            "dev_only": False,
        },
        "DarkNSP / Tendoku": {
            "game": "SA",
            "port_name": "SA Switch",
            "port_version": "",
            "nro_name": "sa_switch.nro",
            "folder_name": "sa_switch",
            "install_log": "carlnx_install.log",
            "game_log": "",
            "support_hint_key": "support_hint_darknsp",
            "dev_only": True,
        },
    }

    # Folder port di dalam switch/: jika SD Card diarahkan ke salah satunya, port lain dipasang di sebelahnya
    PORT_FOLDERS = {"carlnx", "carlnx-asi", "libertynx", "sa_switch"}

    @classmethod
    def get_available_profiles(cls, game: Optional[str] = None) -> Dict[str, dict]:
        return {
            name: cfg
            for name, cfg in cls.BUILD_PROFILES.items()
            if (cls.DEV_PROFILE_ENABLED or not cfg["dev_only"]) and game in (None, cfg["game"])
        }


I18N: Dict[str, Dict[str, str]] = {
    "EN": {
        # Jendela utama
        "subtitle": "Switch Homebrew Setup",
        "lbl_support": "Support",
        "lbl_game_folder": "PC Game Folder / DVD",
        "ph_game_dir": "Your {game} folder on this PC",
        "lbl_sd": "Switch SD Card",
        "ph_sd_dir": "The SD card, for example E:\\",
        "btn_browse": "Browse",
        "btn_advanced": "Advanced Options",
        "btn_show_log": "Show Log",
        "btn_hide_log": "Hide Log",
        "btn_install": "INSTALL {port} TO SD CARD",
        "btn_cancel": "CANCEL",
        "btn_cancelling": "CANCELLING...",
        "btn_downgrade": "Get Jetpack Downgrader",
        "badge_port": "Switch Port",
        "badge_verified": "Files Verified",
        "badge_unsupported": "Unsupported",
        "badge_incomplete": "Incomplete",
        "badge_downgrade": "Needs v1.0",
        "badge_not_found": "Not Found",
        # Advanced Options
        "btn_auto_detect": "Auto-Detect Game",
        "lbl_language": "Language",
        "lbl_build_profile": "Build profile",
        "lbl_output_target": "Installs to: {path}",
        "lbl_default_target": "Installs to: switch/{folder}/ on the SD card",
        "chk_copy_nro": "Copy {nro} if it is next to the installer",
        "chk_movies": "Copy the intro videos (movies folder)",
        "chk_mods_available": "Install CarlNX-Mods: ASI Loader, ModLoader & CLEO (experimental)",
        "chk_mods_unavailable": "CarlNX-Mods (experimental): package not found next to the installer",
        "chk_copy_mp3": "Copy my music to User Tracks",
        "ph_mp3_dir": "Folder with .mp3, .ogg or .wav files",
        # Status satu baris
        "st_waiting": "Choose your {game} folder to start",
        "st_need_sd": "{game} files verified. Now choose the SD card",
        "st_ready": "Ready to install {port}",
        "st_ready_mods": "Ready to install {port}. Mods were found in this copy, so it is not supported",
        "st_ready_pirated": "Ready to install {port}. Unofficial copy, so it is not supported",
        "prog_preparing": "Checking the files and the free space...",
        "prog_disk_full": "Not enough free space on the SD card",
        "prog_cancelled": "Installation cancelled",
        "prog_manifest": "Writing the install log...",
        "prog_sync": "Syncing data to SD card… do not unplug ({seconds:.0f} s)",
        "prog_done": "{port} is installed. Hold R while you start a game, then open it in the Homebrew Menu",
        "prog_done_void": "{port} is installed, without support. Hold R while you start a game to open it",
        "prog_failed": "Failed: {err}",
        # Hasil pemeriksaan folder
        "val_select_valid": "Choose a {game} folder that exists",
        "val_wrong_folder": "This is not a {game} folder. Choose the folder that contains {exe}",
        "val_other_game": "This is a {other} folder. Choose the {other} card above, or another folder",
        "val_disc": "This disc is not installed yet. Install {game} from it first, then choose the installed folder",
        "val_wrong_version": "This copy is not v1.0 ({exe}: {exe_size:,} bytes). Downgrade a copy of the folder to v1.0 first",
        "val_alt_exe": "This is the Steam or Rockstar version. Downgrade a copy of the folder to v1.0 first",
        "val_incomplete": "Incomplete copy, so it can't be installed. {reason}",
        "inc_files": "Missing: {names}.",
        "aud_no_subdirs": "The folder audio/streams or audio/SFX is missing.",
        "aud_missing_streams": "Missing radio files ({missing} of {total}): {names}.",
        "aud_missing_voices": "Missing sound files ({missing} of {total}): {names}.",
        "aud_corrupt_streams": "Empty radio files: {names}.",
        "aud_rip_detected": "The audio was cut ({audio_gb:.2f} GB, at least {min_gb:.1f} GB expected).",
        "aud_missing_file": "audio/{name} is missing.",
        "aud_wrong_size": "audio/{name} is {size:,} bytes, expected {expected:,}.",
        # Dialog
        "dlg_piracy_title": "Unofficial copy detected",
        "dlg_piracy_msg": (
            "This copy of {game} looks unofficial (pirated, cracked or repacked).\n\n"
            "Found: {findings}\n\n"
            "Project Ganton does not accept bug reports from pirated or incomplete copies. You can still install it, but "
            "it is marked UNSUPPORTED here and in the install log.\n\n"
            "Please buy the official classic PC version from the Rockstar Games Store "
            "(Grand Theft Auto: The Trilogy).\n\n"
            "Open the store page now?"
        ),
        "dlg_incomplete_title": "Incomplete copy",
        "dlg_incomplete_msg": (
            "This copy of {game} is incomplete or ripped, so it can't be installed.\n\n"
            "{reason}\n\n"
            "If you own the game, install it again with the full option, or verify its files in Steam or the Rockstar "
            "Games Launcher. Project Ganton does not accept bug reports from pirated or incomplete copies.\n\n"
            "The official classic PC version is sold in the Rockstar Games Store (Grand Theft Auto: The Trilogy).\n\n"
            "Open the store page now?"
        ),
        "dlg_mods_title": "Experimental mod support",
        "dlg_mods_confirm": (
            "CarlNX-Mods is EXPERIMENTAL and can crash the game or break a save.\n\n"
            "Back up switch/CarlNX/user/ (your saves) first, and only use plugins and scripts from people you trust.\n\n"
            "Continue with mods?"
        ),
        "dlg_installing_title": "Installation in progress",
        "dlg_installing_msg": "Files are still being copied. Cancel the installation and close the installer?",
        "dlg_browse_game": "Choose the {game} folder on this PC",
        "dlg_browse_sd": "Choose the Switch SD card",
        "dlg_browse_mp3": "Choose the folder with your music",
        "dlg_no_target_title": "No SD card chosen",
        "dlg_no_target_msg": "Choose the SD card first.",
        "dlg_same_folder_title": "Same folder",
        "dlg_same_folder_msg": (
            "The game folder and the target are inside each other:\n{game_dir}\n{target_dir}\n\n"
            "Choose the SD card as the target, so your PC files stay untouched."
        ),
        "dlg_bad_mp3_title": "No music folder chosen",
        "dlg_bad_mp3_msg": "Choose the folder with your music, or turn off User Tracks.",
        "dlg_disk_full_title": "Not enough free space",
        "dlg_disk_full_msg": "The SD card needs {need_gb:.2f} GB, but only {avail_gb:.2f} GB is free.",
        "dlg_done_title": "Installation complete",
        "dlg_done_msg": (
            "{port} is on the SD card ({total_files:,} files, {elapsed:.0f} seconds).\n\n"
            "Folder: {target_dir}\n"
            "Install log: {log_name}\n\n"
            "{support_msg}\n\n"
            "To play, hold R while you start an installed game, then open {port} in the Homebrew Menu."
        ),
        "dlg_done_no_nro": "{nro} was not next to the installer. Copy it from the {port} release to the same folder.",
        "dlg_fail_title": "Installation failed",
        "dlg_fail_msg": "An error occurred:\n{err}",
        "support_hint_standard": "For a bug report on Discord, attach {game_log} and {install_log}.",
        "support_hint_darknsp": "DarkNSP/Tendoku channel uses sa_switch.nro; special reports/permissions via Telegram PM.",
        "support_void_note": "UNSUPPORTED: bug reports from this copy are not accepted ({reason}).",
        "void_pirated": "unofficial copy",
        "void_mods": "mods found in the PC folder",
        "mods_done_hint": "Mods: start 'CarlNX (mods)'. The normal CarlNX icon still starts the game without mods.",
        "mods_bad_manifest": "The CarlNX-Mods package is damaged or not supported ({detail}). Download it again.",
        "mods_bad_file": "A file of the CarlNX-Mods package is missing or damaged: {name}. Download it again.",
        "mods_wrong_game": (
            "This CarlNX-Mods package ({version}) is for another CarlNX build: {name} is missing or doesn't match.\n"
            "Use gta_sa.nro and gta_sa.elf.symbols.txt from the CarlNX release the package was made for."
        ),
        # Log
        "log_checked": (
            "{game}: {status} | {platform} | {exe} {exe_size:,} bytes | audio {stream_count}/{stream_total} "
            "({audio_gb:.2f} GB) | mods {mod_count}"
        ),
        "log_piracy_warn": "WARNING: unofficial copy ({findings}). It can be installed, but bug reports are not accepted.",
        "log_piracy_hint": "Info: words that also appear in pirated copies ({findings}). Not counted as proof.",
        "log_profile_changed": "Build profile switched to: {profile}",
        "log_target_set": "SD card set to: {folder}",
        "log_sd_found": "Switch SD card found: {folder}",
        "log_autodetect_found": "Auto-Detect found {game} ({source}): {path}",
        "log_autodetect_miss": "Auto-Detect did not find {game} in the usual Steam, Rockstar and disc folders. Use Browse.",
        "log_cancel_req": "Cancelling, the current file is being stopped...",
        "log_install_start": "Installing {port} {version} to {target_dir}...",
        "log_nro_missing": "Info: {nro} is not next to the installer, so only the game files are copied.",
        "log_nro_release": "{nro} is the official {port} {version} (SHA-256 matches).",
        "log_nro_other": (
            "WARNING: {nro} is not the official {port} {version} (another version, or a damaged download). "
            "Installing it anyway."
        ),
        "log_symbols_missing": "Info: {name} not found next to {nro}, skipping it (only crash reports and mods need it).",
        "log_aborted": "STOPPED: {reason}",
        "log_copy_summary": "{total_files:,} files ({total_gb:.2f} GB) from: {folders}",
        "log_cancelled_user": "Installation cancelled. Files that were already copied stay on the SD card.",
        "log_splash_ok": "The CarlNX notice was added to the loading screen on the SD card.",
        "log_splash_skip": "Info: the loading screen was left as it is ({reason}).",
        "log_scan_manifest": "Listing the PC folder for the install log...",
        "log_sync": "Writing the last data to the SD card. Keep it plugged in until this is done.",
        "log_synced": "All data is on the SD card ({seconds:.0f} seconds).",
        "log_saved": "Install log saved: {log_path} ({elapsed:.0f} seconds)",
        "log_error": "ERROR during installation: {err}",
        "log_mods_active": "CarlNX-Mods {version} enabled: {count} files will be installed.",
        "log_mods_kept": "CarlNX-Mods: kept your own {name}.",
        "log_mods_old": (
            "WARNING: CarlNX-Mods plugins from an earlier install are on the SD Card. "
            "Update them before you start 'CarlNX (mods)' with this gta_sa.nro."
        ),
    },
    "ID": {
        "subtitle": "Switch Homebrew Setup",
        "lbl_support": "Dukung",
        "lbl_game_folder": "Folder Game PC / DVD",
        "ph_game_dir": "Folder {game} di PC ini",
        "lbl_sd": "SD Card Switch",
        "ph_sd_dir": "SD Card, contohnya E:\\",
        "btn_browse": "Pilih",
        "btn_advanced": "Opsi Lanjutan",
        "btn_show_log": "Tampilkan Log",
        "btn_hide_log": "Sembunyikan Log",
        "btn_install": "INSTAL {port} KE SD CARD",
        "btn_cancel": "BATAL",
        "btn_cancelling": "MEMBATALKAN...",
        "btn_downgrade": "Unduh Jetpack Downgrader",
        "badge_port": "Port Switch",
        "badge_verified": "File Terverifikasi",
        "badge_unsupported": "Tidak Didukung",
        "badge_incomplete": "Tidak Lengkap",
        "badge_downgrade": "Perlu v1.0",
        "badge_not_found": "Tidak Ditemukan",
        "btn_auto_detect": "Cari Game Otomatis",
        "lbl_language": "Bahasa",
        "lbl_build_profile": "Profil build",
        "lbl_output_target": "Dipasang ke: {path}",
        "lbl_default_target": "Dipasang ke: switch/{folder}/ di SD Card",
        "chk_copy_nro": "Salin {nro} jika ada di sebelah installer",
        "chk_movies": "Salin video pembuka (folder movies)",
        "chk_mods_available": "Pasang CarlNX-Mods: ASI Loader, ModLoader & CLEO (eksperimental)",
        "chk_mods_unavailable": "CarlNX-Mods (eksperimental): paket tidak ada di sebelah installer",
        "chk_copy_mp3": "Salin musikku ke User Tracks",
        "ph_mp3_dir": "Folder berisi file .mp3, .ogg, atau .wav",
        "st_waiting": "Pilih folder {game} untuk mulai",
        "st_need_sd": "File {game} terverifikasi. Sekarang pilih SD Card",
        "st_ready": "Siap memasang {port}",
        "st_ready_mods": "Siap memasang {port}. Ada mod di salinan ini, jadi tidak didukung",
        "st_ready_pirated": "Siap memasang {port}. Salinan tidak resmi, jadi tidak didukung",
        "prog_preparing": "Memeriksa file dan ruang kosong...",
        "prog_disk_full": "Ruang kosong di SD Card tidak cukup",
        "prog_cancelled": "Instalasi dibatalkan",
        "prog_manifest": "Menulis log instalasi...",
        "prog_sync": "Menyinkronkan data ke kartu SD… jangan dicabut ({seconds:.0f} dtk)",
        "prog_done": "{port} terpasang. Tahan R saat membuka game, lalu buka dari Homebrew Menu",
        "prog_done_void": "{port} terpasang, tanpa dukungan. Tahan R saat membuka game untuk memainkannya",
        "prog_failed": "Gagal: {err}",
        "val_select_valid": "Pilih folder {game} yang benar-benar ada",
        "val_wrong_folder": "Ini bukan folder {game}. Pilih folder yang berisi {exe}",
        "val_other_game": "Ini folder {other}. Pilih kartu {other} di atas, atau folder lain",
        "val_disc": "Disc ini belum diinstal. Instal dulu {game} dari disc, lalu pilih folder hasil instalasinya",
        "val_wrong_version": "Salinan ini bukan v1.0 ({exe}: {exe_size:,} byte). Downgrade dulu salinan foldernya ke v1.0",
        "val_alt_exe": "Ini versi Steam atau Rockstar. Downgrade dulu salinan foldernya ke v1.0",
        "val_incomplete": "Salinan tidak lengkap, jadi tidak bisa dipasang. {reason}",
        "inc_files": "File yang hilang: {names}.",
        "aud_no_subdirs": "Folder audio/streams atau audio/SFX tidak ada.",
        "aud_missing_streams": "File radio yang hilang ({missing} dari {total}): {names}.",
        "aud_missing_voices": "File suara yang hilang ({missing} dari {total}): {names}.",
        "aud_corrupt_streams": "File radio kosong: {names}.",
        "aud_rip_detected": "Audionya dipotong ({audio_gb:.2f} GB, seharusnya minimal {min_gb:.1f} GB).",
        "aud_missing_file": "audio/{name} tidak ada.",
        "aud_wrong_size": "audio/{name} berukuran {size:,} byte, seharusnya {expected:,}.",
        "dlg_piracy_title": "Salinan tidak resmi terdeteksi",
        "dlg_piracy_msg": (
            "Salinan {game} ini tampaknya tidak resmi (bajakan, crack, atau repack).\n\n"
            "Ditemukan: {findings}\n\n"
            "Project Ganton tidak menerima laporan bug dari salinan bajakan atau tidak lengkap. Kamu tetap bisa "
            "memasangnya, tetapi statusnya TIDAK DIDUKUNG di sini dan di log instalasi.\n\n"
            "Silakan beli versi PC klasik resmi di Rockstar Games Store (Grand Theft Auto: The Trilogy).\n\n"
            "Buka halaman tokonya sekarang?"
        ),
        "dlg_incomplete_title": "Salinan tidak lengkap",
        "dlg_incomplete_msg": (
            "Salinan {game} ini tidak lengkap atau hasil rip, jadi tidak bisa dipasang.\n\n"
            "{reason}\n\n"
            "Jika kamu memiliki gamenya, instal ulang dengan pilihan lengkap (full), atau verifikasi filenya di Steam atau "
            "Rockstar Games Launcher. Project Ganton tidak menerima laporan bug dari salinan bajakan atau tidak lengkap.\n\n"
            "Versi PC klasik resmi dijual di Rockstar Games Store (Grand Theft Auto: The Trilogy).\n\n"
            "Buka halaman tokonya sekarang?"
        ),
        "dlg_mods_title": "Dukungan mod eksperimental",
        "dlg_mods_confirm": (
            "CarlNX-Mods masih EKSPERIMENTAL dan bisa membuat game crash atau merusak save.\n\n"
            "Backup dulu switch/CarlNX/user/ (save kamu), dan pakai plugin serta skrip hanya dari orang yang kamu percaya.\n\n"
            "Lanjut dengan mod?"
        ),
        "dlg_installing_title": "Instalasi sedang berjalan",
        "dlg_installing_msg": "File masih disalin. Batalkan instalasi dan tutup installer?",
        "dlg_browse_game": "Pilih folder {game} di PC ini",
        "dlg_browse_sd": "Pilih SD Card Switch",
        "dlg_browse_mp3": "Pilih folder musikmu",
        "dlg_no_target_title": "SD Card belum dipilih",
        "dlg_no_target_msg": "Pilih SD Card terlebih dahulu.",
        "dlg_same_folder_title": "Folder yang sama",
        "dlg_same_folder_msg": (
            "Folder game dan target berada di dalam satu sama lain:\n{game_dir}\n{target_dir}\n\n"
            "Pilih SD Card sebagai target supaya file PC-mu tidak berubah."
        ),
        "dlg_bad_mp3_title": "Folder musik belum dipilih",
        "dlg_bad_mp3_msg": "Pilih folder musikmu, atau matikan User Tracks.",
        "dlg_disk_full_title": "Ruang kosong tidak cukup",
        "dlg_disk_full_msg": "SD Card butuh {need_gb:.2f} GB, tetapi hanya {avail_gb:.2f} GB yang kosong.",
        "dlg_done_title": "Instalasi selesai",
        "dlg_done_msg": (
            "{port} sudah ada di SD Card ({total_files:,} file, {elapsed:.0f} detik).\n\n"
            "Folder: {target_dir}\n"
            "Log instalasi: {log_name}\n\n"
            "{support_msg}\n\n"
            "Untuk bermain, tahan R saat membuka game yang terpasang, lalu buka {port} dari Homebrew Menu."
        ),
        "dlg_done_no_nro": "{nro} tidak ada di sebelah installer. Salin dari rilis {port} ke folder yang sama.",
        "dlg_fail_title": "Instalasi gagal",
        "dlg_fail_msg": "Terjadi kesalahan:\n{err}",
        "support_hint_standard": "Untuk lapor bug di Discord, lampirkan {game_log} dan {install_log}.",
        "support_hint_darknsp": "Jalur DarkNSP/Tendoku memakai sa_switch.nro; laporan/izin khusus lewat PM Telegram.",
        "support_void_note": "TIDAK DIDUKUNG: laporan bug dari salinan ini tidak diterima ({reason}).",
        "void_pirated": "salinan tidak resmi",
        "void_mods": "ada mod di folder PC",
        "mods_done_hint": "Mod: buka 'CarlNX (mods)'. Ikon CarlNX biasa tetap menjalankan game tanpa mod.",
        "mods_bad_manifest": "Paket CarlNX-Mods rusak atau tidak didukung ({detail}). Unduh ulang paketnya.",
        "mods_bad_file": "File di paket CarlNX-Mods hilang atau rusak: {name}. Unduh ulang paketnya.",
        "mods_wrong_game": (
            "Paket CarlNX-Mods ini ({version}) untuk build CarlNX lain: {name} tidak ada atau tidak cocok.\n"
            "Pakai gta_sa.nro dan gta_sa.elf.symbols.txt dari rilis CarlNX yang sesuai dengan paket ini."
        ),
        "log_checked": (
            "{game}: {status} | {platform} | {exe} {exe_size:,} byte | audio {stream_count}/{stream_total} "
            "({audio_gb:.2f} GB) | mod {mod_count}"
        ),
        "log_piracy_warn": "PERINGATAN: salinan tidak resmi ({findings}). Bisa dipasang, tetapi laporan bug tidak diterima.",
        "log_piracy_hint": "Info: ada kata yang juga muncul di salinan bajakan ({findings}). Tidak dihitung sebagai bukti.",
        "log_profile_changed": "Profil build diganti ke: {profile}",
        "log_target_set": "SD Card diatur ke: {folder}",
        "log_sd_found": "SD Card Switch ditemukan: {folder}",
        "log_autodetect_found": "{game} ditemukan ({source}): {path}",
        "log_autodetect_miss": "{game} tidak ditemukan di folder Steam, Rockstar, dan disc yang biasa. Pakai tombol Pilih.",
        "log_cancel_req": "Membatalkan, file yang sedang disalin dihentikan...",
        "log_install_start": "Memasang {port} {version} ke {target_dir}...",
        "log_nro_missing": "Info: {nro} tidak ada di sebelah installer, jadi hanya file game yang disalin.",
        "log_nro_release": "{nro} adalah {port} {version} resmi (SHA-256 cocok).",
        "log_nro_other": (
            "PERINGATAN: {nro} bukan {port} {version} resmi (versi lain, atau unduhan rusak). "
            "Tetap dipasang."
        ),
        "log_symbols_missing": "Info: {name} tidak ada di sebelah {nro}, dilewati (hanya untuk laporan crash dan mod).",
        "log_aborted": "DIHENTIKAN: {reason}",
        "log_copy_summary": "{total_files:,} file ({total_gb:.2f} GB) dari: {folders}",
        "log_cancelled_user": "Instalasi dibatalkan. File yang sudah disalin tetap ada di SD Card.",
        "log_splash_ok": "Keterangan CarlNX ditambahkan ke layar loading di SD Card.",
        "log_splash_skip": "Info: layar loading dibiarkan apa adanya ({reason}).",
        "log_scan_manifest": "Mendata isi folder PC untuk log instalasi...",
        "log_sync": "Menulis sisa data ke SD Card. Jangan dicabut sampai selesai.",
        "log_synced": "Semua data sudah ada di SD Card ({seconds:.0f} detik).",
        "log_saved": "Log instalasi tersimpan: {log_path} ({elapsed:.0f} detik)",
        "log_error": "ERROR saat instalasi: {err}",
        "log_mods_active": "CarlNX-Mods {version} aktif: {count} file akan dipasang.",
        "log_mods_kept": "CarlNX-Mods: {name} milikmu dipertahankan.",
        "log_mods_old": (
            "PERINGATAN: Ada plugin CarlNX-Mods dari instalasi sebelumnya di SD Card. "
            "Perbarui dulu sebelum membuka 'CarlNX (mods)' dengan gta_sa.nro ini."
        ),
    },
}


def tr(lang: str, key: str, **kwargs) -> str:
    table = I18N.get(lang, I18N["EN"])
    template = table.get(key, I18N["EN"].get(key, key))
    return template.format(**kwargs) if kwargs else template


@dataclass
class ValidationResult:
    game: str = "SA"
    valid: bool = False
    status: str = "UNCHECKED"
    badge_key: str = "badge_port"
    support_eligible: bool = False
    platform_label: str = "-"
    source_label: str = "Unknown"
    is_pirated: bool = False
    incomplete_reason: str = ""
    piracy_findings: List[str] = field(default_factory=list)
    piracy_hints: List[str] = field(default_factory=list)
    mod_findings: List[str] = field(default_factory=list)
    exe_size: int = 0
    stream_count: int = 0
    stream_total: int = 0
    audio_size_gb: float = 0.0
    needs_downgrade: bool = False
    message: str = ""


@dataclass
class InstallJob:
    """Semua pilihan saat tombol instal ditekan, jadi perubahan di jendela tidak memengaruhi instalasi yang berjalan."""

    sd_root: str
    game_dir: str
    profile_name: str
    prof: dict
    validation: ValidationResult
    install_nro: bool = True
    copy_movies: bool = False
    music_dir: str = ""
    install_mods: bool = False


# ==============================================================================
# 2. ASSET & RESOURCE LOADER (MENDUKUNG PYTHON BIASA & PYINSTALLER .EXE)
# ==============================================================================
class AssetManager:
    def __init__(self):
        self.base_dirs = self._build_base_dirs()
        self._cache: Dict[Tuple[str, Tuple[int, int], float], Optional[ctk.CTkImage]] = {}

    @staticmethod
    def _build_base_dirs() -> List[str]:
        dirs: List[str] = []
        # 1. PyInstaller bundle temp dir (_MEIPASS)
        if getattr(sys, "frozen", False) and hasattr(sys, "_MEIPASS"):
            dirs.append(sys._MEIPASS)
        # 2. Folder tempat .exe berada (jika dibuild)
        if getattr(sys, "frozen", False):
            dirs.append(os.path.dirname(os.path.abspath(sys.executable)))
        # 2b. AppImage: folder tempat file .AppImage berada (sys.executable ada di dalam image-nya)
        if getattr(sys, "frozen", False) and os.environ.get("APPIMAGE"):
            dirs.append(os.path.dirname(os.path.abspath(os.environ["APPIMAGE"])))
        # 3. Folder script .py & current working directory
        dirs.append(os.path.dirname(os.path.abspath(__file__)))
        dirs.append(os.getcwd())
        return list(dict.fromkeys(d for d in dirs if d))

    def find_asset(self, filename: str) -> Optional[str]:
        for directory in self.base_dirs:
            for candidate in (os.path.join(directory, "assets", filename), os.path.join(directory, filename)):
                if os.path.isfile(candidate):
                    return candidate
        return None

    def load_image(self, filename: str, size: Tuple[int, int], brightness: float = 1.0) -> Optional[ctk.CTkImage]:
        key = (filename, size, brightness)
        if key not in self._cache:
            self._cache[key] = None
            path = self.find_asset(filename)
            if path and Image is not None:
                try:
                    img = Image.open(path).convert("RGBA")
                    if brightness != 1.0:
                        red, green, blue, alpha = img.split()
                        faded = [c.point(lambda v: int(v * brightness)) for c in (red, green, blue)]
                        img = Image.merge("RGBA", (*faded, alpha))
                    self._cache[key] = ctk.CTkImage(light_image=img, dark_image=img, size=size)
                except OSError:
                    pass
        return self._cache[key]

    def find_nro_source(self, nro_name: str, folder_name: str = "CarlNX") -> Optional[str]:
        # Prioritaskan folder .exe (saat --onedir/--onefile), lalu script/cwd & folder switch/
        search_roots: List[str] = []
        if getattr(sys, "frozen", False):
            search_roots.append(os.path.dirname(os.path.abspath(sys.executable)))
        search_roots += [d for d in self.base_dirs if d not in search_roots]

        rel_patterns = (
            (nro_name,),
            ("switch", folder_name, nro_name),
            ("..", nro_name),
            ("..", "switch", folder_name, nro_name),
            # "Extract All" di Windows membuat folder ganda, jadi isi zip rilis ada dua tingkat di atas
            ("..", "..", nro_name),
        )
        for directory in search_roots:
            for parts in rel_patterns:
                candidate = os.path.normpath(os.path.join(directory, *parts))
                if os.path.isfile(candidate):
                    return candidate
        return None

    def find_splash_assets(self) -> Tuple[Optional[str], Optional[str]]:
        return self.find_asset("splash_eax.jpeg"), self.find_asset("splash_nvidia_qr.jpeg")

    def find_mods_package(self) -> Optional[str]:
        # Paket CarlNX-Mods dirilis terpisah: folder "CarlNX-Mods*" di sebelah installer (atau satu tingkat di atasnya).
        # Extract zip di Windows sering membuat folder ganda, jadi satu tingkat di dalamnya juga dicek
        for directory in self.base_dirs:
            for parent in (directory, os.path.normpath(os.path.join(directory, ".."))):
                outer = self._mods_named_dirs(parent)
                for candidate in outer + [inner for d in outer for inner in self._mods_named_dirs(d)]:
                    if os.path.isfile(os.path.join(candidate, ModPackage.MANIFEST_NAME)):
                        return candidate
        return None

    @staticmethod
    def _mods_named_dirs(parent: str) -> List[str]:
        try:
            names = sorted(os.listdir(parent), reverse=True)
        except OSError:
            return []
        return [
            os.path.join(parent, name)
            for name in names
            if name.lower().startswith("carlnx-mods") and os.path.isdir(os.path.join(parent, name))
        ]


# ==============================================================================
# 2b. PAKET CARLNX-MODS (OPSIONAL, EKSPERIMENTAL)
# ==============================================================================
def _file_digest(path: str, digest) -> str:
    with open(path, "rb") as f:
        for buf in iter(lambda: f.read(AppConfig.COPY_CHUNK_BYTES), b""):
            digest.update(buf)
    return digest.hexdigest()


def sha256_file(path: str) -> str:
    return _file_digest(path, hashlib.sha256())


def md5_file(path: str) -> str:
    """Hanya untuk mengenali versi gta_sa.exe dari daftar yang sudah umum."""
    return _file_digest(path, hashlib.md5(usedforsecurity=False))


class ModPackageError(Exception):
    """Kesalahan paket mod; i18n_key & kwargs dipakai untuk pesan ke user."""

    def __init__(self, i18n_key: str, **kwargs):
        super().__init__(tr("EN", i18n_key, **kwargs))
        self.i18n_key = i18n_key
        self.kwargs = kwargs


class ModPackage:
    """Paket CarlNX-Mods: carlnx_mods.json + isi SD Card (switch/...).

    Plugin memakai fungsi dan struktur game langsung, jadi satu paket hanya untuk satu build gta_sa.nro. Karena itu
    carlnx_mods.json memuat SHA-256 gta_sa.nro & gta_sa.elf.symbols.txt pasangannya, selain SHA-256 tiap file paket.
    """

    MANIFEST_NAME = "carlnx_mods.json"
    LOADER_PATH = "switch/CarlNX-ASI/CarlNX-ASI.nro"
    PLUGIN_FOLDERS = {"switch/CarlNX/modloader.asi": "modloader", "switch/CarlNX/cleo.asi": "cleo"}
    # Isi folder ini milik user: file yang sudah ada tidak pernah ditimpa
    USER_PREFIXES = ("switch/CarlNX/modloader/", "switch/CarlNX/cleo/")

    def __init__(self, root: str):
        self.root = root
        try:
            with open(os.path.join(root, self.MANIFEST_NAME), "r", encoding="utf-8-sig") as f:
                data = json.load(f)
            if data["schema_version"] not in (1, 2):
                raise ValueError(f"schema_version {data['schema_version']}")
            self.version = str(data["version"])
            # Skema 2: satu paket untuk beberapa versi CarlNX, jadi tidak terikat ke satu gta_sa.nro. Loader sendiri yang
            # menolak symbols dari build lain, lalu game berjalan tanpa mod
            self.game_hashes = {
                name: self._checked_hash(data["game"][name]) if data["schema_version"] == 1 else None
                for name in ("gta_sa.nro", "gta_sa.elf.symbols.txt")
            }
            self.files = {self._checked_path(e["path"]): self._checked_hash(e["sha256"]) for e in data["files"]}
            if self.LOADER_PATH not in self.files or not any(p in self.files for p in self.PLUGIN_FOLDERS):
                raise ValueError("CarlNX-ASI.nro / .asi")
        except (OSError, ValueError, KeyError, TypeError, AttributeError) as exc:
            raise ModPackageError("mods_bad_manifest", detail=f"{type(exc).__name__}: {exc}") from exc

    @staticmethod
    def _checked_hash(value: str) -> str:
        if not re.fullmatch(r"[0-9a-fA-F]{64}", value):
            raise ValueError("sha256")
        return value.lower()

    @classmethod
    def _checked_path(cls, path: str) -> str:
        # Hanya file yang memang milik paket mod: tidak pernah gta_sa.nro, data game, atau user/ (save & setting)
        allowed = path == cls.LOADER_PATH or path in cls.PLUGIN_FOLDERS or path.startswith(cls.USER_PREFIXES)
        parts = path.split("/")
        if not allowed or any(p in ("", ".", "..") or p != p.rstrip(". ") for p in parts) or re.search(r'[\\:*?"<>|]', path):
            raise ValueError(f"path {path!r}")
        return path

    def verify_game(self, nro_path: Optional[str], symbols_path: Optional[str]) -> None:
        for name, path in (("gta_sa.nro", nro_path), ("gta_sa.elf.symbols.txt", symbols_path)):
            expected = self.game_hashes[name]
            if not path or not os.path.isfile(path) or (expected and sha256_file(path) != expected):
                raise ModPackageError("mods_wrong_game", version=self.version, name=name)

    def plan_copy(self, target_dir: str) -> Tuple[List[Tuple[str, str]], List[str]]:
        """Hasil: (file yang disalin, file milik user yang dipertahankan). target_dir = .../switch/CarlNX."""
        switch_dir = os.path.dirname(os.path.normpath(target_dir))
        copies: List[Tuple[str, str]] = []
        kept: List[str] = []
        for path, expected in self.files.items():
            src = os.path.join(self.root, *path.split("/"))
            if not os.path.isfile(src) or sha256_file(src) != expected:
                raise ModPackageError("mods_bad_file", name=path)
            if path.startswith("switch/CarlNX-ASI/"):
                dst = os.path.join(switch_dir, *path.split("/")[1:])
            else:
                dst = os.path.join(target_dir, *path.split("/")[2:])
            if path.startswith(self.USER_PREFIXES) and os.path.exists(dst):
                kept.append(path[len("switch/CarlNX/"):])
            else:
                copies.append((src, dst))
        return copies, kept

    def make_user_folders(self, target_dir: str) -> None:
        for plugin, folder in self.PLUGIN_FOLDERS.items():
            if plugin in self.files:
                os.makedirs(os.path.join(target_dir, folder), exist_ok=True)

    @classmethod
    def has_installed_plugins(cls, target_dir: str) -> bool:
        return any(os.path.isfile(os.path.join(target_dir, p.rsplit("/", 1)[1])) for p in cls.PLUGIN_FOLDERS)


# ==============================================================================
# 3. PEMERIKSAAN FOLDER GAME, AUTO-DETECT, SALINAN TIDAK RESMI & MOD
# ==============================================================================
class GameFolder:
    """Mencari file di folder game tanpa membedakan huruf besar & kecil (Linux), tiap folder hanya dibaca sekali."""

    def __init__(self, root: str):
        self.root = root
        self._listings: Dict[str, Dict[str, str]] = {}

    def names(self, rel_dir: str = "") -> Dict[str, str]:
        """Nama huruf kecil -> path lengkap."""
        key = rel_dir.lower()
        if key not in self._listings:
            path = self.find(rel_dir) if rel_dir else self.root
            try:
                self._listings[key] = {n.lower(): os.path.join(path, n) for n in os.listdir(path)} if path else {}
            except OSError:
                self._listings[key] = {}
        return self._listings[key]

    def find(self, rel_path: str) -> Optional[str]:
        parent, _, name = rel_path.replace("\\", "/").rpartition("/")
        return self.names(parent).get(name.lower())

    def size(self, rel_path: str) -> int:
        """-1 jika tidak ada atau bukan file."""
        path = self.find(rel_path)
        try:
            return os.path.getsize(path) if path and os.path.isfile(path) else -1
        except OSError:
            return -1

    def has_dir(self, rel_path: str) -> bool:
        path = self.find(rel_path)
        return bool(path and os.path.isdir(path))

    def missing_files(self, rel_paths) -> List[str]:
        return [p for p in rel_paths if self.size(p) <= 0]


class GameValidator:
    # Folder Steam di Linux: biasa, Flatpak, dan Snap
    LINUX_STEAM_FOLDERS = (
        "~/.steam/steam",
        "~/.local/share/Steam",
        "~/.var/app/com.valvesoftware.Steam/.local/share/Steam",
        "~/snap/steam/common/.local/share/Steam",
    )

    # data/gta3.dat hanya ada di GTA III, data/gta.dat hanya di San Andreas
    GAME_MARKERS = {"SA": ("data/gta.dat", "gta_sa.exe", "gta-sa.exe"), "III": ("data/gta3.dat", "gta3.exe")}

    @classmethod
    def is_game_folder(cls, game_dir: str, game: str) -> bool:
        folder = GameFolder(game_dir)
        return any(folder.size(marker) >= 0 for marker in cls.GAME_MARKERS[game])

    # --- AUTO-DETECT ---
    @classmethod
    def _find_in_steam(cls, steam_path: str, game: str) -> Optional[str]:
        spec = AppConfig.GAMES[game]
        vdf_path = os.path.join(steam_path, "steamapps", "libraryfolders.vdf")
        libraries = [steam_path]
        if os.path.exists(vdf_path):
            with open(vdf_path, "r", encoding="utf-8", errors="ignore") as f:
                libraries += re.findall(r'"path"\s+"([^"]+)"', f.read())
        found: List[str] = []
        for lib in libraries:
            # Juga salinan di sebelahnya, misalnya "Grand Theft Auto San Andreas_Downgraded"
            common = GameFolder(os.path.join(lib.replace("\\\\", "\\"), "steamapps", "common"))
            found += [
                path for name, path in sorted(common.names().items())
                if name.startswith(spec["steam_folder"].lower()) and cls.is_game_folder(path, game)
            ]
        # gta_sa.exe (v1.0) lebih dulu daripada gta-sa.exe milik Steam, yang masih perlu di-downgrade
        return min(found, key=lambda path: GameFolder(path).size(spec["exe_name"]) < 0, default=None)

    @staticmethod
    def _read_registry(root, key_path: str, value: str) -> Optional[str]:
        try:
            with winreg.OpenKey(root, key_path) as key:
                return str(winreg.QueryValueEx(key, value)[0]).strip().strip('"')
        except OSError:
            return None

    @classmethod
    def auto_detect_install(cls, game: str = "SA") -> Tuple[Optional[str], Optional[str]]:
        spec = AppConfig.GAMES[game]
        steam_roots: List[str] = []
        if sys.platform.startswith("linux"):
            steam_roots = [os.path.expanduser(folder) for folder in cls.LINUX_STEAM_FOLDERS]
        elif winreg:
            steam = cls._read_registry(winreg.HKEY_CURRENT_USER, r"Software\Valve\Steam", "SteamPath")
            steam_roots = [steam] if steam else []
        for steam in steam_roots:
            try:
                candidate = cls._find_in_steam(steam, game)
            except OSError:
                continue
            if candidate:
                return candidate, "Steam"

        # Rockstar Games Launcher & installer disc
        if winreg:
            for key_path, value in spec["registry"]:
                for prefix in ("SOFTWARE\\WOW6432Node\\", "SOFTWARE\\"):
                    path = cls._read_registry(winreg.HKEY_LOCAL_MACHINE, prefix + key_path, value)
                    if path and value == "ExePath":
                        path = os.path.dirname(path)
                    if path and cls.is_game_folder(path, game):
                        return path, cls.detect_platform(path)
        for base in (
            r"C:\Program Files\Rockstar Games",
            r"C:\Program Files\Rockstar Games\Games",
            r"C:\Program Files (x86)\Rockstar Games",
        ):
            for folder in spec["install_folders"]:
                path = os.path.join(base, folder)
                if cls.is_game_folder(path, game):
                    return path, cls.detect_platform(path)
        return None, None

    @staticmethod
    def detect_platform(game_dir: str) -> str:
        norm = game_dir.replace("\\", "/").lower()
        entries = GameFolder(game_dir).names()
        if "steamapps/common" in norm or entries.keys() & {"steam_api.dll", "installscript.vdf", "testapp.exe"}:
            return "Steam"
        if "program files/rockstar games" in norm or entries.keys() & {
            "socialclub.dll", "launcherpatcher.exe", "playgtasa.exe", "playgta3.exe"
        }:
            return "Rockstar Launcher"
        return "Retail / PC copy"

    # --- SALINAN TIDAK RESMI ---
    @staticmethod
    def _find_keywords(text: str, keywords) -> List[str]:
        # Kata utuh saja, dan titik/garis/spasi dianggap sama
        words = f" {re.sub(r'[^a-z0-9]+', ' ', text.lower())} "
        return sorted(kw for kw in keywords if f" {kw} " in words)

    @classmethod
    def detect_source_and_piracy(cls, game_dir: str) -> Tuple[str, List[str], List[str]]:
        """Hasil: (label sumber, bukti salinan tidak resmi, petunjuk lemah yang hanya dicatat)."""
        allowed: Set[str] = set()
        strong: List[str] = []
        weak: List[str] = []

        # Nama folder game dan folder di atasnya, misalnya D:\FitGirl Repack\GTA San Andreas
        path = os.path.normpath(os.path.abspath(game_dir))
        for folder in (os.path.basename(path), os.path.basename(os.path.dirname(path))):
            strong += [f"folder: {folder}" for _ in cls._find_keywords(
                folder, AppConfig.PIRACY_STRONG | AppConfig.PIRACY_STRONG_FOLDER)[:1]]

        for lower, full_path in sorted(GameFolder(game_dir).names().items()):
            if not os.path.isfile(full_path):
                continue
            name = os.path.basename(full_path)
            keywords = set(AppConfig.PIRACY_STRONG)
            if lower.endswith((".nfo", ".url")):
                keywords |= AppConfig.PIRACY_STRONG_RELEASE_FILE
            found = bool(cls._find_keywords(name, keywords))
            hints = cls._find_keywords(name, AppConfig.PIRACY_WEAK)
            allowed.update(cls._find_keywords(name, AppConfig.ALLOWED_SOURCES))

            if lower.endswith((".txt", ".nfo", ".url", ".ini", ".md")):
                try:
                    if os.path.getsize(full_path) < 120 * 1024:
                        with open(full_path, "rb") as f:
                            # Tanpa byte 0, teks UTF-16 juga terbaca
                            content = f.read().replace(b"\x00", b"").decode("utf-8", errors="ignore")
                        allowed.update(cls._find_keywords(content, AppConfig.ALLOWED_SOURCES))
                        text_found = cls._find_keywords(content, AppConfig.PIRACY_STRONG)
                        if text_found and not found:
                            strong.append(f"{name}: {text_found[0]}")
                        hints += cls._find_keywords(content, AppConfig.PIRACY_WEAK)
                except OSError:
                    pass
            if found:
                strong.append(f"file: {name}")
            weak += [f"{name}: {kw}" for kw in sorted(set(hints))]

        if strong:
            label = "Pirated / Repack"
        elif allowed:
            label = f"Whitelisted ({', '.join(sorted(allowed))})"
        else:
            label = "No piracy traces"
        return label, list(dict.fromkeys(strong)), weak

    @staticmethod
    def _exe_sections(exe_path: str) -> List[str]:
        try:
            with open(exe_path, "rb") as f:
                head = f.read(4096)
            pe = struct.unpack_from("<I", head, 0x3C)[0]
            if head[pe:pe + 4] != b"PE\x00\x00":
                return []
            count, optional = struct.unpack_from("<H", head, pe + 6)[0], struct.unpack_from("<H", head, pe + 20)[0]
            first = pe + 24 + optional
            return [head[first + i * 40:first + i * 40 + 8].rstrip(b"\x00").decode("latin-1") for i in range(count)]
        except (OSError, struct.error):
            return []

    # --- MOD ---
    @staticmethod
    def _is_asi_loader_vorbis(dll_path: str) -> bool:
        signatures = (b"vorbishooked", b"*.asi", b"scripts\\", b"modloader")
        try:
            if os.path.getsize(dll_path) > 12 * 1024 * 1024:
                return False
            with open(dll_path, "rb") as f:
                data = f.read().lower()
            return any(sig in data for sig in signatures)
        except OSError:
            return False

    @classmethod
    def detect_mods_and_loader(cls, folder: GameFolder, game: str) -> List[str]:
        findings = []
        for lower, full in sorted(folder.names().items()):
            name = os.path.basename(full)
            if os.path.isdir(full):
                if lower in AppConfig.MOD_FOLDERS_EXACT:
                    findings.append(f"dir:{name}")
            elif lower in AppConfig.MOD_FILES_EXACT or os.path.splitext(lower)[1] in AppConfig.MOD_FILE_EXTENSIONS:
                findings.append(f"file:{name}")
            elif any(hint in lower for hint in AppConfig.MOD_NAME_HINTS):
                findings.append(f"hint:{name}")

        if game == "SA":
            if folder.size("vorbisHooked.dll") >= 0:
                findings.append("asi_loader:vorbisHooked.dll")
            vorbis_file = folder.find("vorbisFile.dll")
            if vorbis_file and cls._is_asi_loader_vorbis(vorbis_file):
                findings.append("asi_loader:vorbisFile.dll(patched)")
            # Mod suara yang BankLkup.dat-nya ikut disesuaikan (yang tidak cocok sudah diblokir check_sound_banks)
            if folder.size("audio/SFX/GENRL") not in (-1, AppConfig.V10_GENRL_BYTES):
                findings.append("modified:audio/SFX/GENRL")
        return findings

    # --- KELENGKAPAN FILE: tiap fungsi mengembalikan alasan jika tidak lengkap, atau None ---
    @staticmethod
    def _short_list(names: List[str], limit: int = 4) -> str:
        return ", ".join(names[:limit]) + (f" (+{len(names) - limit})" if len(names) > limit else "")

    @classmethod
    def check_sa_audio(cls, folder: GameFolder, res: ValidationResult, lang: str) -> Optional[str]:
        res.stream_total = len(AppConfig.REQUIRED_STREAMS)
        if not folder.has_dir("audio/streams") or not folder.has_dir("audio/SFX"):
            return tr(lang, "aud_no_subdirs")

        sizes = {name: folder.size(f"audio/streams/{name}") for name in AppConfig.REQUIRED_STREAMS}
        missing = [name for name, size in sizes.items() if size < 0]
        empty = [name for name, size in sizes.items() if 0 <= size < AppConfig.MIN_STREAM_BYTES]
        res.stream_count = len(sizes) - len(missing) - len(empty)
        if missing:
            return tr(lang, "aud_missing_streams", missing=len(missing), total=len(sizes), names=cls._short_list(missing))
        if empty:
            return tr(lang, "aud_corrupt_streams", names=cls._short_list(empty))
        if res.audio_size_gb < AppConfig.MIN_AUDIO_DIR_GB:
            return tr(lang, "aud_rip_detected", audio_gb=res.audio_size_gb, min_gb=AppConfig.MIN_AUDIO_DIR_GB)
        return cls.check_sound_banks(folder, lang)

    @classmethod
    def check_sound_banks(cls, folder: GameFolder, lang: str = "EN") -> Optional[str]:
        """Pesan error jika CONFIG & SFX tidak cocok satu sama lain (di Switch: "pread failed" di menu utama)."""
        for name, expected in AppConfig.AUDIO_CONFIG_SIZES.items():
            size = folder.size(f"audio/CONFIG/{name}")
            if size < 0:
                return tr(lang, "aud_missing_file", name=f"CONFIG/{name}")
            if size != expected:
                return tr(lang, "aud_wrong_size", name=f"CONFIG/{name}", size=size, expected=expected)

        # Tiap bank di BankLkup.dat: nomor file SFX, 3 byte kosong, offset, ukuran data setelah header
        sfx_ends = [0] * len(AppConfig.SFX_FILES)
        try:
            with open(folder.find("audio/CONFIG/BankLkup.dat") or "", "rb") as f:
                for pak, offset, length in struct.iter_unpack("<B3xII", f.read()):
                    if pak < len(sfx_ends):
                        sfx_ends[pak] = max(sfx_ends[pak], offset + AppConfig.SFX_BANK_HEADER_BYTES + length)
        except OSError as exc:
            return str(exc)

        for name, expected in zip(AppConfig.SFX_FILES, sfx_ends):
            size = folder.size(f"audio/SFX/{name}")
            if size < 0:
                return tr(lang, "aud_missing_file", name=f"SFX/{name}")
            if size != expected:
                return tr(lang, "aud_wrong_size", name=f"SFX/{name}", size=size, expected=expected)
        return None

    @classmethod
    def check_iii_files(cls, folder: GameFolder) -> List[str]:
        """File yang dicari LibertyNX saat mulai, termasuk file peta yang disebut di default.dat & gta3.dat."""
        missing = folder.missing_files(AppConfig.III_REQUIRED_FILES + AppConfig.III_LEVEL_FILES)
        for level_file in AppConfig.III_LEVEL_FILES:
            path = folder.find(level_file)
            if not path:
                continue
            try:
                with open(path, "r", encoding="latin-1") as f:
                    lines = [line.split() for line in f]
            except OSError:
                continue
            # Path ada di kata terakhir, COLFILE punya nomor level sebelumnya
            paths = [w[-1].replace("\\", "/") for w in lines if len(w) > 1 and w[0] in AppConfig.III_LEVEL_KEYWORDS]
            missing += [p for p in folder.missing_files(paths) if p not in missing]
        return missing

    @classmethod
    def check_iii_audio(cls, folder: GameFolder, res: ValidationResult, lang: str) -> Optional[str]:
        sizes: Dict[str, int] = {}
        for lower, path in folder.names("audio").items():
            stem, ext = os.path.splitext(lower)
            if ext in (".wav", ".mp3"):
                sizes[stem] = max(sizes.get(stem, 0), folder.size(f"audio/{lower}"))
        res.stream_total = len(AppConfig.III_AUDIO)
        missing = [name for name in AppConfig.III_AUDIO if sizes.get(name, 0) <= 0]
        res.stream_count = res.stream_total - len(missing)

        radio = [name.upper() for name in missing if name in AppConfig.III_RADIO]
        if radio:
            return tr(lang, "aud_missing_streams", missing=len(radio), total=len(AppConfig.III_RADIO),
                      names=cls._short_list(radio))
        empty = [name.upper() for name in AppConfig.III_RADIO if sizes[name] < AppConfig.MIN_STREAM_BYTES]
        if empty:
            return tr(lang, "aud_corrupt_streams", names=cls._short_list(empty))
        if missing:
            return tr(lang, "aud_missing_voices", missing=len(missing), total=res.stream_total,
                      names=cls._short_list(missing))

        # Tiap suara di sfx.sdt: offset, ukuran, frekuensi, awal & akhir loop. sfx.raw harus memuat semuanya
        try:
            with open(folder.find("audio/sfx.sdt") or "", "rb") as f:
                data = f.read()
        except OSError as exc:
            return str(exc)
        expected = max((o + s for o, s, *_ in struct.iter_unpack("<IIIIi", data[:len(data) // 20 * 20])), default=0)
        size = folder.size("audio/sfx.raw")
        if size < expected:
            return tr(lang, "aud_wrong_size", name="sfx.raw", size=size, expected=expected)
        return None

    # --- PEMERIKSAAN LENGKAP ---
    @staticmethod
    def _is_uninstalled_disc(game_dir: str, folder: GameFolder) -> bool:
        names = folder.names()
        if "setup.exe" in names or "autorun.inf" in names or any(n.endswith(".cab") for n in names):
            return True
        drive = os.path.splitdrive(os.path.abspath(game_dir))[0]
        return os.name == "nt" and bool(drive) and ctypes.windll.kernel32.GetDriveTypeW(drive + "\\") == 5  # DRIVE_CDROM

    @staticmethod
    def _audio_size_gb(folder: GameFolder) -> float:
        total = 0
        for root, _dirs, files in os.walk(folder.find("audio") or ""):
            for name in files:
                try:
                    total += os.path.getsize(os.path.join(root, name))
                except OSError:
                    pass
        return total / (1024 ** 3)

    @classmethod
    def validate(cls, game_dir: str, lang: str = "EN", game: str = "SA") -> ValidationResult:
        res = ValidationResult(game=game)
        spec = AppConfig.GAMES[game]
        title, exe_name = spec["title"], spec["exe_name"]

        def stop(status: str, badge_key: str, message: str) -> ValidationResult:
            res.status, res.badge_key, res.message = status, badge_key, message
            return res

        if not game_dir or not os.path.isdir(game_dir):
            return stop("UNCHECKED", "badge_not_found" if game_dir else "badge_port",
                        tr(lang, "val_select_valid", game=title))

        folder = GameFolder(game_dir)
        is_game = {g: cls.is_game_folder(game_dir, g) for g in cls.GAME_MARKERS}
        other = "III" if game == "SA" else "SA"
        if not is_game[game]:
            if is_game[other]:
                return stop("WRONG_GAME", "badge_not_found",
                            tr(lang, "val_other_game", other=AppConfig.GAMES[other]["title"]))
            if cls._is_uninstalled_disc(game_dir, folder):
                return stop("DISC_NOT_INSTALLED", "badge_not_found", tr(lang, "val_disc", game=title))
            return stop("INVALID_STRUCTURE", "badge_not_found", tr(lang, "val_wrong_folder", game=title, exe=exe_name))

        res.platform_label = cls.detect_platform(game_dir)
        res.source_label, res.piracy_findings, res.piracy_hints = cls.detect_source_and_piracy(game_dir)
        res.is_pirated = bool(res.piracy_findings)
        res.exe_size = max(folder.size(exe_name if folder.size(exe_name) >= 0 else "gta-sa.exe"), 0)

        # 1. Versi San Andreas. Exe GTA III tidak diperiksa: LibertyNX hanya memakai file datanya
        if game == "SA":
            exe_path = folder.find(exe_name)
            if not exe_path:
                if folder.size("gta-sa.exe") >= 0:
                    res.needs_downgrade = True
                    return stop("NEEDS_DOWNGRADE", "badge_downgrade", tr(lang, "val_alt_exe"))
                return stop("MISSING_EXE", "badge_not_found", tr(lang, "val_wrong_folder", game=title, exe=exe_name))
            if res.exe_size not in AppConfig.V10_EXE_SIZES and md5_file(exe_path) not in AppConfig.V10_EXE_MD5:
                res.needs_downgrade = True
                return stop("NEEDS_DOWNGRADE", "badge_downgrade",
                            tr(lang, "val_wrong_version", exe=exe_name, exe_size=res.exe_size))
            if ".HOODLUM" in cls._exe_sections(exe_path):
                res.piracy_hints.append(f"{exe_name}: no-CD build, also made by downgraders")

        # 2. Kelengkapan file (cegah versi RIP)
        res.audio_size_gb = round(cls._audio_size_gb(folder), 2)
        missing = (
            folder.missing_files(AppConfig.SA_REQUIRED_FILES) if game == "SA" else cls.check_iii_files(folder)
        )
        audio_error = (cls.check_sa_audio if game == "SA" else cls.check_iii_audio)(folder, res, lang)
        reasons = [tr(lang, "inc_files", names=cls._short_list(missing))] if missing else []
        if audio_error:
            reasons.append(audio_error)
        if reasons:
            res.incomplete_reason = " ".join(reasons)
            return stop("INCOMPLETE", "badge_incomplete", tr(lang, "val_incomplete", reason=res.incomplete_reason))

        # 3. Status akhir: salinan tidak resmi & mod boleh dipasang, tetapi tanpa dukungan
        res.mod_findings = cls.detect_mods_and_loader(folder, game)
        res.valid = True
        res.support_eligible = not (res.is_pirated or res.mod_findings)
        status = {
            (False, False): "CLEAN",
            (False, True): "DWYOR",
            (True, False): "PIRATED_NO_SUPPORT",
            (True, True): "PIRATED_DWYOR",
        }[res.is_pirated, bool(res.mod_findings)]
        return stop(status, "badge_verified" if res.support_eligible else "badge_unsupported", "")


# ==============================================================================
# 4. GENERATOR LOG INSTALASI (FULL DUMP MANIFEST + SIGNATURE INTEGRITAS)
# ==============================================================================
class SDCard:
    """Mencari SD Card Switch yang terpasang, dan memastikan isinya benar-benar tertulis (Linux)."""

    MOUNT_FOLDERS = ("/run/media/", "/media/", "/mnt/")
    FILE_SYSTEMS = ("vfat", "exfat", "fuseblk")  # Switch hanya membaca FAT32 & exFAT (fuseblk: driver exFAT lama)
    SWITCH_FOLDERS = {"nintendo", "atmosphere", "switch"}
    # Linux menyimpan hasil salinan di memori dulu; di Windows drive lepasan memakai "Quick removal"
    SYNC_NEEDED = sys.platform.startswith("linux")

    @classmethod
    def parse_mounts(cls, mounts: str) -> List[str]:
        """Folder kartu dari isi /proc/mounts. Spasi dalam nama ditulis sebagai \\040."""
        found: List[str] = []
        for line in mounts.splitlines():
            fields = line.split(" ")
            if len(fields) < 4 or fields[2] not in cls.FILE_SYSTEMS or "rw" not in fields[3].split(","):
                continue
            folder = re.sub(r"\\([0-7]{3})", lambda m: chr(int(m.group(1), 8)), fields[1])
            if folder.startswith(cls.MOUNT_FOLDERS) and folder not in found:
                found.append(folder)
        return found

    @classmethod
    def removable_folders(cls) -> List[str]:
        if sys.platform.startswith("linux"):
            try:
                with open("/proc/mounts", encoding="utf-8", errors="surrogateescape") as f:
                    return cls.parse_mounts(f.read())
            except OSError:
                return []
        if os.name == "nt":
            kernel32 = ctypes.windll.kernel32
            kernel32.SetErrorMode(1)  # SEM_FAILCRITICALERRORS: tanpa dialog "no disk" untuk pembaca kartu yang kosong
            drives = (f"{chr(65 + n)}:\\" for n in range(26) if kernel32.GetLogicalDrives() >> n & 1)
            return [drive for drive in drives if kernel32.GetDriveTypeW(drive) == 2]  # DRIVE_REMOVABLE
        return []

    @classmethod
    def has_switch_folders(cls, folder: str) -> bool:
        try:
            return any(e.name.lower() in cls.SWITCH_FOLDERS and e.is_dir() for e in os.scandir(folder))
        except OSError:
            return False

    @classmethod
    def find(cls) -> List[str]:
        return [folder for folder in cls.removable_folders() if cls.has_switch_folders(folder)]

    @classmethod
    def browse_start(cls) -> str:
        """Folder awal dialog: kartu Switch, kartu lain, lalu (Linux) folder tempat kartu biasa dipasang."""
        folders = cls.find() or cls.removable_folders()
        if not folders and sys.platform.startswith("linux"):
            user = os.path.basename(os.path.expanduser("~"))
            folders = [base + name for name in (user, "") for base in cls.MOUNT_FOLDERS[:2]]
        return next(filter(os.path.isdir, folders), "")

    @staticmethod
    def sync(folder: str):
        """Menunggu data kartu ini tertulis. OSError jika kartunya gagal ditulis."""
        syncfs = getattr(ctypes.CDLL(None, use_errno=True), "syncfs", None)
        if syncfs is None:
            os.sync()
            return
        fd = os.open(folder, os.O_RDONLY)
        try:
            if syncfs(fd) != 0:
                code = ctypes.get_errno()
                raise OSError(code, os.strerror(code), folder)
        finally:
            os.close(fd)


class InstallLogWriter:
    @staticmethod
    def get_machine_hash() -> str:
        user = os.environ.get("USERNAME") or os.environ.get("USER") or "unknown_user"
        host = os.environ.get("COMPUTERNAME") or os.environ.get("HOSTNAME") or "unknown_host"
        raw = f"{user}@{host}".encode("utf-8")
        return hashlib.sha256(raw).hexdigest()[:12]

    @staticmethod
    def scan_full_dump_manifest(game_dir: str) -> Tuple[List[str], int]:
        """Membaca seluruh file di folder game PC (path relatif + ukuran byte)."""
        entries = []
        total_bytes = 0
        for root, dirs, files in os.walk(game_dir):
            dirs.sort(key=lambda d: d.lower())
            files.sort(key=lambda f: f.lower())
            for fname in files:
                full_path = os.path.join(root, fname)
                rel_path = os.path.relpath(full_path, game_dir).replace("\\", "/")
                try:
                    size = os.path.getsize(full_path)
                except OSError:
                    size = -1
                if size > 0:
                    total_bytes += size
                entries.append(f"{rel_path} | {size} bytes")
        return entries, total_bytes

    @classmethod
    def write_log(
        cls,
        target_dir: str,
        job: InstallJob,
        nro_copied: bool,
        music_copied: bool,
        copied_files_count: int,
        symbols_copied: bool = False,
        nro_official: bool = False,
        mods_version: Optional[str] = None,
    ) -> str:
        os.makedirs(target_dir, exist_ok=True)
        prof, validation = job.prof, job.validation
        log_path = os.path.join(target_dir, prof["install_log"])

        now_utc = datetime.now(timezone.utc).strftime("%Y-%m-%d %H:%M:%S UTC")
        manifest_lines, dump_total_bytes = cls.scan_full_dump_manifest(job.game_dir)
        dump_total_gb = round(dump_total_bytes / (1024 ** 3), 2)

        body_lines = [
            f"installer_version={AppConfig.APP_VERSION}",
            f"timestamp={now_utc}",
            f"game={AppConfig.GAMES[prof['game']]['title']}",
            f"port={prof['port_name']} {prof['port_version']}".rstrip(),
            f"build_profile={job.profile_name}",
            f"target_nro={prof['nro_name']}",
            f"platform_detected={validation.platform_label}",
            f"source_label={validation.source_label}",
            f"validation_status={validation.status}",
            f"support_eligible={'YES' if validation.support_eligible else 'NO'}",
            f"piracy_flagged={'YES' if validation.is_pirated else 'NO'}",
            f"piracy_findings={', '.join(validation.piracy_findings) or 'none'}",
            f"piracy_hints={', '.join(validation.piracy_hints) or 'none'}",
            f"mod_findings={', '.join(validation.mod_findings) or 'none'}",
            f"exe_size_bytes={validation.exe_size}",
            f"streams_verified={validation.stream_count}/{validation.stream_total}",
            f"audio_size_gb={validation.audio_size_gb}",
            f"total_dump_files={len(manifest_lines)}",
            f"total_dump_size_gb={dump_total_gb}",
            f"total_copied_files={copied_files_count}",
            f"nro_copied={nro_copied}",
            f"nro_official={nro_official}",
            f"mp3_copied={music_copied}",
            f"symbols_copied={symbols_copied}",
            f"carlnx_mods={mods_version or 'none'}",
            f"machine_id_hash={cls.get_machine_hash()}",
            "[DUMP_FILE_MANIFEST]",
            *manifest_lines,
        ]
        payload = "\n".join(body_lines).encode("utf-8")
        signature = hashlib.sha256(payload + AppConfig.LOG_SIGNING_SALT.encode("utf-8")).hexdigest()[:16]

        with open(log_path, "w", encoding="utf-8") as f:
            f.write("\n".join(body_lines + [f"log_signature={signature}"]) + "\n")
        return log_path


# ==============================================================================
# 5. ANTARMUKA GUI (CUSTOMTKINTER)
# ==============================================================================
class InstallerApp(ctk.CTk):
    WIDTH = 1000
    FULL_HEIGHT = 850  # dengan Advanced Options terbuka; layar yang lebih pendek memakai tampilan yang diperkecil

    BG, PANEL, FIELD, BORDER = "#0B0D14", "#11141D", "#161A25", "#262C3B"
    TEXT, MUTED, DIM = "#F4F6FB", "#98A1B5", "#697186"
    BUTTON, BUTTON_HOVER = "#1C2130", "#272E41"
    OK, WARN, ERROR = "#12A673", "#F5B72E", "#F0524F"
    BADGE_COLORS = {
        "badge_verified": ("#12A673", "#FFFFFF"),
        "badge_unsupported": ("#7A4A0A", "#FFD58A"),
        "badge_downgrade": ("#7A4A0A", "#FFD58A"),
        "badge_incomplete": ("#6E1F26", "#FFB4B4"),
        "badge_not_found": ("#6E1F26", "#FFB4B4"),
    }

    def __init__(self):
        super().__init__()
        ctk.set_appearance_mode("dark")
        self._shrink_for_small_screens()

        self.assets = AssetManager()
        self.mods_dir = self.assets.find_mods_package()
        self.current_lang = "EN"
        self.game = "SA"
        self.game_dirs = {game: "" for game in AppConfig.GAMES}
        self.validations = {game: ValidationResult(game=game) for game in AppConfig.GAMES}
        self.profile_names = {game: next(iter(AppConfig.get_available_profiles(game))) for game in AppConfig.GAMES}
        self.is_installing = False
        self.cancel_event = threading.Event()
        self._progress: Optional[Tuple[str, str, dict]] = None  # warna, kunci teks, isi: menggantikan status folder
        self._warned: Set[Tuple[str, str]] = set()
        self._open_panel: Optional[str] = None

        self.lang_var = ctk.StringVar(value="EN")
        self.install_nro_var = ctk.BooleanVar(value=True)
        self.install_mods_var = ctk.BooleanVar(value=False)
        self.copy_movies_var = ctk.BooleanVar(value=True)
        self.copy_mp3_var = ctk.BooleanVar(value=False)

        self.title(f"{AppConfig.APP_NAME} {AppConfig.APP_VERSION}")
        self.configure(fg_color=self.BG)
        self.minsize(860, 560)
        self.protocol("WM_DELETE_WINDOW", self._on_close_window)
        self._apply_window_icon()
        # CustomTkinter memasang ikonnya sendiri 200 ms setelah jendela dibuat (Windows)
        self.after(250, self._apply_window_icon)
        self.after(300, self._fill_sd_card)

        self._build_ui()
        self._render()
        self._fit_window()

    # --- JENDELA ---
    def _shrink_for_small_screens(self):
        scale = (self.winfo_screenheight() - 90) / (self.FULL_HEIGHT * self._get_window_scaling())
        if scale < 1:
            ctk.set_widget_scaling(max(scale, 0.7))
            ctk.set_window_scaling(max(scale, 0.7))

    def _apply_window_icon(self):
        try:
            icon = self.assets.find_asset("ganton.ico") if os.name == "nt" else None
            if icon:
                self.iconbitmap(icon)
            elif ImageTk is not None:
                with Image.open(self.assets.find_asset("ganton.png") or "") as img:
                    self._icon_images = [ImageTk.PhotoImage(img.resize((n, n)), master=self) for n in (256, 48, 32, 16)]
                self.iconphoto(True, *self._icon_images)
        except (OSError, tkinter.TclError):
            pass

    def _fit_window(self):
        """Tinggi jendela mengikuti isinya; lebar yang diatur user dipertahankan."""
        self.update_idletasks()
        if self.state() == "zoomed":
            return
        scale = self._get_window_scaling()
        width = round(self.winfo_width() / scale)
        self.geometry(f"{width if width > 400 else self.WIDTH}x{-(-self.winfo_reqheight() // scale):.0f}")

    def _t(self, key: str, **kwargs) -> str:
        return tr(self.current_lang, key, **kwargs)

    @staticmethod
    def _font(size: int, weight: str = "normal") -> ctk.CTkFont:
        return ctk.CTkFont(family="Segoe UI" if os.name == "nt" else None, size=size, weight=weight)

    @property
    def spec(self) -> dict:
        return AppConfig.GAMES[self.game]

    @property
    def prof(self) -> dict:
        return AppConfig.BUILD_PROFILES[self.profile_names[self.game]]

    @property
    def validation(self) -> ValidationResult:
        return self.validations[self.game]

    # --- MEMBUAT WIDGET ---
    def _build_ui(self):
        self.grid_columnconfigure(0, weight=1)
        self.grid_rowconfigure(3, weight=1)
        self._build_header().grid(row=0, column=0, padx=24, pady=(18, 14), sticky="ew")
        tkinter.Frame(self, height=1, bg=self.BORDER).grid(row=1, column=0, sticky="ew")
        self._build_cards().grid(row=2, column=0, padx=24, pady=(18, 0), sticky="ew")
        self._build_form().grid(row=3, column=0, padx=24, pady=(16, 0), sticky="nsew")
        self.install_btn = ctk.CTkButton(
            self, height=46, corner_radius=8, font=self._font(15, "bold"), text_color="#FFFFFF",
            text_color_disabled=self.DIM, compound="left", command=self._on_install_button,
        )
        self.install_btn.grid(row=4, column=0, padx=24, pady=(16, 20), sticky="ew")

    def _button(self, parent, icon: str = "", command: Optional[Callable] = None, **style) -> ctk.CTkButton:
        options = dict(
            height=36, corner_radius=7, fg_color=self.BUTTON, hover_color=self.BUTTON_HOVER, border_width=1,
            border_color=self.BORDER, text_color=self.TEXT, font=self._font(13), text="", command=command,
        )
        options.update(style)
        image = self.assets.load_image(icon, (17, 17)) if icon else None
        return ctk.CTkButton(parent, image=image, compound="left", **options)

    def _build_header(self) -> ctk.CTkFrame:
        header = ctk.CTkFrame(self, fg_color="transparent")
        header.grid_columnconfigure(0, weight=1)
        ctk.CTkLabel(
            header, text=AppConfig.APP_NAME, font=self._font(25, "bold"), text_color=self.TEXT, height=32
        ).grid(row=0, column=0, sticky="w")
        self.subtitle_label = ctk.CTkLabel(header, font=self._font(13), text_color=self.MUTED, height=20)
        self.subtitle_label.grid(row=1, column=0, sticky="w")
        self.support_label = ctk.CTkLabel(header, font=self._font(13), text_color=self.MUTED)
        self.support_label.grid(row=0, column=1, rowspan=2, padx=(0, 14))
        self.kofi_btn = self._button(
            header, "icon_cup.png", lambda: webbrowser.open(AppConfig.KOFI_URL), text="Ko-fi", width=92,
            fg_color="#FF5E2B", hover_color="#DB4A1C", border_width=0, font=self._font(13, "bold"),
        )
        self.kofi_btn.grid(row=0, column=2, rowspan=2, padx=(0, 10))
        self.tako_btn = self._button(
            header, "icon_gift.png", lambda: webbrowser.open(AppConfig.TAKO_URL), text="Tako", width=92,
            fg_color="#17A84B", hover_color="#128A3D", border_width=0, font=self._font(13, "bold"),
        )
        self.tako_btn.grid(row=0, column=3, rowspan=2)
        return header

    def _build_cards(self) -> ctk.CTkFrame:
        row = ctk.CTkFrame(self, fg_color="transparent")
        self.cards: Dict[str, Dict[str, ctk.CTkBaseClass]] = {}
        for column, (game, spec) in enumerate(AppConfig.GAMES.items()):
            row.grid_columnconfigure(column, weight=1, uniform="card")
            card = ctk.CTkFrame(row, corner_radius=12, border_width=2)
            card.grid(row=0, column=column, padx=(0, 9) if column == 0 else (9, 0), sticky="nsew")
            card.grid_columnconfigure(1, weight=1)
            card.grid_rowconfigure((0, 4), weight=1)

            emblem = ctk.CTkLabel(card, text="", image=self.assets.load_image(spec["emblem"], (112, 112)))
            emblem.grid(row=0, column=0, rowspan=5, padx=(18, 16), pady=18)
            title = ctk.CTkLabel(card, text=spec["title"], font=self._font(19, "bold"), height=26)
            title.grid(row=1, column=1, sticky="w")
            port = ctk.CTkLabel(card, font=self._font(13), height=20)
            port.grid(row=2, column=1, pady=(1, 7), sticky="w")
            badge = ctk.CTkLabel(card, font=self._font(12), corner_radius=11, height=23, padx=4)
            badge.grid(row=3, column=1, sticky="w")

            self.cards[game] = {"card": card, "emblem": emblem, "title": title, "port": port, "badge": badge}
            for widget in self.cards[game].values():
                widget.bind("<Button-1>", lambda _e, g=game: self.select_game(g))
                widget.configure(cursor="hand2")
        return row

    def _path_row(self, parent, row: int, icon: str, command: Callable, on_change: Callable):
        """Label, kolom path dengan ikon, dan tombol Browse."""
        label = ctk.CTkLabel(parent, font=self._font(13, "bold"), text_color=self.TEXT, height=20)
        label.grid(row=row, column=0, columnspan=2, padx=18, pady=(14, 5), sticky="w")
        box = ctk.CTkFrame(parent, corner_radius=7, fg_color=self.FIELD, border_width=1, border_color=self.BORDER)
        box.grid(row=row + 1, column=0, padx=(18, 10), sticky="ew")
        box.grid_columnconfigure(1, weight=1)
        ctk.CTkLabel(box, text="", image=self.assets.load_image(icon, (17, 17), 0.65), width=20).grid(
            row=0, column=0, padx=(12, 2), pady=4)
        entry = ctk.CTkEntry(
            box, height=30, border_width=0, fg_color=self.FIELD, text_color=self.TEXT,
            placeholder_text_color=self.DIM, font=self._font(13),
        )
        entry.grid(row=0, column=1, padx=(0, 8), pady=4, sticky="ew")
        entry.bind("<FocusOut>", lambda _e: on_change())
        entry.bind("<Return>", lambda _e: on_change())
        button = self._button(parent, icon, command, width=104, height=38)
        button.grid(row=row + 1, column=1, padx=(0, 18))
        return label, entry, button

    def _build_form(self) -> ctk.CTkFrame:
        form = ctk.CTkFrame(self, corner_radius=12, fg_color=self.PANEL, border_width=1, border_color=self.BORDER)
        form.grid_columnconfigure(0, weight=1)
        self.game_label, self.game_entry, self.browse_game_btn = self._path_row(
            form, 0, "icon_folder.png", self._browse_game_dir, self._on_game_entry_changed)
        self.sd_label, self.sd_entry, self.browse_sd_btn = self._path_row(
            form, 2, "icon_sd.png", self._browse_sdcard_dir, self._render)

        self.advanced_btn = self._button(form, command=lambda: self._toggle_panel("advanced"), anchor="w", height=38)
        self.advanced_btn.grid(row=4, column=0, columnspan=2, padx=18, pady=(14, 0), sticky="ew")
        self.advanced_panel = self._build_advanced(form)

        status_row = ctk.CTkFrame(form, fg_color="transparent")
        status_row.grid(row=6, column=0, columnspan=2, padx=18, pady=(10, 12), sticky="ew")
        status_row.grid_columnconfigure(1, weight=1)
        self.status_icon = ctk.CTkLabel(status_row, text="", width=20, height=20)
        self.status_icon.grid(row=0, column=0, padx=(0, 9))
        self.status_label = ctk.CTkLabel(status_row, font=self._font(13), anchor="w", justify="left", wraplength=640)
        self.status_label.grid(row=0, column=1, sticky="ew")
        self.downgrade_btn = self._button(
            status_row, command=lambda: webbrowser.open(AppConfig.DOWNGRADE_TOOLS_URL), height=30, width=170)
        self.downgrade_btn.grid(row=0, column=2, padx=(10, 0))
        self.log_btn = self._button(
            status_row, command=lambda: self._toggle_panel("log"), height=30, width=104, fg_color="transparent",
            border_width=0, text_color=self.MUTED)
        self.log_btn.grid(row=0, column=3, padx=(6, 0))

        self.progress_bar = ctk.CTkProgressBar(form, height=7, corner_radius=4, fg_color=self.FIELD)
        self.progress_bar.grid(row=7, column=0, columnspan=2, padx=18, pady=(0, 14), sticky="ew")
        self.progress_bar.set(0)
        self.progress_bar.grid_remove()

        form.grid_rowconfigure(8, weight=1)
        self.log_box = ctk.CTkTextbox(
            form, height=190, corner_radius=7, fg_color=self.BG, border_width=1, border_color=self.BORDER,
            text_color=self.MUTED, font=ctk.CTkFont(family="Consolas" if os.name == "nt" else "monospace", size=12),
            state="disabled")
        self.log_box.grid(row=8, column=0, columnspan=2, padx=18, pady=(0, 16), sticky="nsew")
        self.log_box.grid_remove()
        return form

    def _build_advanced(self, form) -> ctk.CTkFrame:
        panel = ctk.CTkFrame(form, corner_radius=7, fg_color=self.FIELD, border_width=1, border_color=self.BORDER)
        panel.grid(row=5, column=0, columnspan=2, padx=18, pady=(6, 0), sticky="ew")
        panel.grid_columnconfigure(0, weight=1)

        tools = ctk.CTkFrame(panel, fg_color="transparent")
        tools.grid(row=0, column=0, padx=14, pady=(12, 4), sticky="ew")
        tools.grid_columnconfigure(2, weight=1)
        self.auto_detect_btn = self._button(tools, "icon_folder.png", self._auto_detect_game, height=32, width=160)
        self.auto_detect_btn.grid(row=0, column=0, padx=(0, 8))
        self.discord_btn = self._button(
            tools, "discord.png", lambda: webbrowser.open(AppConfig.DISCORD_INVITE_URL), text="Discord", height=32,
            width=104, fg_color="#5865F2", hover_color="#4752C4", border_width=0)
        self.discord_btn.grid(row=0, column=1)
        self.language_label = ctk.CTkLabel(tools, font=self._font(13), text_color=self.MUTED)
        self.language_label.grid(row=0, column=3, padx=(0, 8))
        self.lang_switch = ctk.CTkSegmentedButton(
            tools, values=list(I18N), variable=self.lang_var, command=self._on_language_changed, height=30,
            fg_color=self.PANEL, selected_color="#3A4257", selected_hover_color="#464F68", unselected_color=self.PANEL,
            unselected_hover_color=self.BUTTON_HOVER, text_color=self.TEXT, font=self._font(12, "bold"))
        self.lang_switch.grid(row=0, column=4)

        def checkbox(row: int, variable) -> ctk.CTkCheckBox:
            box = ctk.CTkCheckBox(
                panel, variable=variable, font=self._font(13), text_color=self.TEXT, text_color_disabled=self.DIM,
                checkbox_width=19, checkbox_height=19, corner_radius=5, border_width=2, border_color="#4A5368")
            box.grid(row=row, column=0, padx=16, pady=5, sticky="w")
            return box

        self.nro_checkbox = checkbox(1, self.install_nro_var)
        self.movies_checkbox = checkbox(2, self.copy_movies_var)
        self.mods_checkbox = checkbox(3, self.install_mods_var)

        self.music_row = ctk.CTkFrame(panel, fg_color="transparent")
        self.music_row.grid(row=4, column=0, sticky="ew")
        self.music_row.grid_columnconfigure(1, weight=1)
        self.mp3_checkbox = ctk.CTkCheckBox(
            self.music_row, variable=self.copy_mp3_var, font=self._font(13), text_color=self.TEXT, checkbox_width=19,
            checkbox_height=19, corner_radius=5, border_width=2, border_color="#4A5368")
        self.mp3_checkbox.grid(row=0, column=0, padx=(16, 12), pady=5)
        self.mp3_entry = ctk.CTkEntry(
            self.music_row, height=30, fg_color=self.PANEL, border_width=1, border_color=self.BORDER,
            text_color=self.TEXT, placeholder_text_color=self.DIM, font=self._font(12))
        self.mp3_entry.grid(row=0, column=1, sticky="ew")
        self.browse_mp3_btn = self._button(self.music_row, command=self._browse_mp3_dir, height=30, width=84)
        self.browse_mp3_btn.grid(row=0, column=2, padx=(8, 14))

        self.profile_menu: Optional[ctk.CTkOptionMenu] = None
        if AppConfig.DEV_PROFILE_ENABLED:
            self.profile_menu = ctk.CTkOptionMenu(
                panel, values=[""], command=self._on_profile_changed, fg_color=self.PANEL, button_color="#3A4257")
            self.profile_menu.grid(row=5, column=0, padx=16, pady=5, sticky="w")

        self.target_label = ctk.CTkLabel(panel, font=self._font(12), text_color=self.MUTED, anchor="w")
        self.target_label.grid(row=6, column=0, padx=16, pady=(3, 10), sticky="ew")
        panel.grid_remove()
        return panel

    # --- MENAMPILKAN KEADAAN SEKARANG ---
    def _render(self):
        """Semua teks & warna sesuai bahasa, game, hasil pemeriksaan, dan SD Card."""
        spec, prof = self.spec, self.prof
        names = {"game": spec["title"], "port": prof["port_name"]}

        self.subtitle_label.configure(text=self._t("subtitle"))
        self.support_label.configure(text=self._t("lbl_support"))
        self.game_label.configure(text=self._t("lbl_game_folder"))
        self.game_entry.configure(placeholder_text=self._t("ph_game_dir", **names))
        self.sd_label.configure(text=self._t("lbl_sd"))
        self.sd_entry.configure(placeholder_text=self._t("ph_sd_dir"))
        for button in (self.browse_game_btn, self.browse_sd_btn, self.browse_mp3_btn):
            button.configure(text=self._t("btn_browse"))
        self.auto_detect_btn.configure(text=self._t("btn_auto_detect"))
        self.language_label.configure(text=self._t("lbl_language"))
        self.downgrade_btn.configure(text=self._t("btn_downgrade"))
        self.advanced_btn.configure(
            text=("▼" if self._open_panel == "advanced" else "▶") + "   " + self._t("btn_advanced"))
        self.log_btn.configure(
            text=self._t("btn_hide_log") + "  ▲" if self._open_panel == "log" else self._t("btn_show_log") + "  ▼")

        for game, card in self.cards.items():
            self._render_card(game, card)
        self._render_options()
        self._render_status()

    def _render_card(self, game: str, card: Dict[str, ctk.CTkBaseClass]):
        spec = AppConfig.GAMES[game]
        prof = AppConfig.BUILD_PROFILES[self.profile_names[game]]
        active = game == self.game
        badge_key = self.validations[game].badge_key if active else "badge_port"
        badge_bg, badge_fg = self.BADGE_COLORS.get(badge_key, (self.BUTTON, self.MUTED if active else self.DIM))
        card["card"].configure(
            fg_color=spec["card_bg"] if active else self.PANEL, border_color=spec["accent"] if active else self.BORDER)
        card["emblem"].configure(image=self.assets.load_image(spec["emblem"], (112, 112), 1.0 if active else 0.42))
        card["title"].configure(text_color=self.TEXT if active else self.DIM)
        card["port"].configure(
            text=f"{prof['port_name']} {prof['port_version']}", text_color=spec["accent_text"] if active else self.DIM)
        card["badge"].configure(
            text=("✓ " if badge_key == "badge_verified" else "") + self._t(badge_key), fg_color=badge_bg,
            text_color=badge_fg)

    def _render_options(self):
        spec, prof = self.spec, self.prof
        accent = {"fg_color": spec["accent"], "hover_color": spec["accent_hover"]}
        for box in (self.nro_checkbox, self.movies_checkbox, self.mods_checkbox, self.mp3_checkbox):
            box.configure(**accent)

        self.nro_checkbox.configure(text=self._t("chk_copy_nro", nro=prof["nro_name"]))
        self.movies_checkbox.configure(text=self._t("chk_movies"))
        mods_ok = bool(self.mods_dir)
        if not mods_ok:
            self.install_mods_var.set(False)
        self.mods_checkbox.configure(
            text=self._t("chk_mods_available" if mods_ok else "chk_mods_unavailable"),
            state="normal" if mods_ok else "disabled")
        self.mp3_checkbox.configure(text=self._t("chk_copy_mp3"))
        self.mp3_entry.configure(placeholder_text=self._t("ph_mp3_dir"))

        # Mod dan User Tracks hanya ada di CarlNX
        for widget, shown in (
            (self.movies_checkbox, spec["optional_movies"]),
            (self.mods_checkbox, prof["port_name"] == "CarlNX"),
            (self.music_row, self.game == "SA"),
        ):
            widget.grid() if shown else widget.grid_remove()

        if self.profile_menu is not None:
            self.profile_menu.configure(values=list(AppConfig.get_available_profiles(self.game)))
            self.profile_menu.set(self.profile_names[self.game])

        sd_root = self._get_path(self.sd_entry)
        self.target_label.configure(
            text=self._t("lbl_output_target", path=self.resolve_target_dir(sd_root, prof["folder_name"]))
            if os.path.isdir(sd_root) else self._t("lbl_default_target", folder=prof["folder_name"]))

    def _status(self) -> Tuple[str, str]:
        """Warna dan teks baris status."""
        names = {"game": self.spec["title"], "port": self.prof["port_name"]}
        if self._progress is not None:
            color, key, values = self._progress
            return color, self._t(key, **{**names, **values})
        v = self.validation
        if v.valid:
            if not os.path.isdir(self._get_path(self.sd_entry)):
                return (self.OK if v.support_eligible else self.WARN), self._t("st_need_sd", **names)
            if v.is_pirated:
                return self.WARN, self._t("st_ready_pirated", **names)
            if v.mod_findings:
                return self.WARN, self._t("st_ready_mods", **names)
            return self.OK, self._t("st_ready", **names)
        if not self.game_dirs[self.game]:
            return self.DIM, self._t("st_waiting", **names)
        return (self.WARN if v.needs_downgrade or v.status in ("WRONG_GAME", "DISC_NOT_INSTALLED") else self.ERROR), v.message

    def _render_status(self):
        color, text = self._status()
        icon = {self.OK: "ok", self.WARN: "warn", self.ERROR: "error"}.get(color, "idle")
        self.status_icon.configure(image=self.assets.load_image(f"status_{icon}.png", (20, 20)))
        self.status_label.configure(text=text, text_color=self.TEXT if color in (self.WARN, self.ERROR) else self.MUTED)
        if self.validation.needs_downgrade and self._progress is None:
            self.downgrade_btn.grid()
        else:
            self.downgrade_btn.grid_remove()
        self.progress_bar.configure(progress_color=self.spec["accent"])
        if self._progress is not None:
            self.progress_bar.grid()
        else:
            self.progress_bar.grid_remove()

        busy = self.is_installing
        if busy:
            cancelling = self.cancel_event.is_set()
            syncing = self._progress is not None and self._progress[1] == "prog_sync"  # tidak bisa dibatalkan
            self.install_btn.configure(
                text=self._t("btn_cancelling" if cancelling else "btn_cancel"), image=None, fg_color="#3A2029",
                hover_color="#53303B", state="disabled" if cancelling or syncing else "normal")
        else:
            ready = self.validation.valid
            self.install_btn.configure(
                text=self._t("btn_install", port=self.prof["port_name"].upper()),
                image=self.assets.load_image("icon_download.png", (18, 18), 1.0 if ready else 0.42),
                fg_color=self.spec["accent"] if ready else self.BUTTON, hover_color=self.spec["accent_hover"],
                state="normal" if ready else "disabled")
        for widget in (
            self.game_entry, self.sd_entry, self.mp3_entry, self.browse_game_btn, self.browse_sd_btn,
            self.browse_mp3_btn, self.auto_detect_btn,
        ):
            widget.configure(state="disabled" if busy else "normal")

    def _toggle_panel(self, name: str):
        # Hanya satu yang terbuka, supaya jendela tetap muat di layar laptop
        self._open_panel = None if self._open_panel == name else name
        for key, widget in (("advanced", self.advanced_panel), ("log", self.log_box)):
            widget.grid() if self._open_panel == key else widget.grid_remove()
        self._render()
        self._fit_window()

    def _append_log(self, message: str):
        ts = datetime.now().strftime("%H:%M:%S")

        def _insert():
            self.log_box.configure(state="normal")
            self.log_box.insert("end", f"[{ts}] {message}\n")
            self.log_box.see("end")
            self.log_box.configure(state="disabled")

        self.after(0, _insert)

    def _set_progress(self, pct: float, color: str, key: str, **values):
        """Dipanggil dari thread instalasi."""
        def _apply():
            self._progress = (color, key, values)
            self.progress_bar.set(max(0.0, min(1.0, pct)))
            self._render_status()
            self._fit_window()

        self.after(0, _apply)

    def _set_copy_progress(self, pct: float, text: str):
        self.progress_bar.set(max(0.0, min(1.0, pct)))
        self.status_label.configure(text=text)

    # --- PILIHAN USER ---
    @staticmethod
    def _get_path(entry: ctk.CTkEntry) -> str:
        return entry.get().strip().strip('"')

    @staticmethod
    def _set_path(entry: ctk.CTkEntry, path: str):
        entry.delete(0, "end")
        if path:
            entry.insert(0, path)

    def select_game(self, game: str):
        if self.is_installing or game == self.game:
            return
        self._on_game_entry_changed()
        self.game = game
        self._progress = None
        self._set_path(self.game_entry, self.game_dirs[game])
        self._render()
        self.focus_set()
        self._fit_window()

    def _on_language_changed(self, selected_lang: str):
        self.current_lang = selected_lang
        self.lang_var.set(selected_lang)
        for game, path in self.game_dirs.items():
            if path and not self.is_installing:
                self.validations[game] = GameValidator.validate(path, selected_lang, game)
        self._render()
        self._fit_window()

    def _on_profile_changed(self, profile_name: str):
        self.profile_names[self.game] = profile_name
        self._append_log(self._t("log_profile_changed", profile=profile_name))
        self._render()

    def _on_game_entry_changed(self):
        # Juga dipanggil setiap kali kolom ditinggalkan: hanya path baru yang diperiksa
        path = self._get_path(self.game_entry)
        if not self.is_installing and path != self.game_dirs[self.game]:
            self.set_game_folder(path)

    def set_game_folder(self, path: str) -> ValidationResult:
        self.game_dirs[self.game] = path
        self._set_path(self.game_entry, path)
        self._progress = None
        v = self.validations[self.game] = GameValidator.validate(path, self.current_lang, self.game)
        self._render()
        self._fit_window()

        if v.status not in ("UNCHECKED", "INVALID_STRUCTURE", "WRONG_GAME", "DISC_NOT_INSTALLED", "MISSING_EXE"):
            self._append_log(self._t(
                "log_checked", game=self.spec["title"], status=v.status, platform=v.platform_label,
                exe=self.spec["exe_name"], exe_size=v.exe_size, stream_count=v.stream_count, stream_total=v.stream_total,
                audio_gb=v.audio_size_gb, mod_count=len(v.mod_findings)))
        if v.message:
            self._append_log(v.message)
        if v.piracy_hints:
            self._append_log(self._t("log_piracy_hint", findings="; ".join(v.piracy_hints[:3])))
        if v.is_pirated:
            self._append_log(self._t("log_piracy_warn", findings="; ".join(v.piracy_findings[:3])))
        if v.valid:
            self._fill_sd_card()
        self._warn_about_copy(path, v)
        return v

    def _warn_about_copy(self, path: str, v: ValidationResult):
        """Dialog peringatan bawaan sistem (segitiga kuning), sekali untuk tiap folder."""
        if not (v.incomplete_reason or v.is_pirated):
            return
        key = (self.game, os.path.normcase(os.path.normpath(path)))
        if key in self._warned:
            return
        self._warned.add(key)
        kind = "incomplete" if v.incomplete_reason else "piracy"
        title = self._t(f"dlg_{kind}_title")
        message = self._t(f"dlg_{kind}_msg", game=self.spec["title"], reason=v.incomplete_reason,
                          findings="; ".join(v.piracy_findings[:3]))
        if self._ask_warning(title, message):
            webbrowser.open(AppConfig.STORE_URL)

    def _ask_warning(self, title: str, message: str) -> bool:
        """Pertanyaan Ya/Tidak dengan segitiga kuning. Jika gagal dibuka: peringatan biasa, lalu tetap lanjut."""
        try:
            return bool(messagebox.askyesno(title, message, icon="warning", default="no", parent=self))
        except tkinter.TclError:
            self._append_log(message.replace("\n\n", " ").replace("\n", " "))
        try:
            messagebox.showwarning(title, message)
        except tkinter.TclError:
            pass  # isi peringatannya sudah ada di log dan baris status
        return False

    def _tk_directory(self, title: str, start: str = "") -> str:
        folder = filedialog.askdirectory(title=title, parent=self, initialdir=start or None)
        return os.path.normpath(folder) if folder else ""

    def _ask_directory(self, title: str, start: str = "") -> str:
        """Dialog folder. Di Linux dialog milik desktop (kdialog/zenity) jika ada: dialog Tk tidak menampilkan SD Card."""
        program = None
        if sys.platform.startswith("linux"):
            names = ["zenity", "kdialog"]
            if "KDE" in os.environ.get("XDG_CURRENT_DESKTOP", "").upper():
                names.reverse()
            program = next(filter(None, map(shutil.which, names)), None)
        if not program:
            return self._tk_directory(title, start)

        if os.path.basename(program) == "kdialog":
            command = [program, "--title", title, "--getexistingdirectory", start or os.path.expanduser("~")]
        else:
            command = [program, "--file-selection", "--directory", f"--title={title}"]
            if start:
                command.append(f"--filename={os.path.join(start, '')}")
        dialog = subprocess.Popen(command, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
        self.tk.call("tk", "busy", "hold", self._w)  # tombol lain tidak bisa diklik selama dialog terbuka
        try:
            while dialog.poll() is None:
                self.update()
                self.winfo_exists()  # TclError jika jendela sudah ditutup; update() sendiri tidak
                time.sleep(0.03)
            self.tk.call("tk", "busy", "forget", self._w)
        except tkinter.TclError:  # jendela installer ditutup
            dialog.terminate()
            return ""
        folder = os.fsdecode(dialog.communicate()[0]).rstrip("\n")
        if dialog.returncode not in (0, 1):  # 1 = dibatalkan
            return self._tk_directory(title, start)
        return folder if dialog.returncode == 0 else ""

    def _browse_game_dir(self):
        folder = self._ask_directory(self._t("dlg_browse_game", game=self.spec["title"]))
        if folder:
            self.set_game_folder(folder)

    def _browse_sdcard_dir(self):
        folder = self._ask_directory(self._t("dlg_browse_sd"), SDCard.browse_start())
        if folder:
            self.set_sd_card(folder)

    def set_sd_card(self, folder: str):
        self._set_path(self.sd_entry, folder)
        self._progress = None
        self._render()
        self._fit_window()
        self._append_log(self._t("log_target_set", folder=folder))

    def _fill_sd_card(self):
        """Mengisi kolom SD Card jika masih kosong dan tepat satu kartu Switch terpasang."""
        if self.is_installing or self._get_path(self.sd_entry):
            return
        cards = SDCard.find()
        if len(cards) == 1:
            self._append_log(self._t("log_sd_found", folder=cards[0]))
            self.set_sd_card(cards[0])

    def _browse_mp3_dir(self):
        folder = self._ask_directory(self._t("dlg_browse_mp3"))
        if folder:
            self._set_path(self.mp3_entry, folder)
            self.copy_mp3_var.set(True)

    def _auto_detect_game(self):
        path, source = GameValidator.auto_detect_install(self.game)
        if path:
            self._append_log(self._t("log_autodetect_found", game=self.spec["title"], source=source, path=path))
            self.set_game_folder(os.path.normpath(path))
        else:
            message = self._t("log_autodetect_miss", game=self.spec["title"])
            self._append_log(message)
            messagebox.showinfo(AppConfig.APP_NAME, message, parent=self)

    def _on_close_window(self):
        if self.is_installing:
            if not messagebox.askyesno(self._t("dlg_installing_title"), self._t("dlg_installing_msg"), parent=self):
                return
            self.cancel_event.set()
        self.destroy()

    # --- INSTALASI ---
    @staticmethod
    def resolve_target_dir(sd_root: str, folder_name: str) -> str:
        """Root SD Card, folder switch, atau folder sebuah port: hasilnya selalu .../switch/<folder_name>."""
        norm = os.path.normpath(sd_root)
        base = os.path.basename(norm).lower()
        if base == folder_name.lower():
            return norm
        if base in AppConfig.PORT_FOLDERS:
            return os.path.join(os.path.dirname(norm), folder_name)
        if base == "switch":
            return os.path.join(norm, folder_name)
        return os.path.join(norm, "switch", folder_name)

    @staticmethod
    def folders_overlap(first: str, second: str) -> bool:
        a, b = (os.path.normcase(os.path.realpath(p)) for p in (first, second))
        try:
            return os.path.commonpath([a, b]) in (a, b)
        except ValueError:  # drive berbeda
            return False

    def _on_install_button(self):
        if self.is_installing:
            self.cancel_event.set()
            self._append_log(self._t("log_cancel_req"))
            self._render_status()
            return
        self._on_game_entry_changed()
        if not self.validation.valid:
            return

        sd_root = self._get_path(self.sd_entry)
        if not os.path.isdir(sd_root):
            messagebox.showwarning(self._t("dlg_no_target_title"), self._t("dlg_no_target_msg"), parent=self)
            return
        game_dir = self.game_dirs[self.game]
        target_dir = self.resolve_target_dir(sd_root, self.prof["folder_name"])
        if self.folders_overlap(game_dir, target_dir):
            messagebox.showwarning(
                self._t("dlg_same_folder_title"),
                self._t("dlg_same_folder_msg", game_dir=game_dir, target_dir=target_dir), parent=self)
            return

        music_dir = self._get_path(self.mp3_entry) if self.game == "SA" and self.copy_mp3_var.get() else ""
        if self.game == "SA" and self.copy_mp3_var.get() and not os.path.isdir(music_dir):
            messagebox.showwarning(self._t("dlg_bad_mp3_title"), self._t("dlg_bad_mp3_msg"), parent=self)
            return
        install_mods = self.prof["port_name"] == "CarlNX" and self.install_mods_var.get()
        if install_mods and not messagebox.askyesno(
            self._t("dlg_mods_title"), self._t("dlg_mods_confirm"), icon="warning", default="no", parent=self
        ):
            return

        job = InstallJob(
            sd_root=sd_root, game_dir=game_dir, profile_name=self.profile_names[self.game], prof=self.prof,
            validation=self.validation, install_nro=self.install_nro_var.get(),
            copy_movies=self.spec["optional_movies"] and self.copy_movies_var.get(), music_dir=music_dir,
            install_mods=install_mods)
        self.is_installing = True
        self.cancel_event.clear()
        self._set_progress(0.0, self.DIM, "prog_preparing")
        threading.Thread(target=self._run_install_process, args=(job,), daemon=True).start()

    def _copy_file_chunked(self, src_path: str, dst_path: str, progress: Callable[[int], None]) -> bool:
        """False jika dibatalkan; file yang baru setengah jadi dihapus."""
        os.makedirs(os.path.dirname(dst_path), exist_ok=True)
        copied = 0
        with open(src_path, "rb") as fsrc, open(dst_path, "wb") as fdst:
            while not self.cancel_event.is_set():
                buf = fsrc.read(AppConfig.COPY_CHUNK_BYTES)
                if not buf:
                    break
                fdst.write(buf)
                copied += len(buf)
                progress(copied)

        if self.cancel_event.is_set():
            try:
                os.remove(dst_path)
            except OSError:
                pass
            return False
        # Aman untuk SD Card FAT32/exFAT (abaikan jika OS menolak ubah metadata)
        try:
            shutil.copystat(src_path, dst_path)
        except OSError:
            pass
        return True

    @staticmethod
    def list_game_files(job: InstallJob, target_dir: str) -> List[Tuple[str, str]]:
        spec = AppConfig.GAMES[job.prof["game"]]
        folder = GameFolder(job.game_dir)
        files = [
            (folder.find(name), os.path.join(target_dir, name)) for name in spec["root_files"] if folder.size(name) >= 0
        ]
        for name in spec["folders"] + (("movies",) if job.copy_movies else ()):
            source = folder.find(name) or ""
            for root, _dirs, names in os.walk(source):
                rel_root = os.path.relpath(root, source)
                for file_name in names:
                    rel = os.path.normpath(os.path.join(name, rel_root, file_name))
                    if rel.replace("\\", "/").lower() not in spec["skip_files"]:
                        files.append((os.path.join(root, file_name), os.path.join(target_dir, rel)))
        return files

    def _copy_files(self, files: List[Tuple[str, str]], total_bytes: int, start_time: float) -> bool:
        done = 0
        last_update = 0.0

        for idx, (src, dst) in enumerate(files, 1):
            def progress(copied: int):
                nonlocal last_update
                now = time.monotonic()
                if now - last_update < 0.08:
                    return
                last_update = now
                total = done + copied
                pct = total / max(total_bytes, 1)
                speed = total / (1024 ** 2) / max(now - start_time, 0.01)
                self.after(0, self._set_copy_progress, pct, (
                    f"{pct * 100:.0f}%   {total / 1024 ** 3:.2f} / {total_bytes / 1024 ** 3:.2f} GB   "
                    f"{speed:.1f} MB/s   {idx:,} / {len(files):,}   {os.path.basename(src)}"))

            if self.cancel_event.is_set() or not self._copy_file_chunked(src, dst, progress):
                return False
            done += os.path.getsize(dst)
        return True

    def _run_install_process(self, job: InstallJob):
        prof, v = job.prof, job.validation
        names = {"port": prof["port_name"], "version": prof["port_version"]}
        nro_name, symbols_name = prof["nro_name"], prof.get("symbols_name")

        def stop(key: str, title_key: str, message: str):
            self._append_log(self._t("log_aborted", reason=message.replace("\n", " ")))
            self._set_progress(0.0, self.ERROR, key)
            self.after(0, lambda: messagebox.showerror(self._t(title_key), message, parent=self))

        try:
            target_dir = self.resolve_target_dir(job.sd_root, prof["folder_name"])
            os.makedirs(target_dir, exist_ok=True)
            self._append_log(self._t("log_install_start", target_dir=target_dir, **names))
            files = self.list_game_files(job, target_dir)

            # .nro (jika ada di sebelah installer) dan symbols-nya
            nro_copied = nro_official = symbols_copied = False
            # Pasangan yang akan ada di SD Card setelah instalasi (dari installer, atau yang sudah ada di sana)
            final_nro = os.path.join(target_dir, nro_name)
            final_symbols = os.path.join(target_dir, symbols_name) if symbols_name else None
            source_nro = self.assets.find_nro_source(nro_name, prof["folder_name"]) if job.install_nro else None
            if source_nro:
                files.append((source_nro, final_nro))
                final_nro = source_nro
                nro_copied = True
                official = prof.get("release_sha256", {}).get(nro_name)
                if official:
                    nro_official = sha256_file(source_nro) == official
                    self._append_log(self._t("log_nro_release" if nro_official else "log_nro_other", nro=nro_name, **names))
                # Symbols harus dari build yang sama, jadi hanya diambil dari folder .nro itu sendiri
                if symbols_name and final_symbols:
                    source_symbols = os.path.join(os.path.dirname(source_nro), symbols_name)
                    if os.path.isfile(source_symbols):
                        files.append((source_symbols, final_symbols))
                        final_symbols = source_symbols
                        symbols_copied = True
                    else:
                        self._append_log(self._t("log_symbols_missing", name=symbols_name, nro=nro_name))
            elif job.install_nro:
                self._append_log(self._t("log_nro_missing", nro=nro_name))

            # CarlNX-Mods (opsional): dicek seluruhnya sebelum ada satu file pun yang disalin
            mods: Optional[ModPackage] = None
            if job.install_mods and self.mods_dir:
                try:
                    mods = ModPackage(self.mods_dir)
                    mods.verify_game(final_nro, final_symbols)
                    mod_copies, mod_kept = mods.plan_copy(target_dir)
                except ModPackageError as exc:
                    stop("prog_cancelled", "dlg_mods_title", self._t(exc.i18n_key, **exc.kwargs))
                    return
                files.extend(mod_copies)
                self._append_log(self._t("log_mods_active", version=mods.version, count=len(mod_copies)))
                for kept_name in mod_kept:
                    self._append_log(self._t("log_mods_kept", name=kept_name))
            elif nro_copied and prof["port_name"] == "CarlNX" and ModPackage.has_installed_plugins(target_dir):
                self._append_log(self._t("log_mods_old"))

            # Musik sendiri (opsional): <target_dir>/user/User Tracks
            music_copied = False
            if job.music_dir:
                for name in sorted(os.listdir(job.music_dir)):
                    path = os.path.join(job.music_dir, name)
                    if name.lower().endswith((".mp3", ".ogg", ".wav")) and os.path.isfile(path):
                        files.append((path, os.path.join(target_dir, "user", "User Tracks", name)))
                        music_copied = True

            total_bytes = sum(os.path.getsize(src) for src, _dst in files)
            # File yang ditimpa tidak butuh ruang tambahan
            replaced = sum(os.path.getsize(dst) for _src, dst in files if os.path.isfile(dst))
            need = total_bytes - replaced + AppConfig.DISK_SAFETY_MARGIN_BYTES
            free = shutil.disk_usage(target_dir).free
            if free < need:
                stop("prog_disk_full", "dlg_disk_full_title",
                     self._t("dlg_disk_full_msg", need_gb=need / 1024 ** 3, avail_gb=free / 1024 ** 3))
                return
            self._append_log(self._t(
                "log_copy_summary", total_files=len(files), total_gb=total_bytes / 1024 ** 3,
                folders=", ".join(AppConfig.GAMES[prof["game"]]["folders"] + (("movies",) if job.copy_movies else ()))))

            start_time = time.monotonic()
            if not self._copy_files(files, total_bytes, start_time):
                self._sync_card(target_dir)
                self._append_log(self._t("log_cancelled_user"))
                self._set_progress(0.0, self.DIM, "prog_cancelled")
                return
            if mods is not None:
                mods.make_user_folders(target_dir)
            if prof["port_name"] == "CarlNX":
                self._patch_loading_screen(target_dir)

            # Log instalasi: daftar isi folder PC + signature
            self._set_progress(0.99, self.DIM, "prog_manifest")
            self._append_log(self._t("log_scan_manifest"))
            log_path = InstallLogWriter.write_log(
                target_dir, job, nro_copied=nro_copied, music_copied=music_copied, copied_files_count=len(files),
                symbols_copied=symbols_copied, nro_official=nro_official, mods_version=mods.version if mods else None)
            self._sync_card(target_dir)
            elapsed = time.monotonic() - start_time
            self._append_log(self._t("log_saved", log_path=log_path, elapsed=elapsed))
            self._set_progress(
                1.0, self.OK if v.support_eligible else self.WARN,
                "prog_done" if v.support_eligible else "prog_done_void", port=prof["port_name"])

            if v.support_eligible:
                notes = [self._t(prof.get("support_hint_key", "support_hint_standard"),
                                 game_log=prof["game_log"], install_log=prof["install_log"])]
            else:
                notes = [self._t("support_void_note", reason=self._t("void_pirated" if v.is_pirated else "void_mods"))]
            if not nro_copied and not os.path.isfile(os.path.join(target_dir, nro_name)):
                notes.insert(0, self._t("dlg_done_no_nro", nro=nro_name, port=prof["port_name"]))
            if mods is not None:
                notes.append(self._t("mods_done_hint"))
            message = self._t(
                "dlg_done_msg", port=prof["port_name"], total_files=len(files), elapsed=elapsed, target_dir=target_dir,
                log_name=prof["install_log"], support_msg="\n".join(notes))
            show = messagebox.showinfo if v.support_eligible else messagebox.showwarning
            self.after(0, lambda: show(self._t("dlg_done_title"), message, parent=self))
        except Exception as exc:
            err = str(exc) or type(exc).__name__
            self._append_log(self._t("log_error", err=err))
            self._set_progress(0.0, self.ERROR, "prog_failed", err=err)
            self.after(0, lambda: messagebox.showerror(
                self._t("dlg_fail_title"), self._t("dlg_fail_msg", err=err), parent=self))
        finally:
            self.is_installing = False
            self.after(0, self._render_status)

    def _sync_card(self, target_dir: str):
        """Linux: menunggu sisa data tertulis ke kartu, dengan hitungan detik supaya terlihat masih berjalan."""
        if not SDCard.SYNC_NEEDED:
            return
        errors: List[OSError] = []

        def run():
            try:
                SDCard.sync(target_dir)
            except OSError as exc:
                errors.append(exc)

        self._append_log(self._t("log_sync"))
        start = time.monotonic()
        worker = threading.Thread(target=run, daemon=True)
        worker.start()
        while worker.is_alive():
            self._set_progress(0.99, self.WARN, "prog_sync", seconds=time.monotonic() - start)
            worker.join(1.0)
        if errors:
            raise errors[0]
        self._append_log(self._t("log_synced", seconds=time.monotonic() - start))

    def _patch_loading_screen(self, target_dir: str):
        """Keterangan CarlNX & QR komunitas di salinan models/txd/loadscs.txd pada SD Card."""
        loadscs = GameFolder(target_dir).find("models/txd/loadscs.txd")
        eax_img, nv_img = self.assets.find_splash_assets()
        if patch_loadscs_txd is None or not loadscs or not (eax_img or nv_img):
            return
        try:
            ok, _patched, reason = patch_loadscs_txd(loadscs, eax_img, nv_img)
        except Exception as exc:
            ok, reason = False, str(exc)
        self._append_log(self._t("log_splash_ok") if ok else self._t("log_splash_skip", reason=reason))


# ==============================================================================
# 6. TES BAWAAN: --self-test <laporan.json>
# ==============================================================================
def _put(root: str, path: str, data: bytes = b"x", size: int = 0) -> str:
    """Membuat file kecil, atau file kosong sebesar size."""
    full = os.path.join(root, *path.split("/"))
    os.makedirs(os.path.dirname(full), exist_ok=True)
    with open(full, "wb") as f:
        f.write(data)
        if size:
            f.truncate(size)
    return full


def _tree(root: str) -> Dict[str, str]:
    return {
        os.path.relpath(os.path.join(cur, n), root).replace("\\", "/"): sha256_file(os.path.join(cur, n))
        for cur, _dirs, names in os.walk(root)
        for n in names
    }


class _SilentBox:
    """Pengganti messagebox: mencatat dialog, tidak menampilkannya."""

    def __init__(self, answer: bool = False):
        self.calls: List[Tuple[str, str, dict]] = []
        self.answer = answer

    def __getattr__(self, kind: str):
        def show(title: str, message: str = "", **options):
            self.calls.append((kind, title, options))
            return self.answer if kind == "askyesno" else None

        return show

    def count(self, kind: str) -> int:
        return sum(1 for call in self.calls if call[0] == kind)


def _make_sa_copy(root: str, exe_size: int = 14383616) -> None:
    """Salinan San Andreas tiruan yang lolos pemeriksaan: nama & ukuran benar, tanpa isi."""
    for path in AppConfig.SA_REQUIRED_FILES:
        _put(root, path)
    _put(root, "gta_sa.exe", size=exe_size)
    _put(root, "stream.ini", b"memory 13500\n")
    for name in AppConfig.REQUIRED_STREAMS:
        _put(root, f"audio/streams/{name}", size=AppConfig.MIN_STREAM_BYTES)
    pak_count = len(AppConfig.SFX_FILES)
    bank_count = AppConfig.AUDIO_CONFIG_SIZES["BankLkup.dat"] // 12
    bank_bytes = AppConfig.SFX_BANK_HEADER_BYTES + 100
    lookup = b"".join(struct.pack("<B3xII", i % pak_count, i // pak_count * bank_bytes, 100) for i in range(bank_count))
    for name, size in AppConfig.AUDIO_CONFIG_SIZES.items():
        _put(root, f"audio/CONFIG/{name}", lookup if name == "BankLkup.dat" else b"", size)
    for pak, name in enumerate(AppConfig.SFX_FILES):
        _put(root, f"audio/SFX/{name}", b"", len(range(pak, bank_count, pak_count)) * bank_bytes)


def _make_iii_copy(root: str) -> None:
    for path in AppConfig.III_REQUIRED_FILES + ("gta3.exe", "models/txd.img", "models/txd.dir", "data/caps.dat"):
        _put(root, path)
    _put(root, "data/default.dat", b"# peta\nTEXDICTION MODELS\\MISC.TXD\n")
    _put(root, "data/gta3.dat", b"IDE DATA\\MAPS\\generic.IDE\nCOLFILE 0 MODELS\\COLL\\GENERIC.COL\nSPLASH loadsc2\n")
    for path in ("models/misc.txd", "data/maps/generic.ide", "models/coll/generic.col", "movies/GTAtitles.mpg"):
        _put(root, path)
    for name in AppConfig.III_AUDIO:
        _put(root, f"audio/{name}.wav", size=AppConfig.MIN_STREAM_BYTES if name in AppConfig.III_RADIO else 0)
    _put(root, "audio/sfx.sdt", struct.pack("<IIIIi", 0, 60, 22050, 0, -1) + struct.pack("<IIIIi", 60, 40, 22050, 0, -1))
    _put(root, "audio/sfx.raw", b"", 100)


def _self_test_validation(tmpdir: str) -> List[str]:
    """Aturan versi, kelengkapan, dan salinan tidak resmi untuk kedua game, serta folder target."""
    failed: List[str] = []
    # Salinan tiruan hanya belasan MB, dengan GENRL yang lebih kecil
    real_min, AppConfig.MIN_AUDIO_DIR_GB = AppConfig.MIN_AUDIO_DIR_GB, 0.001
    real_genrl = AppConfig.V10_GENRL_BYTES
    sa, iii = os.path.join(tmpdir, "v", "GTA San Andreas"), os.path.join(tmpdir, "v", "GTA3")
    _make_sa_copy(sa)
    _make_iii_copy(iii)
    AppConfig.V10_GENRL_BYTES = os.path.getsize(os.path.join(sa, "audio", "SFX", "GENRL"))

    def expect(label: str, root: str, game: str, status: str, text: str = "") -> ValidationResult:
        for lang in reversed(list(I18N)):
            res = GameValidator.validate(root, lang, game)
            if res.status != status or text not in res.message:
                failed.append(f"{label} ({lang}): {res.status} {res.message!r} {res.piracy_findings}")
        return res

    def with_file(label: str, root: str, game: str, path: str, data: bytes, status: str, text: str = "", size: int = 0):
        """Mengganti atau menambah satu file, memeriksa, lalu mengembalikannya."""
        full = os.path.join(root, *path.split("/"))
        old = open(full, "rb").read() if os.path.isfile(full) else None
        _put(root, path, data, size)
        res = expect(label, root, game, status, text)
        if old is None:
            os.remove(full)
        else:
            _put(root, path, old)
        return res

    def without_file(label: str, root: str, game: str, path: str, text: str):
        full = os.path.join(root, *path.split("/"))
        os.rename(full, full + ".off")
        expect(label, root, game, "INCOMPLETE", text)
        os.rename(full + ".off", full)

    try:
        expect("clean San Andreas", sa, "SA", "CLEAN")
        expect("clean GTA III", iii, "III", "CLEAN")
        expect("San Andreas on the GTA III card", sa, "III", "WRONG_GAME", "GTA: San Andreas")
        expect("GTA III on the San Andreas card", iii, "SA", "WRONG_GAME", "GTA III")

        # Versi: exe disc asli dengan SecuROM dikenali dari MD5, exe lain berukuran sama tidak
        retail = os.path.join(sa, "gta_sa.exe")
        with_file("unknown exe", sa, "SA", "gta_sa.exe", b"retail", "NEEDS_DOWNGRADE", "gta_sa.exe", 14405632)
        _put(sa, "gta_sa.exe", b"retail", 14405632)
        known, AppConfig.V10_EXE_MD5 = AppConfig.V10_EXE_MD5, {md5_file(retail)}
        expect("retail disc exe with SecuROM", sa, "SA", "CLEAN")
        AppConfig.V10_EXE_MD5 = known
        os.rename(retail, os.path.join(sa, "gta-sa.exe"))
        expect("Steam version", sa, "SA", "NEEDS_DOWNGRADE")
        os.remove(os.path.join(sa, "gta-sa.exe"))
        _put(sa, "gta_sa.exe", size=14383616)

        # Salinan tidak lengkap
        without_file("no cutscenes", sa, "SA", "anim/cuts.img", "anim/cuts.img")
        without_file("no radio", sa, "SA", "audio/streams/CH", "CH")
        without_file("no sound bank", sa, "SA", "audio/SFX/GENRL", "SFX/GENRL")
        genrl = os.path.getsize(os.path.join(sa, "audio", "SFX", "GENRL"))
        with_file("short GENRL", sa, "SA", "audio/SFX/GENRL", b"", "INCOMPLETE", "SFX/GENRL", genrl - 1)
        with_file("another copy's GENRL", sa, "SA", "audio/SFX/GENRL", b"", "INCOMPLETE", "SFX/GENRL", genrl + 1)
        without_file("no BankLkup.dat", sa, "SA", "audio/CONFIG/BankLkup.dat", "CONFIG/BankLkup.dat")
        with_file("short BankLkup.dat", sa, "SA", "audio/CONFIG/BankLkup.dat", b"", "INCOMPLETE", "CONFIG/BankLkup.dat", 4644)
        with_file("empty radio", sa, "SA", "audio/streams/CR", b"", "INCOMPLETE", "CR", 1)
        without_file("no map file", iii, "III", "data/maps/generic.ide", "DATA/MAPS/generic.IDE")
        without_file("no GTA III radio", iii, "III", "audio/flash.wav", "FLASH")
        without_file("no GTA III voices", iii, "III", "audio/lib_a1.wav", "lib_a1")
        with_file("short sfx.raw", iii, "III", "audio/sfx.raw", b"", "INCOMPLETE", "sfx.raw", 99)

        # Salinan tidak resmi: hanya nama situs/grup repack, kata umum tidak dihitung
        bad = "PIRATED_NO_SUPPORT"
        with_file("repack readme", sa, "SA", "readme.txt", b"Installed by FitGirl Repacks", bad)
        with_file("UTF-16 note", sa, "SA", "info.txt", "www.igg-games.com".encode("utf-16"), bad)
        with_file("site shortcut", iii, "III", "OceanOfGames.url", b"[InternetShortcut]", bad)
        with_file("release nfo", sa, "SA", "hoodlum.nfo", b"...", bad)
        hints = with_file("own notes", sa, "SA", "notes.txt", b"torrent of mods, codex, a HOODLUM exe, repack", "CLEAN")
        if not hints.piracy_hints:
            failed.append("weak words are not in the log")
        with_file("words inside words", sa, "SA", "notes.txt", b"skidrowing fitgirls dodi", "CLEAN")
        with_file("mod", sa, "SA", "cleo.asi", b"x", "DWYOR")
        for name, status in (("GTA San Andreas FitGirl Repack", bad), ("GTA.San.Andreas-HOODLUM", bad),
                             ("Downgraded from Steam", "CLEAN")):
            renamed = os.path.join(os.path.dirname(sa), name)
            os.rename(sa, renamed)
            expect(f"folder {name}", renamed, "SA", status)
            os.rename(renamed, sa)

        disc = os.path.join(tmpdir, "v", "disc")
        _put(disc, "setup.exe")
        expect("disc before its setup", disc, "SA", "DISC_NOT_INSTALLED")
        os.remove(os.path.join(disc, "setup.exe"))
        expect("another folder", disc, "III", "INVALID_STRUCTURE", "gta3.exe")
    finally:
        AppConfig.MIN_AUDIO_DIR_GB, AppConfig.V10_GENRL_BYTES = real_min, real_genrl

    card = os.path.join("X:", os.sep)
    for start in ("", "switch", "switch/CarlNX", "switch/LibertyNX", "switch/CarlNX-ASI"):
        for name in ("CarlNX", "LibertyNX"):
            got = InstallerApp.resolve_target_dir(os.path.join(card, *start.split("/")), name)
            if got != os.path.join(card, "switch", name):
                failed.append(f"target for {name} from {start!r}: {got}")
    if not InstallerApp.folders_overlap(sa, os.path.join(sa, "switch", "CarlNX")) or InstallerApp.folders_overlap(sa, iii):
        failed.append("folders_overlap")

    # Auto-Detect di Steam: folder kosong dilewati, salinan v1.0 lebih dulu daripada versi Steam
    common = os.path.join(tmpdir, "steam", "steamapps", "common")
    os.makedirs(os.path.join(common, "Grand Theft Auto 3"))
    _put(common, "Grand Theft Auto San Andreas/gta-sa.exe")
    _put(common, "Grand Theft Auto San Andreas_Downgraded/gta_sa.exe")
    _put(common, "Grand Theft Auto San Andreas_Empty/readme.txt")
    for game, expected in (("SA", "Grand Theft Auto San Andreas_Downgraded"), ("III", "")):
        got = GameValidator._find_in_steam(os.path.join(tmpdir, "steam"), game) or ""
        if os.path.basename(got) != expected:
            failed.append(f"Steam folder for {game}: {got!r}")
    return failed


def _self_test_install(tmpdir: str) -> List[str]:
    """Menjalankan proses instalasi sungguhan di folder sementara: kedua game, dengan mod, dan paket mod yang ditolak."""
    global messagebox
    failed: List[str] = []

    def check(ok: bool, label: str) -> None:
        if not ok:
            failed.append(label)

    game = os.path.join(tmpdir, "e2e_game")
    for folder in AppConfig.GAMES["SA"]["folders"]:
        _put(game, f"{folder}/file.bin", folder.encode())
    _put(game, "stream.ini", b"memory 13500\n")

    bundle = os.path.join(tmpdir, "e2e_bundle")
    nro = _put(bundle, "gta_sa.nro", b"NRO0 v1.0.0")
    symbols = _put(bundle, "gta_sa.elf.symbols.txt", b"# symbols v1.0.0\n")
    liberty = _put(bundle, "LibertyNX.nro", b"NRO0 liberty")

    sd = os.path.join(tmpdir, "e2e_sd")
    _put(sd, "switch/CarlNX/user/GTASAsf1.b", b"SAVE")
    _put(sd, "switch/CarlNX/user/settings.ini", b"MINE")
    _put(sd, "switch/CarlNX/gta_sa.nro", b"NRO0 old")
    _put(sd, "switch/LibertyNX/userfiles/GTA3sf1.b", b"SAVE3")
    user_files = {k: v for k, v in _tree(sd).items() if "/user" in k}

    package = os.path.join(tmpdir, "e2e_parent", "CarlNX-Mods_v1.0.0", "CarlNX-Mods_v1.0.0")
    content = {
        "switch/CarlNX-ASI/CarlNX-ASI.nro": b"NRO0 loader",
        "switch/CarlNX/modloader.asi": b"modloader",
        "switch/CarlNX/cleo.asi": b"cleo",
        "switch/CarlNX/modloader/modloader.ini": b"default ini",
    }
    entries = [{"path": p, "sha256": sha256_file(_put(package, p, data))} for p, data in content.items()]
    manifest = {
        "schema_version": 1,
        "version": "1.0.0",
        "game": {"gta_sa.nro": sha256_file(nro), "gta_sa.elf.symbols.txt": sha256_file(symbols)},
        "files": entries,
    }

    def write_manifest(**changes) -> None:
        _put(package, ModPackage.MANIFEST_NAME, json.dumps(dict(manifest, **changes)).encode("utf-8"))

    write_manifest()

    real_box, box = messagebox, _SilentBox()
    messagebox = box
    app = InstallerApp()
    try:
        app.withdraw()
        check(not app.install_mods_var.get(), "mods option is not OFF by default")
        app.mods_dir = None
        app._render()
        check(app.mods_checkbox.cget("state") == "disabled", "mods option enabled without a package")

        app.assets.base_dirs = [os.path.join(tmpdir, "e2e_parent", "CarlNX_Installer")]
        app.mods_dir = app.assets.find_mods_package()
        check(app.mods_dir is not None and os.path.samefile(app.mods_dir, package), "mods package not found")
        app._render()
        check(app.mods_checkbox.cget("state") == "normal", "mods option disabled with a package")
        app.assets.base_dirs = [bundle]

        def install(with_mods: bool = False, source: str = game, profile: str = "Standard (CarlNX)", **options) -> Dict[str, str]:
            app._run_install_process(InstallJob(
                sd_root=sd, game_dir=source, profile_name=profile, prof=AppConfig.BUILD_PROFILES[profile],
                validation=ValidationResult(valid=True, status="CLEAN", support_eligible=True),
                install_mods=with_mods, **options))
            app.update()
            return _tree(sd)

        # Paket yang ditolak tidak boleh mengubah apa pun di SD Card
        before = _tree(sd)
        _put(package, "switch/CarlNX/cleo.asi", b"damaged")
        check(install(True) == before and box.count("showerror") == 1, "damaged plugin was not refused")
        _put(package, "switch/CarlNX/cleo.asi", content["switch/CarlNX/cleo.asi"])
        write_manifest(game={"gta_sa.nro": "0" * 64, "gta_sa.elf.symbols.txt": sha256_file(symbols)})
        check(install(True) == before and box.count("showerror") == 2, "package for another gta_sa.nro was not refused")
        write_manifest(game={"gta_sa.nro": sha256_file(nro), "gta_sa.elf.symbols.txt": "0" * 64})
        check(install(True) == before and box.count("showerror") == 3, "package for other symbols was not refused")
        for bad in (
            "switch/CarlNX/user/GTASAsf1.b", "switch/CarlNX/gta_sa.nro", "switch/CarlNX/cleo/../user/GTASAsf1.b",
            "switch/CarlNX/cleo/..\\..\\x", "switch/CarlNX/cleo/.. /x", "C:/x", "/x", "switch/CarlNX/cleo/",
        ):
            write_manifest(files=entries + [{"path": bad, "sha256": "0" * 64}])
            try:
                ModPackage(package)
                failed.append(f"package path accepted: {bad!r}")
            except ModPackageError:
                pass
        write_manifest()

        # Tanpa mod, di atas instalasi lama, dengan musik sendiri
        music = os.path.join(tmpdir, "e2e_music")
        for name in ("a.mp3", "b.OGG", "c.wav", "cover.jpg"):
            _put(music, name)
        after = install(music_dir=music)
        check(box.count("showerror") == 3, "vanilla install failed")
        check(after.get("switch/CarlNX/gta_sa.nro") == sha256_file(nro), "gta_sa.nro not updated")
        check(after.get("switch/CarlNX/gta_sa.elf.symbols.txt") == sha256_file(symbols), "symbols not installed")
        check(all(f"switch/CarlNX/{f}/file.bin" in after for f in AppConfig.GAMES["SA"]["folders"]), "game files missing")
        check("switch/CarlNX/stream.ini" in after, "stream.ini missing")
        check(not any(p in after for p in content), "mod files installed without the option")
        tracks = {p.rsplit("/", 1)[1] for p in after if "/User Tracks/" in p}
        check(tracks == {"a.mp3", "b.OGG", "c.wav"}, f"User Tracks: {tracks}")
        shutil.rmtree(os.path.join(sd, "switch", "CarlNX", "user", "User Tracks"))

        # Dengan mod: modloader.ini milik user tetap, sisanya terpasang
        own_ini = _put(sd, "switch/CarlNX/modloader/modloader.ini", b"my own ini")
        after = install(True)
        check(box.count("showerror") == 3, "install with mods failed")
        for entry in entries:
            if entry["path"].endswith("modloader.ini"):
                check(after.get(entry["path"]) == sha256_file(own_ini) != entry["sha256"], "user's modloader.ini replaced")
            else:
                check(after.get(entry["path"]) == entry["sha256"], f"not installed: {entry['path']}")
        check(os.path.isdir(os.path.join(sd, "switch", "CarlNX", "cleo")), "cleo folder not made")
        with open(os.path.join(sd, "switch", "CarlNX", "carlnx_install.log"), encoding="utf-8") as f:
            log_text = f.read()
        check("\ncarlnx_mods=1.0.0\n" in log_text and "\nsymbols_copied=True\n" in log_text, "log lacks mods/symbols")
        check("\nport=CarlNX v1.0.2\n" in log_text, "log lacks the CarlNX version")
        body, _, signature = log_text.rstrip("\n").rpartition("\nlog_signature=")
        salted = (body + AppConfig.LOG_SIGNING_SALT).encode("utf-8")
        check(hashlib.sha256(salted).hexdigest()[:16] == signature, "log signature")
        install()
        check(tr("EN", "log_mods_old") in app.log_box.get("1.0", "end"), "no warning about older plugins")

        # GTA III: folder sendiri, tanpa cache PC, video hanya jika dipilih, CarlNX & save tidak tersentuh
        iii = os.path.join(tmpdir, "e2e_iii")
        _make_iii_copy(iii)
        carlnx = {k: v for k, v in _tree(sd).items() if k.startswith("switch/CarlNX")}
        for movies in (False, True):
            after = install(source=iii, profile="Standard (LibertyNX)", copy_movies=movies)
            base = "switch/LibertyNX/"
            check(after.get(base + "LibertyNX.nro") == sha256_file(liberty), "LibertyNX.nro not installed")
            check(all((base + p) in after for p in AppConfig.III_REQUIRED_FILES), "GTA III files missing")
            check(not any((base + p) in after for p in AppConfig.GAMES["III"]["skip_files"]), "PC cache was copied")
            check((base + "movies/GTAtitles.mpg" in after) == movies, f"movies with the option {movies}")
            check(base + "libertynx_install.log" in after, "no LibertyNX install log")
        after = _tree(sd)
        check({k: v for k, v in after.items() if k.startswith("switch/CarlNX")} == carlnx, "CarlNX was changed")
        check({k: v for k, v in after.items() if "/user" in k} == user_files, "saves or settings were changed")
        check(box.count("showerror") == 3, "GTA III install failed")
        check(not app.is_installing, "still installing")

        # Dialog peringatan: sekali per folder, dan "tidak" tidak memblokir salinan yang lengkap
        real_min, AppConfig.MIN_AUDIO_DIR_GB = AppConfig.MIN_AUDIO_DIR_GB, 0.001
        pirated = os.path.join(tmpdir, "e2e_bad", "GTA FitGirl Repack")
        _make_sa_copy(pirated)
        for path in (pirated, "", pirated + os.sep):
            app.set_game_folder(path)
        asked = [call for call in box.calls if call[0] == "askyesno"]
        check(len(asked) == 1 and asked[0][2].get("icon") == "warning", f"piracy warning: {asked}")
        check(app.install_btn.cget("state") == "normal", "pirated copy blocked")
        check(app.validation.badge_key == "badge_unsupported", "pirated copy has no Unsupported badge")
        os.remove(os.path.join(pirated, "anim", "cuts.img"))
        app._warned.clear()
        app.set_game_folder(pirated)
        check(box.count("askyesno") == 2 and app.install_btn.cget("state") == "disabled", "incomplete copy not blocked")
        # Tiap kartu mengingat foldernya sendiri
        app.select_game("III")
        check(app._get_path(app.game_entry) == "" and not app.validation.valid, "GTA III card shows the other folder")
        app.set_game_folder(iii)
        check("LIBERTYNX" in app.install_btn.cget("text") and app.validation.valid, "GTA III card")
        app.select_game("SA")
        check(app._get_path(app.game_entry) == pirated, "San Andreas folder was forgotten")
        AppConfig.MIN_AUDIO_DIR_GB = real_min
    finally:
        messagebox = real_box
        app.destroy()

    return failed


def _self_test_txd(tmpdir: str, splash: Tuple[Optional[str], Optional[str]]) -> List[str]:
    if patch_loadscs_txd is None or not all(splash):
        return [f"patcher or splash pictures missing: {splash}"]

    def chunk(name: bytes) -> bytes:
        st = struct.pack("<II", 9, 0x02) + name.ljust(32, b"\x00") + (b"\x00" * 48)
        st_chunk = struct.pack("<III", 0x0001, len(st), 0x1803FFFF) + st
        return struct.pack("<III", 0x0015, len(st_chunk), 0x1803FFFF) + st_chunk

    payload = chunk(b"eax") + chunk(b"nvidia")
    txd = _put(tmpdir, "loadscs.txd", struct.pack("<III", 0x0016, len(payload), 0x1803FFFF) + payload)
    ok, names, message = patch_loadscs_txd(txd, *splash)
    return [] if ok and {"eax", "nvidia"} <= set(names) else [f"ok={ok}, names={names}, msg={message}"]


def _self_test_ui(report: Dict[str, object]) -> List[str]:
    failed: List[str] = []
    for lang, table in I18N.items():
        if table.keys() != I18N["EN"].keys():
            failed.append(f"texts differ between EN and {lang}: {sorted(table.keys() ^ I18N['EN'].keys())}")
        for key, text in table.items():
            if set(re.findall(r"{(\w+)", text)) != set(re.findall(r"{(\w+)", I18N["EN"][key])):
                failed.append(f"placeholders of {key} differ in {lang}")
    app = InstallerApp()
    try:
        app.withdraw()
        texts = []
        for lang in I18N:
            for game in AppConfig.GAMES:
                app._on_language_changed(lang)
                app.select_game(game)
                texts.append(app.install_btn.cget("text"))
        report["install_buttons"] = texts
        if len(set(texts)) != len(texts):
            failed.append(f"install buttons: {texts}")
        for name in (
            "emblem_carlnx.png", "emblem_libertynx.png", "ganton.png", "icon_folder.png", "icon_sd.png",
            "icon_download.png", "icon_cup.png", "icon_gift.png", "discord.png", "status_ok.png", "status_warn.png",
            "status_error.png", "status_idle.png",
        ):
            if app.assets.load_image(name, (16, 16)) is None:
                failed.append(f"missing picture: {name}")
        if not app.assets.find_asset("ganton.ico"):
            failed.append("missing ganton.ico")
    finally:
        app.destroy()
    return failed


_REAL_FIND_CARDS = SDCard.__dict__["find"]


def _self_test_sd_card(tmpdir: str) -> List[str]:
    """Mencari kartu, menunggu datanya tertulis, dan dialog yang gagal dibuka. Tidak menyentuh kartu sungguhan."""
    global messagebox
    failed: List[str] = []

    def check(ok: bool, label: str) -> None:
        if not ok:
            failed.append(label)

    mounts = "\n".join((
        "/dev/nvme0n1p2 / ext4 rw,relatime 0 0",
        "/dev/nvme0n1p1 /boot/efi vfat rw,relatime 0 0",
        r"/dev/sda1 /run/media/me/SWITCH\040SD exfat rw,nosuid,nodev 0 0",
        "/dev/mmcblk0p1 /media/me/CARD vfat rw,nosuid 0 0",
        "/dev/sdb1 /mnt/sd fuseblk rw,user_id=0 0 0",
        "/dev/sdc1 /media/me/LOCKED vfat ro,nosuid 0 0",
        "/dev/mmcblk1p1 /run/media/me/games ext4 rw 0 0",
        r"C:\134 /mnt/c 9p rw,noatime 0 0",
    ))
    got = SDCard.parse_mounts(mounts)
    check(got == ["/run/media/me/SWITCH SD", "/media/me/CARD", "/mnt/sd"], f"mounts: {got}")

    card, second, camera = (os.path.join(tmpdir, "sd", name) for name in ("card", "second", "camera"))
    for folder in (os.path.join(card, "Nintendo"), os.path.join(second, "switch"), os.path.join(camera, "DCIM")):
        os.makedirs(folder)
    _put(camera, "switch", b"a file, not a folder")

    saved = {name: SDCard.__dict__[name] for name in ("find", "removable_folders", "sync", "SYNC_NEEDED")}
    real_box, box = messagebox, _SilentBox()
    messagebox = box
    present: List[str] = []
    SDCard.find = _REAL_FIND_CARDS
    SDCard.removable_folders = staticmethod(lambda: list(present))
    app = InstallerApp()
    try:
        app.withdraw()

        def filled(*folders: str) -> str:
            present[:] = folders
            app._set_path(app.sd_entry, "")
            app._fill_sd_card()
            return app._get_path(app.sd_entry)

        check(filled() == "", "a card was found without any")
        check(filled(camera, card) == card, "the only Switch card was not filled in")
        check(filled(card, second) == "", "one of two Switch cards was chosen")
        check(filled(camera) == "" and SDCard.browse_start() == camera, "a card without Switch folders")
        app._set_path(app.sd_entry, second)
        present[:] = [card]
        app._fill_sd_card()
        check(app._get_path(app.sd_entry) == second, "the user's folder was replaced")

        # Urutan status: sinkronisasi terlihat dan tidak bisa dibatalkan, baru kemudian "terpasang"
        game = os.path.join(tmpdir, "sd", "game")
        _make_iii_copy(game)
        seen: List[Tuple[str, str]] = []
        render = app._render_status

        def record():
            render()
            if app._progress:
                seen.append((app._progress[1], app.install_btn.cget("state")))

        app._render_status = record

        def install(sync: Callable[[str], None]) -> List[Tuple[str, str]]:
            seen.clear()
            SDCard.sync = staticmethod(sync)
            app.is_installing = True
            app._run_install_process(InstallJob(
                sd_root=card, game_dir=game, profile_name="Standard (LibertyNX)",
                prof=AppConfig.BUILD_PROFILES["Standard (LibertyNX)"],
                validation=ValidationResult(valid=True, status="CLEAN", support_eligible=True)))
            app.update()
            return list(seen)

        def slow(folder: str) -> None:
            check(os.path.isfile(os.path.join(folder, "libertynx_install.log")), "synced before the last file")
            time.sleep(1.2)

        def broken(_folder: str) -> None:
            raise OSError(5, "Input/output error")

        SDCard.SYNC_NEEDED = True
        steps = install(slow)
        keys = list(dict.fromkeys(key for key, _state in steps))
        check(keys[-2:] == ["prog_sync", "prog_done"], f"order of the steps: {keys}")
        check(sum(key == "prog_sync" for key, _state in steps) >= 2, "the seconds do not count")
        check(install(broken)[-1][0] == "prog_failed" and box.count("showerror") == 1, "a failed card was not reported")
        app.is_installing = True
        app._progress = (app.WARN, "prog_sync", {"seconds": 3})
        render()
        check(app.install_btn.cget("state") == "disabled", "the sync can be cancelled")
        app.is_installing = False
        SDCard.SYNC_NEEDED = False
        check("prog_sync" not in {key for key, _state in install(broken)}, "synced where it is not needed")

        # Dialog Ya/Tidak gagal: peringatan biasa. Keduanya gagal: tetap lanjut, isinya ada di log
        class BrokenBox(_SilentBox):
            broken: Tuple[str, ...] = ("askyesno",)

            def __getattr__(self, kind: str):
                def show(*args, **options):
                    self.calls.append((kind, args[0], options))
                    if kind in self.broken:
                        raise tkinter.TclError("no dialog")
                return show

        for kinds in (("askyesno",), ("askyesno", "showwarning")):
            messagebox = BrokenBox()
            messagebox.broken = kinds
            check(app._ask_warning("title", "fallback text") is False, "a failed dialog opens the store")
            check([call[0] for call in messagebox.calls] == ["askyesno", "showwarning"], f"fallback: {messagebox.calls}")
        app.update()
        check("fallback text" in app.log_box.get("1.0", "end"), "the warning is not in the log")
    finally:
        messagebox = real_box
        for name, value in saved.items():
            setattr(SDCard, name, value)
        app.destroy()
    return failed


def _self_test_nro_lookup(tmpdir: str) -> List[str]:
    failed: List[str] = []
    assets = AssetManager()
    for nro_name, folder in (("gta_sa.nro", "CarlNX"), ("LibertyNX.nro", "LibertyNX")):
        root = os.path.join(tmpdir, f"bundle_{folder}")
        program = os.path.join(root, "Installer", "nested")
        os.makedirs(program)
        # Isi kartu SD di sebelah folder program, lalu root zip rilis dua tingkat di atasnya
        for path, base in ((f"switch/{folder}/{nro_name}", os.path.dirname(program)), (nro_name, program)):
            expected = _put(root, path)
            assets.base_dirs = [base]
            found = assets.find_nro_source(nro_name, folder)
            if not found or not os.path.samefile(found, expected):
                failed.append(f"{path} from {base}: {found}")
            os.remove(expected)
    return failed


def _run_self_test(out_path: str) -> int:
    import tempfile

    report: Dict[str, object] = {
        "ok": False, "app_version": AppConfig.APP_VERSION, "frozen": bool(getattr(sys, "frozen", False)),
        "executable": sys.executable,
    }
    errors: List[str] = []

    # Installer publik tidak boleh membawa file game
    game_files = []
    if getattr(sys, "_MEIPASS", None):
        for cur_root, _dirs, files in os.walk(sys._MEIPASS):
            game_files += [
                os.path.relpath(os.path.join(cur_root, name), sys._MEIPASS)
                for name in files
                if name.lower() == "timecyc.dat"
                or name.lower().endswith((".txd", ".fxp", ".ipl", ".ide", ".dff", ".col", ".ifp", ".img", ".gxt", ".scm"))
            ]
    if game_files:
        errors.append(f"game files are bundled: {game_files}")

    SDCard.find = staticmethod(lambda: [])  # kartu milik user yang sedang terpasang tidak ikut dites
    with tempfile.TemporaryDirectory(prefix="ganton_selftest_") as tmpdir:
        for name, test in (
            ("ui", lambda: _self_test_ui(report)),
            ("browser", lambda: [] if webbrowser.get() else ["no browser"]),
            ("nro_lookup", lambda: _self_test_nro_lookup(tmpdir)),
            ("sd_card", lambda: _self_test_sd_card(tmpdir)),
            ("txd_patch", lambda: _self_test_txd(tmpdir, AssetManager().find_splash_assets())),
            ("validation", lambda: _self_test_validation(tmpdir)),
            ("install", lambda: _self_test_install(tmpdir)),
        ):
            try:
                failures = test()
            except Exception as exc:
                failures = [f"{type(exc).__name__}: {exc}"]
            report[name] = not failures
            errors += [f"{name}: {failure}" for failure in failures]

    report["errors"] = errors
    report["ok"] = not errors
    os.makedirs(os.path.dirname(os.path.abspath(out_path)), exist_ok=True)
    with open(out_path, "w", encoding="utf-8") as f:
        json.dump(report, f, indent=2)
    return 0 if report["ok"] else 1


if __name__ == "__main__":
    if getattr(sys, "frozen", False) and sys.platform.startswith("linux"):
        # Browser & kdialog/zenity harus memakai library sistem, bukan library bawaan PyInstaller
        os.environ.pop("LD_LIBRARY_PATH", None)
        if "LD_LIBRARY_PATH_ORIG" in os.environ:
            os.environ["LD_LIBRARY_PATH"] = os.environ.pop("LD_LIBRARY_PATH_ORIG")
    if len(sys.argv) >= 3 and sys.argv[1] == "--self-test":
        sys.exit(_run_self_test(sys.argv[2]))
    InstallerApp().mainloop()
