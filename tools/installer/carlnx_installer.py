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
from typing import Dict, List, Optional, Tuple

import customtkinter as ctk

try:
    import winreg
except ImportError:
    winreg = None

try:
    from PIL import Image
except ImportError:
    Image = None

try:
    from carlnx_txd_patcher import patch_loadscs_txd
except ImportError:
    patch_loadscs_txd = None


# ==============================================================================
# 1. KONFIGURASI & KONSTANTA
# ==============================================================================
class AppConfig:
    APP_VERSION = "v1.0.0"
    APP_CHANNEL = "Stable"
    # gta_sa.nro & symbols dari rilis CarlNX di atas: hasil cek dicatat di log, build lain tetap boleh dipasang
    RELEASE_SHA256 = {
        "gta_sa.nro": "5495f390d71b6abe7b0f960f4e9c80c065bc205d3decf3fe6b27697dae83bffd",
        "gta_sa.elf.symbols.txt": "43a8abb9cc3a7f4c136419e9422cb85165f4375dc00ee1849bb194184ec7a7c1",
    }
    DISCORD_INVITE_URL = "https://discord.gg/zmZqHVWUhZ"
    # Sole donation link: Indonesia & International (cards, QRIS, e-wallets)
    TAKO_URL = "https://tako.id/hananookleafproject/gift"
    DOWNGRADE_TOOLS_URL = "https://github.com/Zalexanninev15/Jetpack-Downgrader/releases"

    # Bisa di-override saat build lewat env var CARLNX_LOG_SALT
    LOG_SIGNING_SALT = os.environ.get("CARLNX_LOG_SALT", "GANTON_RC_2026_SIG_V1")
    DEV_PROFILE_ENABLED = os.environ.get("CARLNX_DEV_PROFILE", "0") == "1"

    # Ukuran gta_sa.exe v1.0 terverifikasi
    V10_EXE_SIZES = {14383616, 14386176}

    # 16 file stream wajib di audio/streams/
    REQUIRED_BASE_STREAMS = ["AA", "ADVERTS", "AMBIENCE", "BEATS", "CUTSCENE"]
    REQUIRED_RADIO_STREAMS = ["CH", "CO", "CR", "DS", "HC", "MH", "MR", "NJ", "RE", "RG", "TK"]
    REQUIRED_STREAMS = REQUIRED_BASE_STREAMS + REQUIRED_RADIO_STREAMS
    MIN_STREAM_BYTES = 1 * 1024 * 1024  # 1 MB per stream (cegah dummy / 0 KB)
    MIN_AUDIO_DIR_GB = 2.4              # Minimal 2.4 GB total folder audio (cegah versi RIP)

    # audio/CONFIG PC v1.0: ukuran tetap, engine memakai 710 bank (12 byte per bank di BankLkup.dat)
    AUDIO_CONFIG_SIZES = {"BankLkup.dat": 8520, "BankSlot.dat": 216902, "PakFiles.dat": 468}
    # audio/SFX sesuai urutan PakFiles.dat. Ukuran tiap file harus sama dengan akhir bank terakhirnya di BankLkup.dat
    SFX_FILES = ["FEET", "GENRL", "PAIN_A", "SCRIPT", "SPC_EA", "SPC_FA", "SPC_GA", "SPC_NA", "SPC_PA"]
    SFX_BANK_HEADER_BYTES = 4804
    V10_GENRL_BYTES = 25170572

    # Folder & file inti game yang disalin (movies/ di-skip secara default)
    FOLDERS_TO_COPY = ["anim", "audio", "data", "models", "text"]
    ROOT_FILES_TO_COPY = ["stream.ini"]

    COPY_CHUNK_BYTES = 4 * 1024 * 1024  # 4 MB chunk agar progress bar halus & responsif
    DISK_SAFETY_MARGIN_BYTES = 64 * 1024 * 1024  # Buffer aman 64 MB di SD Card

    ALLOWED_SOURCES = {"tendoku", "darknsp"}
    PIRACY_KEYWORDS = {
        "steamunlocked", "igg-games", "oceanofgames", "fitgirl", "dodi",
        "ovagames", "kuyhaa", "bagas31", "yasir252", "gtaind", "skidrow",
        "codex", "elamigos", "repack", "cracked by", "torrent", "piratebay",
    }

    MOD_FOLDERS_EXACT = {"cleo", "modloader", "samp", "moonloader", "scripts", "asi"}
    MOD_FILES_EXACT = {"samp.exe", "enbseries.ini", "d3d9.dll", "modloader.asi", "cleo.asi"}
    MOD_FILE_EXTENSIONS = {".asi", ".cs", ".cleo", ".lua", ".sf"}
    MOD_NAME_HINTS = {"extreme", "modpack", "gta indo", "gta extreme"}

    BUILD_PROFILES = {
        "Standard (CarlNX)": {
            "window_title": f"CarlNX Installer {APP_VERSION} {APP_CHANNEL} — Project Ganton",
            "header_title": f"CarlNX Installer {APP_VERSION} {APP_CHANNEL}",
            "nro_name": "gta_sa.nro",
            "symbols_name": "gta_sa.elf.symbols.txt",
            "folder_name": "CarlNX",
            "project_label": "Project Ganton",
            "support_hint": "Bug reports on Discord must attach carlnx.log + carlnx_install.log.",
            "support_hint_key": "support_hint_standard",
            "dev_only": False,
        },
        "DarkNSP / Tendoku": {
            "window_title": f"SA Switch Installer {APP_VERSION}",
            "header_title": f"SA Switch Installer {APP_VERSION}",
            "nro_name": "sa_switch.nro",
            "folder_name": "sa_switch",
            "project_label": "SA Switch Port",
            "support_hint": "DarkNSP/Tendoku channel uses sa_switch.nro; special reports/permissions via Telegram PM.",
            "support_hint_key": "support_hint_darknsp",
            "dev_only": True,
        },
    }

    PLATFORM_META = {
        "STEAM": {
            "label": "Steam",
            "icon": "steam.png",
            "active_bg": "#1B2838",
            "active_border": "#66C0F4",
            "active_fg": "#E2F1FF",
        },
        "PCGAMES": {
            "label": "PCGAMES / Retail",
            "icon": "pcgames.png",
            "active_bg": "#1B3324",
            "active_border": "#22C55E",
            "active_fg": "#DCFCE7",
        },
        "ROCKSTAR": {
            "label": "Rockstar Launcher",
            "icon": "rockstar.png",
            "active_bg": "#3A2808",
            "active_border": "#F59E0B",
            "active_fg": "#FEF3C7",
        },
    }

    @classmethod
    def get_available_profiles(cls) -> Dict[str, dict]:
        return {
            name: cfg
            for name, cfg in cls.BUILD_PROFILES.items()
            if cls.DEV_PROFILE_ENABLED or not cfg.get("dev_only", False)
        }


I18N: Dict[str, Dict[str, str]] = {
    "EN": {
        "btn_tako": "Support (Tako)",
        "btn_discord_no_icon": "Discord Server",
        "lbl_build_profile": "Build Profile:",
        "lbl_output_target": "Output: {path}",
        "lbl_default_target": "Target: /switch/{folder}/{nro} + install log",
        "sec1_title": "1. GTA: San Andreas PC Folder (v1.0)",
        "lbl_path": "Path:",
        "ph_game_dir": "Select your GTA San Andreas PC installation folder...",
        "btn_browse": "Browse...",
        "btn_auto_detect": "Auto-Detect",
        "status_waiting": "Waiting for GTA San Andreas folder selection...",
        "btn_downgrade": "Jetpack Downgrader",
        "sec2_title": "2. Target SD Card / Switch Output Folder",
        "lbl_target": "Target:",
        "ph_sd_dir": "Select SD Card root (e.g. E:\\) or Switch output folder...",
        "chk_copy_nro": "Copy {nro} if available in installer folder",
        "chk_mods_available": "Install CarlNX-Mods: ASI Loader, ModLoader & CLEO (EXPERIMENTAL)",
        "chk_mods_unavailable": "Install CarlNX-Mods (EXPERIMENTAL — package not found next to the installer)",
        "dlg_mods_title": "Experimental Mod Support",
        "dlg_mods_confirm": (
            "CarlNX-Mods is EXPERIMENTAL and can crash the game or break a save.\n\n"
            "Back up switch/CarlNX/user/ (your saves) first, and only use plugins and scripts from people you trust.\n\n"
            "Continue with mods?"
        ),
        "mods_done_hint": "Mods: start 'CarlNX (mods)'. The normal CarlNX icon still starts the game without mods.",
        "mods_bad_manifest": "The CarlNX-Mods package is damaged or not supported ({detail}). Download it again.",
        "mods_bad_file": "A file of the CarlNX-Mods package is missing or damaged: {name}. Download it again.",
        "mods_wrong_game": (
            "This CarlNX-Mods package ({version}) is for another CarlNX build: {name} is missing or doesn't match.\n"
            "Use gta_sa.nro and gta_sa.elf.symbols.txt from the CarlNX release the package was made for."
        ),
        "log_mods_active": "CarlNX-Mods {version} enabled: {count} files will be installed.",
        "log_mods_kept": "CarlNX-Mods: kept your own {name}.",
        "log_mods_old": (
            "WARNING: CarlNX-Mods plugins from an earlier install are on the SD Card. "
            "Update them before you start 'CarlNX (mods)' with this gta_sa.nro."
        ),
        "log_symbols_missing": "Info: {name} not found next to {nro}, skipping it (only mods need it).",
        "chk_copy_mp3": "Copy MP3 folder to user/User Tracks",
        "ph_mp3_dir": "MP3 folder (optional)",
        "btn_select_mp3": "Select MP3",
        "prog_ready": "Ready. (movies/ folder is skipped by default to save SD Card space)",
        "prog_preparing": "Calculating file list and checking SD Card free space...",
        "prog_disk_full": "Failed: Insufficient SD Card free space.",
        "prog_cancelled": "Installation cancelled.",
        "prog_manifest": "Scanning dump manifest & generating log signature...",
        "prog_done": "Done! Ready to play via Title Takeover (hold R).",
        "prog_failed": "Failed: {err}",
        "btn_install": "INSTALL TO SD CARD",
        "btn_cancel": "Cancel",
        "dlg_installing_title": "Installation in Progress",
        "dlg_installing_msg": "File copying is still in progress. Are you sure you want to cancel and close the installer?",
        "dlg_browse_game": "Select GTA: San Andreas PC Folder",
        "dlg_browse_sd": "Select SD Card Root / Switch Folder",
        "dlg_browse_mp3": "Select MP3 User Tracks Folder",
        "dlg_no_target_title": "Target Not Selected",
        "dlg_no_target_msg": "Please select a target SD Card / Switch folder first.",
        "dlg_bad_mp3_title": "Invalid MP3 Folder",
        "dlg_bad_mp3_msg": "Please select a valid MP3 folder or disable the User Tracks option.",
        "dlg_disk_full_title": "Insufficient SD Card Space",
        "dlg_disk_full_msg": "Not enough free space on target!\nRequired: {need_gb:.2f} GB | Available: {avail_gb:.2f} GB.",
        "dlg_cancelled_title": "Cancelled",
        "dlg_cancelled_msg": "The installation process has been cancelled.",
        "dlg_done_title": "Installation Complete",
        "dlg_done_msg": (
            "Installation {version} complete ({total_files} files, {elapsed:.1f}s).\n"
            "Location: {target_dir}\n"
            "Status: {status}\n"
            "CarlNX-Mods: {mods}\n"
            "Log: {log_path}\n\n"
            "{support_msg}\nDon't forget to launch via Title Takeover (hold R)."
        ),
        "dlg_fail_title": "Installation Failed",
        "dlg_fail_msg": "An error occurred:\n{err}",
        "val_no": "No",
        "support_hint_standard": "Bug reports on Discord must attach carlnx.log + carlnx_install.log.",
        "support_hint_darknsp": "DarkNSP/Tendoku channel uses sa_switch.nro; special reports/permissions via Telegram PM.",
        "support_void_note": "Note: This installation is marked unsupported (PIRATED/DWYOR); bug reports are void unless officially verified by owner.",
        "log_profile_changed": "Build profile switched to: {profile}",
        "log_target_set": "Output target set to: {folder}",
        "log_autodetect_found": "Auto-Detect found folder ({source}): {path}",
        "log_autodetect_miss": "Auto-Detect could not find GTA SA in default Steam / Rockstar / Retail paths. Please browse manually.",
        "log_piracy_warn": "PIRACY WARNING: {findings} (conversion is allowed, but support & bug reports are void).",
        "log_cancel_req": "Cancellation requested, stopping file copy...",
        "log_install_start": "Starting {version} ({profile}) installation to {target_dir}...",
        "log_nro_missing": "Info: {nro} not found in installer folder, skipping .nro copy.",
        "log_aborted": "ABORTED: {reason}",
        "log_copy_summary": "Total files: {total_files} files ({total_gb:.2f} GB) — copied folders: {folders} (movies/ skipped).",
        "log_cancelled_user": "Installation cancelled by user.",
        "log_scan_manifest": "Scanning all dump files for log manifest...",
        "log_saved": "Installer log saved: {log_path} (completed in {elapsed:.1f}s)",
        "log_error": "ERROR during installation: {err}",
        "aud_no_dir": "'audio' folder not found.",
        "aud_no_subdirs": "'audio/streams' or 'audio/SFX' folder not found.",
        "aud_read_err": "Failed to read 'audio/streams' folder contents.",
        "aud_missing_streams": "Missing radio/stream files ({missing}/{total}): {names}.",
        "aud_corrupt_streams": "Empty/dummy radio/stream files (<1 MB): {names}.",
        "aud_rip_detected": "RIP version / Incomplete audio ({audio_gb:.2f} GB < {min_gb:.1f} GB).",
        "aud_missing_file": "Bad dump: audio/{name} is missing.",
        "aud_wrong_size": "Bad dump: audio/{name} is {size:,} bytes, expected {expected:,}.",
        "log_nro_release": "{nro} is the official CarlNX {version} (SHA-256 matches).",
        "log_nro_other": (
            "WARNING: {nro} is not the official CarlNX {version} (another version, or a damaged download). "
            "Installing it anyway."
        ),
        "val_select_valid": "Please select a valid GTA: San Andreas PC folder first.",
        "val_no_models": "BLOCKED — 'models' folder not found. Make sure this is the GTA SA root folder.",
        "val_alt_exe": (
            "NOT v1.0 — Detected 'gta-sa.exe' without v1.0 'gta_sa.exe'.\n"
            "Please downgrade to v1.0 using Jetpack Downgrader first."
        ),
        "val_no_exe": "BLOCKED — 'gta_sa.exe' not found in the game folder.",
        "val_piracy_note": " | Note: repack/piracy traces detected.",
        "val_wrong_size": (
            "NOT v1.0 — 'gta_sa.exe' size: {exe_size} bytes.{piracy_note}\n"
            "Please downgrade to GTA SA v1.0 using Jetpack Downgrader before installing."
        ),
        "val_bad_audio": "BLOCKED — {audio_msg}\nUse GTA SA PC v1.0 with Full Audio to avoid crashes/0 FPS.",
        "val_pirated_dwyor": (
            "STATUS: PIRATED + DWYOR (Repack & {mod_count} mods detected) | "
            "Audio: {stream_count}/{total_req} ({audio_gb:.2f} GB).\n"
            "Conversion is allowed, but SUPPORT & BUG REPORTS ARE VOID (unless verified by owner)."
        ),
        "val_pirated": (
            "STATUS: PIRATED / REPACK ({source_label}) | "
            "Audio: {stream_count}/{total_req} ({audio_gb:.2f} GB).\n"
            "Conversion is allowed, but SUPPORT & BUG REPORTS ARE VOID (unless official license is verified)."
        ),
        "val_dwyor": (
            "STATUS: DWYOR (Mods/ASI detected: {mod_count} items, CLEO/Modloader skipped) | "
            "Audio: {stream_count}/{total_req} ({audio_gb:.2f} GB).\n"
            "Installation is allowed, but bug reports from DWYOR installs are not supported."
        ),
        "val_clean": (
            "STATUS: CLEAN (v1.0 verified) | Platform: {platform_label} | "
            "Audio: {stream_count}/{total_req} ({audio_gb:.2f} GB).\n"
            "Ready to install to Switch target."
        ),
    },
    "ID": {
        "btn_tako": "Dukung (Tako)",
        "btn_discord_no_icon": "Discord Server",
        "lbl_build_profile": "Profil Build:",
        "lbl_output_target": "Output: {path}",
        "lbl_default_target": "Target: /switch/{folder}/{nro} + install log",
        "sec1_title": "1. Folder GTA: San Andreas PC (v1.0)",
        "lbl_path": "Path:",
        "ph_game_dir": "Pilih folder instalasi GTA San Andreas PC...",
        "btn_browse": "Browse...",
        "btn_auto_detect": "Auto-Detect",
        "status_waiting": "Menunggu folder GTA San Andreas dipilih...",
        "btn_downgrade": "Jetpack Downgrader",
        "sec2_title": "2. Target SD Card / Folder Output Switch",
        "lbl_target": "Target:",
        "ph_sd_dir": "Pilih root SD Card (contoh: E:\\) atau folder output Switch...",
        "chk_copy_nro": "Salin {nro} jika tersedia di folder installer",
        "chk_mods_available": "Install CarlNX-Mods: ASI Loader, ModLoader & CLEO (EKSPERIMENTAL)",
        "chk_mods_unavailable": "Install CarlNX-Mods (EKSPERIMENTAL — paket tidak ada di sebelah installer)",
        "dlg_mods_title": "Dukungan Mod Eksperimental",
        "dlg_mods_confirm": (
            "CarlNX-Mods masih EKSPERIMENTAL dan bisa membuat game crash atau merusak save.\n\n"
            "Backup dulu switch/CarlNX/user/ (save kamu), dan pakai plugin serta skrip hanya dari orang yang kamu percaya.\n\n"
            "Lanjut dengan mod?"
        ),
        "mods_done_hint": "Mod: buka 'CarlNX (mods)'. Ikon CarlNX biasa tetap menjalankan game tanpa mod.",
        "mods_bad_manifest": "Paket CarlNX-Mods rusak atau tidak didukung ({detail}). Unduh ulang paketnya.",
        "mods_bad_file": "File di paket CarlNX-Mods hilang atau rusak: {name}. Unduh ulang paketnya.",
        "mods_wrong_game": (
            "Paket CarlNX-Mods ini ({version}) untuk build CarlNX lain: {name} tidak ada atau tidak cocok.\n"
            "Pakai gta_sa.nro dan gta_sa.elf.symbols.txt dari rilis CarlNX yang sesuai dengan paket ini."
        ),
        "log_mods_active": "CarlNX-Mods {version} aktif: {count} file akan dipasang.",
        "log_mods_kept": "CarlNX-Mods: {name} milikmu dipertahankan.",
        "log_mods_old": (
            "PERINGATAN: Ada plugin CarlNX-Mods dari instalasi sebelumnya di SD Card. "
            "Perbarui dulu sebelum membuka 'CarlNX (mods)' dengan gta_sa.nro ini."
        ),
        "log_symbols_missing": "Info: {name} tidak ada di sebelah {nro}, dilewati (hanya dibutuhkan mod).",
        "chk_copy_mp3": "Salin folder MP3 ke user/User Tracks",
        "ph_mp3_dir": "Folder MP3 (opsional)",
        "btn_select_mp3": "Pilih MP3",
        "prog_ready": "Siap. (folder movies/ dilewati secara default untuk hemat ruang SD Card)",
        "prog_preparing": "Menghitung daftar file dan memeriksa ruang kosong SD Card...",
        "prog_disk_full": "Gagal: Ruang kosong SD Card tidak mencukupi.",
        "prog_cancelled": "Instalasi dibatalkan.",
        "prog_manifest": "Memindai manifest dump & membuat signature log...",
        "prog_done": "Selesai! Siap dimainkan via Title Takeover (tahan R).",
        "prog_failed": "Gagal: {err}",
        "btn_install": "INSTALL KE SD CARD",
        "btn_cancel": "Batal",
        "dlg_installing_title": "Instalasi Sedang Berjalan",
        "dlg_installing_msg": "Proses penyalinan file masih berlangsung. Yakin ingin membatalkan dan menutup installer?",
        "dlg_browse_game": "Pilih Folder GTA: San Andreas PC",
        "dlg_browse_sd": "Pilih Root SD Card / Folder Switch",
        "dlg_browse_mp3": "Pilih Folder MP3 User Tracks",
        "dlg_no_target_title": "Target Belum Dipilih",
        "dlg_no_target_msg": "Silakan pilih folder target SD Card / Switch terlebih dahulu.",
        "dlg_bad_mp3_title": "Folder MP3 Tidak Valid",
        "dlg_bad_mp3_msg": "Pilih folder MP3 yang valid atau matikan opsi User Tracks.",
        "dlg_disk_full_title": "Ruang SD Card Penuh",
        "dlg_disk_full_msg": "Ruang kosong di target tidak cukup!\nDibutuhkan: {need_gb:.2f} GB | Tersedia: {avail_gb:.2f} GB.",
        "dlg_cancelled_title": "Dibatalkan",
        "dlg_cancelled_msg": "Proses instalasi telah dibatalkan.",
        "dlg_done_title": "Instalasi Selesai",
        "dlg_done_msg": (
            "Instalasi {version} selesai ({total_files} file, {elapsed:.1f} detik).\n"
            "Lokasi: {target_dir}\n"
            "Status: {status}\n"
            "CarlNX-Mods: {mods}\n"
            "Log: {log_path}\n\n"
            "{support_msg}\nJangan lupa buka via Title Takeover (tahan R)."
        ),
        "dlg_fail_title": "Gagal Install",
        "dlg_fail_msg": "Terjadi kesalahan:\n{err}",
        "val_no": "Tidak",
        "support_hint_standard": "Lapor bug di Discord wajib lampirkan carlnx.log + carlnx_install.log.",
        "support_hint_darknsp": "Jalur DarkNSP/Tendoku memakai sa_switch.nro; laporan/izin khusus lewat PM Telegram.",
        "support_void_note": "Catatan: Instalasi ini berstatus tidak didukung (PIRATED/DWYOR), laporan bug ditolak kecuali ada verifikasi resmi owner.",
        "log_profile_changed": "Profil build diganti ke: {profile}",
        "log_target_set": "Target output diatur ke: {folder}",
        "log_autodetect_found": "Auto-Detect menemukan folder ({source}): {path}",
        "log_autodetect_miss": "Auto-Detect tidak menemukan folder GTA SA di Steam / Rockstar / CD default. Silakan Browse manual.",
        "log_piracy_warn": "PERINGATAN PIRACY: {findings} (convert tetap diizinkan, namun support & laporan bug dibatalkan).",
        "log_cancel_req": "Permintaan pembatalan diterima, menghentikan penyalinan...",
        "log_install_start": "Memulai instalasi {version} ({profile}) ke {target_dir}...",
        "log_nro_missing": "Info: {nro} tidak ditemukan di folder installer, melewati salin .nro.",
        "log_aborted": "DIBATALKAN: {reason}",
        "log_copy_summary": "Total file: {total_files} file ({total_gb:.2f} GB) — folder disalin: {folders} (movies/ di-skip).",
        "log_cancelled_user": "Instalasi dibatalkan oleh pengguna.",
        "log_scan_manifest": "Memindai seluruh file dump untuk manifest log...",
        "log_saved": "Log installer tersimpan: {log_path} (selesai dalam {elapsed:.1f} detik)",
        "log_error": "ERROR saat instalasi: {err}",
        "aud_no_dir": "Folder 'audio' tidak ditemukan.",
        "aud_no_subdirs": "Folder 'audio/streams' atau 'audio/SFX' tidak ditemukan.",
        "aud_read_err": "Gagal membaca isi folder 'audio/streams'.",
        "aud_missing_streams": "File radio/stream hilang ({missing}/{total}): {names}.",
        "aud_corrupt_streams": "File radio/stream kosong/dummy (<1 MB): {names}.",
        "aud_rip_detected": "Versi RIP / Audio tidak lengkap ({audio_gb:.2f} GB < {min_gb:.1f} GB).",
        "aud_missing_file": "Dump rusak: audio/{name} tidak ada.",
        "aud_wrong_size": "Dump rusak: audio/{name} berukuran {size:,} byte, seharusnya {expected:,}.",
        "log_nro_release": "{nro} adalah CarlNX {version} resmi (SHA-256 cocok).",
        "log_nro_other": (
            "PERINGATAN: {nro} bukan CarlNX {version} resmi (versi lain, atau unduhan rusak). "
            "Tetap dipasang."
        ),
        "val_select_valid": "Pilih folder GTA: San Andreas PC yang valid terlebih dahulu.",
        "val_no_models": "DIBLOKIR — Folder 'models' tidak ditemukan. Pastikan ini root folder GTA SA.",
        "val_alt_exe": (
            "BUKAN v1.0 — Terdeteksi 'gta-sa.exe' tanpa 'gta_sa.exe' v1.0.\n"
            "Silakan downgrade ke v1.0 menggunakan Jetpack Downgrader terlebih dahulu."
        ),
        "val_no_exe": "DIBLOKIR — File 'gta_sa.exe' tidak ditemukan di folder game.",
        "val_piracy_note": " | Catatan: jejak repack/bajakan terdeteksi.",
        "val_wrong_size": (
            "BUKAN v1.0 — Ukuran 'gta_sa.exe': {exe_size} bytes.{piracy_note}\n"
            "Silakan downgrade ke GTA SA v1.0 menggunakan Jetpack Downgrader sebelum install."
        ),
        "val_bad_audio": "DIBLOKIR — {audio_msg}\nGunakan GTA SA PC v1.0 Full Audio agar tidak crash/0 FPS.",
        "val_pirated_dwyor": (
            "STATUS: PIRATED + DWYOR (Repack & {mod_count} mod terdeteksi) | "
            "Audio: {stream_count}/{total_req} ({audio_gb:.2f} GB).\n"
            "Convert tetap diizinkan, namun SUPPORT & LAPORAN BUG DIBATALKAN (kecuali verifikasi owner)."
        ),
        "val_pirated": (
            "STATUS: PIRATED / REPACK ({source_label}) | "
            "Audio: {stream_count}/{total_req} ({audio_gb:.2f} GB).\n"
            "Convert tetap diizinkan, namun SUPPORT & LAPORAN BUG DIBATALKAN (kecuali verifikasi lisensi resmi)."
        ),
        "val_dwyor": (
            "STATUS: DWYOR (Mod/ASI terdeteksi: {mod_count} item, CLEO/Modloader di-skip) | "
            "Audio: {stream_count}/{total_req} ({audio_gb:.2f} GB).\n"
            "Instalasi tetap diizinkan, namun bug report dari instalasi DWYOR tidak didukung."
        ),
        "val_clean": (
            "STATUS: CLEAN (v1.0 terverifikasi) | Platform: {platform_label} | "
            "Audio: {stream_count}/{total_req} ({audio_gb:.2f} GB).\n"
            "Siap diinstal ke target Switch."
        ),
    },
}


def tr(lang: str, key: str, **kwargs) -> str:
    table = I18N.get(lang, I18N["EN"])
    template = table.get(key, I18N["EN"].get(key, key))
    return template.format(**kwargs) if kwargs else template


@dataclass
class ValidationResult:
    valid: bool = False
    status: str = "UNCHECKED"
    support_eligible: bool = False
    platform_key: str = "PCGAMES"
    platform_label: str = "PCGAMES / Retail"
    source_label: str = "Unknown"
    is_pirated: bool = False
    piracy_findings: List[str] = field(default_factory=list)
    mod_findings: List[str] = field(default_factory=list)
    exe_size: int = 0
    stream_count: int = 0
    audio_size_gb: float = 0.0
    needs_downgrade: bool = False
    message: str = ""
    color: str = "#94A3B8"


# ==============================================================================
# 2. ASSET & RESOURCE LOADER (MENDUKUNG PYTHON BIASA & PYINSTALLER .EXE)
# ==============================================================================
class AssetManager:
    def __init__(self):
        self.base_dirs = self._build_base_dirs()
        self.asset_search_dirs = []
        for d in self.base_dirs:
            self.asset_search_dirs.append(os.path.join(d, "assets"))
            self.asset_search_dirs.append(d)
        self._cache: Dict[Tuple[str, Tuple[int, int]], Optional[ctk.CTkImage]] = {}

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

        unique_dirs = []
        for d in dirs:
            if d and d not in unique_dirs:
                unique_dirs.append(d)
        return unique_dirs

    def load_icon(self, filename: str, size: Tuple[int, int] = (18, 18)) -> Optional[ctk.CTkImage]:
        key = (filename, size)
        if key in self._cache:
            return self._cache[key]

        if Image is None:
            self._cache[key] = None
            return None

        for directory in self.asset_search_dirs:
            path = os.path.join(directory, filename)
            if os.path.isfile(path):
                try:
                    img = Image.open(path).convert("RGBA")
                    ctk_img = ctk.CTkImage(light_image=img, dark_image=img, size=size)
                    self._cache[key] = ctk_img
                    return ctk_img
                except Exception:
                    pass

        self._cache[key] = None
        return None

    def find_window_icon(self) -> Optional[str]:
        for directory in self.asset_search_dirs:
            candidate = os.path.join(directory, "carlnx.ico" if os.name == "nt" else "carlnx.png")
            if os.path.isfile(candidate):
                return candidate
        return None

    def find_nro_source(self, nro_name: str, folder_name: str = "CarlNX") -> Optional[str]:
        # Prioritaskan folder .exe (saat --onedir/--onefile), lalu script/cwd & folder switch/
        search_roots: List[str] = []
        if getattr(sys, "frozen", False):
            exe_dir = os.path.dirname(os.path.abspath(sys.executable))
            if exe_dir:
                search_roots.append(exe_dir)
        for d in self.base_dirs:
            if d and d not in search_roots:
                search_roots.append(d)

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
        eax_path = None
        nvidia_path = None
        search_dirs = []
        for d in self.base_dirs:
            search_dirs.append(os.path.join(d, "assets"))
            search_dirs.append(os.path.normpath(os.path.join(d, "..", "..", "port", "linux", "platform", "splash_assets")))
        for sdir in search_dirs:
            if not eax_path:
                cand = os.path.join(sdir, "splash_eax.jpeg")
                if os.path.isfile(cand):
                    eax_path = cand
            if not nvidia_path:
                cand = os.path.join(sdir, "splash_nvidia_qr.jpeg")
                if os.path.isfile(cand):
                    nvidia_path = cand
        return eax_path, nvidia_path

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
def sha256_file(path: str) -> str:
    digest = hashlib.sha256()
    with open(path, "rb") as f:
        for buf in iter(lambda: f.read(AppConfig.COPY_CHUNK_BYTES), b""):
            digest.update(buf)
    return digest.hexdigest()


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
# 3. VALIDATOR FOLDER GAME, AUTO-DETECT, ANTI-BAJAKAN & FILTER MOD
# ==============================================================================
class GameValidator:
    @staticmethod
    def find_child_ci(parent_dir: str, target_name: str) -> Optional[str]:
        if not parent_dir or not os.path.isdir(parent_dir):
            return None
        target_lower = target_name.lower()
        try:
            for entry in os.listdir(parent_dir):
                if entry.lower() == target_lower:
                    return os.path.join(parent_dir, entry)
        except OSError:
            pass
        return None

    # Folder Steam di Linux: biasa, Flatpak, dan Snap
    LINUX_STEAM_FOLDERS = (
        "~/.steam/steam",
        "~/.local/share/Steam",
        "~/.var/app/com.valvesoftware.Steam/.local/share/Steam",
        "~/snap/steam/common/.local/share/Steam",
    )

    @staticmethod
    def _find_in_steam(steam_path: str) -> Optional[str]:
        vdf_path = os.path.join(steam_path, "steamapps", "libraryfolders.vdf")
        libraries = [steam_path]
        if os.path.exists(vdf_path):
            with open(vdf_path, "r", encoding="utf-8", errors="ignore") as f:
                libraries += re.findall(r'"path"\s+"([^"]+)"', f.read())
        for lib in libraries:
            candidate = os.path.join(
                lib.replace("\\\\", "\\"), "steamapps", "common", "Grand Theft Auto San Andreas"
            )
            if os.path.isdir(candidate):
                return candidate
        return None

    @staticmethod
    def auto_detect_install() -> Tuple[Optional[str], Optional[str]]:
        if sys.platform.startswith("linux"):
            for folder in GameValidator.LINUX_STEAM_FOLDERS:
                try:
                    candidate = GameValidator._find_in_steam(os.path.expanduser(folder))
                except OSError:
                    continue
                if candidate:
                    return candidate, "Steam"

        # 1. Steam via Registry + libraryfolders.vdf
        if winreg:
            try:
                key = winreg.OpenKey(winreg.HKEY_CURRENT_USER, r"Software\Valve\Steam")
                steam_path, _ = winreg.QueryValueEx(key, "SteamPath")
                candidate = GameValidator._find_in_steam(steam_path)
                if candidate:
                    return candidate, "Steam"
            except OSError:
                pass

        # 2. Rockstar Games Launcher via Registry / Default
        if winreg:
            try:
                key = winreg.OpenKey(
                    winreg.HKEY_LOCAL_MACHINE,
                    r"SOFTWARE\WOW6432Node\Rockstar Games\Grand Theft Auto San Andreas",
                )
                path, _ = winreg.QueryValueEx(key, "InstallFolder")
                if os.path.isdir(path):
                    return path, "Rockstar Launcher"
            except OSError:
                pass
        default_rgl = r"C:\Program Files\Rockstar Games\Grand Theft Auto San Andreas"
        if os.path.isdir(default_rgl):
            return default_rgl, "Rockstar Launcher"

        # 3. CD / Retail Default
        for path in (
            r"C:\Program Files (x86)\Rockstar Games\GTA San Andreas",
            r"C:\Program Files\Rockstar Games\GTA San Andreas",
        ):
            if os.path.isdir(path):
                return path, "PCGAMES / Retail"

        return None, None

    @staticmethod
    def detect_platform(game_dir: str) -> Tuple[str, str]:
        norm = game_dir.replace("\\", "/").lower()
        entries_lower = set()
        try:
            entries_lower = {e.lower() for e in os.listdir(game_dir)}
        except OSError:
            pass

        if (
            "steamapps/common" in norm
            or "steam_api.dll" in entries_lower
            or "installscript.vdf" in entries_lower
            or "testapp.exe" in entries_lower
        ):
            return "STEAM", "Steam"

        if (
            "rockstar games" in norm
            or "socialclub.dll" in entries_lower
            or "launcherpatcher.exe" in entries_lower
            or "playgtasa.exe" in entries_lower
        ):
            return "ROCKSTAR", "Rockstar Launcher"

        return "PCGAMES", "PCGAMES / Retail"

    @staticmethod
    def detect_source_and_piracy(game_dir: str) -> Tuple[bool, str, List[str]]:
        allowed_found = set()
        piracy_found = set()

        try:
            entries = os.listdir(game_dir)
        except OSError:
            return False, "Retail / Official / Manual Dump", []

        import re
        official_docs = {"readme.txt", "eula.txt", "license.txt", "install.txt"}

        def _has_kw(haystack: str, keyword: str) -> bool:
            return re.search(rf"(?<![a-z0-9]){re.escape(keyword)}(?![a-z0-9])", haystack) is not None

        for item in entries:
            lower = item.lower()
            full_path = os.path.join(game_dir, item)
            if not os.path.isfile(full_path):
                continue

            for allowed in AppConfig.ALLOWED_SOURCES:
                if _has_kw(lower, allowed):
                    allowed_found.add(allowed)

            for kw in AppConfig.PIRACY_KEYWORDS:
                if _has_kw(lower, kw):
                    piracy_found.add(f"file:{item} [{kw}]")

            if lower not in official_docs and lower.endswith((".txt", ".nfo", ".url", ".ini", ".md")):
                try:
                    if os.path.getsize(full_path) < 120 * 1024:
                        with open(full_path, "r", encoding="utf-8", errors="ignore") as f:
                            content = f.read().lower()
                        for allowed in AppConfig.ALLOWED_SOURCES:
                            if _has_kw(content, allowed):
                                allowed_found.add(allowed)
                        for kw in AppConfig.PIRACY_KEYWORDS:
                            if _has_kw(content, kw):
                                piracy_found.add(f"content:{item} [{kw}]")
                except OSError:
                    pass

        if piracy_found:
            findings = sorted(piracy_found)
            return True, f"Pirated / Repack ({', '.join(findings[:2])})", findings

        if allowed_found:
            return False, f"Whitelisted ({', '.join(sorted(allowed_found))})", []

        return False, "Retail / Official / Manual Dump", []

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
    def detect_mods_and_loader(cls, game_dir: str) -> List[str]:
        findings = []
        try:
            entries = os.listdir(game_dir)
        except OSError:
            return findings

        for item in entries:
            lower = item.lower()
            full = os.path.join(game_dir, item)

            if os.path.isdir(full) and lower in AppConfig.MOD_FOLDERS_EXACT:
                findings.append(f"dir:{item}")
            elif os.path.isfile(full):
                _, ext = os.path.splitext(lower)
                if lower in AppConfig.MOD_FILES_EXACT or ext in AppConfig.MOD_FILE_EXTENSIONS:
                    findings.append(f"file:{item}")
                elif any(hint in lower for hint in AppConfig.MOD_NAME_HINTS):
                    findings.append(f"hint:{item}")

        vorbis_hooked = cls.find_child_ci(game_dir, "vorbisHooked.dll")
        if vorbis_hooked and os.path.isfile(vorbis_hooked):
            findings.append("asi_loader:vorbisHooked.dll")

        vorbis_file = cls.find_child_ci(game_dir, "vorbisFile.dll")
        if vorbis_file and os.path.isfile(vorbis_file) and cls._is_asi_loader_vorbis(vorbis_file):
            findings.append("asi_loader:vorbisFile.dll(patched)")

        # Mod suara yang BankLkup.dat-nya ikut disesuaikan (yang tidak cocok sudah diblokir check_sound_banks)
        audio_dir = cls.find_child_ci(game_dir, "audio")
        sfx_dir = cls.find_child_ci(audio_dir, "SFX") if audio_dir else None
        genrl = cls.find_child_ci(sfx_dir, "GENRL") if sfx_dir else None
        if genrl and os.path.getsize(genrl) != AppConfig.V10_GENRL_BYTES:
            findings.append("modified:audio/SFX/GENRL")

        return findings

    @classmethod
    def check_audio_streams(cls, game_dir: str, lang: str = "EN") -> Tuple[bool, int, float, str]:
        audio_dir = cls.find_child_ci(game_dir, "audio")
        if not audio_dir or not os.path.isdir(audio_dir):
            return False, 0, 0.0, tr(lang, "aud_no_dir")

        streams_dir = cls.find_child_ci(audio_dir, "streams")
        sfx_dir = cls.find_child_ci(audio_dir, "SFX")
        if not streams_dir or not os.path.isdir(streams_dir) or not sfx_dir or not os.path.isdir(sfx_dir):
            return False, 0, 0.0, tr(lang, "aud_no_subdirs")

        try:
            stream_map = {
                f.lower(): os.path.join(streams_dir, f)
                for f in os.listdir(streams_dir)
                if os.path.isfile(os.path.join(streams_dir, f))
            }
        except OSError:
            return False, 0, 0.0, tr(lang, "aud_read_err")

        valid_streams = 0
        missing_streams = []
        corrupt_streams = []
        for s_name in AppConfig.REQUIRED_STREAMS:
            s_path = stream_map.get(s_name.lower())
            if not s_path:
                missing_streams.append(s_name)
            elif os.path.getsize(s_path) < AppConfig.MIN_STREAM_BYTES:
                corrupt_streams.append(s_name)
            else:
                valid_streams += 1

        total_audio_bytes = 0
        for root, _dirs, files in os.walk(audio_dir):
            for fname in files:
                try:
                    total_audio_bytes += os.path.getsize(os.path.join(root, fname))
                except OSError:
                    pass

        audio_gb = total_audio_bytes / (1024 ** 3)
        total_req = len(AppConfig.REQUIRED_STREAMS)

        if missing_streams:
            return (
                False,
                valid_streams,
                audio_gb,
                tr(
                    lang,
                    "aud_missing_streams",
                    missing=len(missing_streams),
                    total=total_req,
                    names=", ".join(missing_streams[:5]),
                ),
            )

        if corrupt_streams:
            return (
                False,
                valid_streams,
                audio_gb,
                tr(lang, "aud_corrupt_streams", names=", ".join(corrupt_streams[:5])),
            )

        if audio_gb < AppConfig.MIN_AUDIO_DIR_GB:
            return (
                False,
                valid_streams,
                audio_gb,
                tr(lang, "aud_rip_detected", audio_gb=audio_gb, min_gb=AppConfig.MIN_AUDIO_DIR_GB),
            )

        bank_error = cls.check_sound_banks(audio_dir, sfx_dir, lang=lang)
        if bank_error:
            return False, valid_streams, audio_gb, bank_error

        return True, valid_streams, audio_gb, "OK"

    @classmethod
    def check_sound_banks(cls, audio_dir: str, sfx_dir: str, lang: str = "EN") -> Optional[str]:
        """Pesan error jika CONFIG & SFX tidak cocok satu sama lain (di Switch: "pread failed" di menu utama)."""
        config_dir = cls.find_child_ci(audio_dir, "CONFIG") or ""
        try:
            for name, expected in AppConfig.AUDIO_CONFIG_SIZES.items():
                path = cls.find_child_ci(config_dir, name)
                if not path:
                    return tr(lang, "aud_missing_file", name=f"CONFIG/{name}")
                size = os.path.getsize(path)
                if size != expected:
                    return tr(lang, "aud_wrong_size", name=f"CONFIG/{name}", size=size, expected=expected)

            # Tiap bank di BankLkup.dat: nomor file SFX, 3 byte kosong, offset, ukuran data setelah header
            sfx_ends = [0] * len(AppConfig.SFX_FILES)
            with open(cls.find_child_ci(config_dir, "BankLkup.dat") or "", "rb") as f:
                for pak, offset, length in struct.iter_unpack("<B3xII", f.read()):
                    if pak < len(sfx_ends):
                        sfx_ends[pak] = max(sfx_ends[pak], offset + AppConfig.SFX_BANK_HEADER_BYTES + length)

            for name, expected in zip(AppConfig.SFX_FILES, sfx_ends):
                path = cls.find_child_ci(sfx_dir, name)
                if not path:
                    return tr(lang, "aud_missing_file", name=f"SFX/{name}")
                size = os.path.getsize(path)
                if size != expected:
                    return tr(lang, "aud_wrong_size", name=f"SFX/{name}", size=size, expected=expected)
        except OSError as exc:
            return str(exc)
        return None

    @classmethod
    def validate(cls, game_dir: str, lang: str = "EN") -> ValidationResult:
        res = ValidationResult()
        if not game_dir or not os.path.isdir(game_dir):
            res.message = tr(lang, "val_select_valid")
            return res

        res.platform_key, res.platform_label = cls.detect_platform(game_dir)
        res.is_pirated, res.source_label, res.piracy_findings = cls.detect_source_and_piracy(game_dir)

        # 1. Validasi struktur folder models
        models_dir = cls.find_child_ci(game_dir, "models")
        if not models_dir or not os.path.isdir(models_dir):
            res.status = "INVALID_STRUCTURE"
            res.color = "#EF4444"
            res.message = tr(lang, "val_no_models")
            return res

        # 2. Validasi executable v1.0
        exe_v10 = cls.find_child_ci(game_dir, "gta_sa.exe")
        exe_alt = cls.find_child_ci(game_dir, "gta-sa.exe")

        if not exe_v10 and exe_alt:
            res.status = "NEEDS_DOWNGRADE"
            res.needs_downgrade = True
            res.color = "#F59E0B"
            res.message = tr(lang, "val_alt_exe")
            return res

        if not exe_v10:
            res.status = "MISSING_EXE"
            res.color = "#EF4444"
            res.message = tr(lang, "val_no_exe")
            return res

        res.exe_size = os.path.getsize(exe_v10)
        if res.exe_size not in AppConfig.V10_EXE_SIZES:
            res.status = "NEEDS_DOWNGRADE"
            res.needs_downgrade = True
            res.color = "#F59E0B"
            piracy_note = tr(lang, "val_piracy_note") if res.is_pirated else ""
            res.message = tr(lang, "val_wrong_size", exe_size=res.exe_size, piracy_note=piracy_note)
            return res

        # 3. Validasi audio & 16 streams (cegah versi RIP)
        audio_ok, stream_count, audio_gb, audio_msg = cls.check_audio_streams(game_dir, lang=lang)
        res.stream_count = stream_count
        res.audio_size_gb = round(audio_gb, 2)
        if not audio_ok:
            res.status = "INVALID_AUDIO"
            res.color = "#EF4444"
            res.message = tr(lang, "val_bad_audio", audio_msg=audio_msg)
            return res

        # 4. Deteksi mod & ASI Loader
        res.mod_findings = cls.detect_mods_and_loader(game_dir)
        res.valid = True

        # 5. Status akhir (bajakan tetap bisa convert, tapi batal support)
        total_req = len(AppConfig.REQUIRED_STREAMS)
        if res.is_pirated and res.mod_findings:
            res.status = "PIRATED_DWYOR"
            res.support_eligible = False
            res.color = "#F97316"
            res.message = tr(
                lang,
                "val_pirated_dwyor",
                mod_count=len(res.mod_findings),
                stream_count=stream_count,
                total_req=total_req,
                audio_gb=audio_gb,
            )
        elif res.is_pirated:
            res.status = "PIRATED_NO_SUPPORT"
            res.support_eligible = False
            res.color = "#F97316"
            res.message = tr(
                lang,
                "val_pirated",
                source_label=res.source_label,
                stream_count=stream_count,
                total_req=total_req,
                audio_gb=audio_gb,
            )
        elif res.mod_findings:
            res.status = "DWYOR"
            res.support_eligible = False
            res.color = "#FACC15"
            res.message = tr(
                lang,
                "val_dwyor",
                mod_count=len(res.mod_findings),
                stream_count=stream_count,
                total_req=total_req,
                audio_gb=audio_gb,
            )
        else:
            res.status = "CLEAN"
            res.support_eligible = True
            res.color = "#22C55E"
            res.message = tr(
                lang,
                "val_clean",
                platform_label=res.platform_label,
                stream_count=stream_count,
                total_req=total_req,
                audio_gb=audio_gb,
            )

        return res


# ==============================================================================
# 4. GENERATOR LOG INSTALASI (FULL DUMP MANIFEST + SIGNATURE INTEGRITAS)
# ==============================================================================
class InstallLogWriter:
    @staticmethod
    def get_machine_hash() -> str:
        user = os.environ.get("USERNAME") or os.environ.get("USER") or "unknown_user"
        host = os.environ.get("COMPUTERNAME") or os.environ.get("HOSTNAME") or "unknown_host"
        raw = f"{user}@{host}".encode("utf-8")
        return hashlib.sha256(raw).hexdigest()[:12]

    @staticmethod
    def scan_full_dump_manifest(game_dir: str) -> Tuple[List[str], int]:
        """Membaca seluruh file di folder dump GTA SA (relatif path + ukuran byte)."""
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
        game_dir: str,
        profile_name: str,
        profile_cfg: dict,
        validation: ValidationResult,
        nro_copied: bool,
        mp3_copied: bool,
        copied_files_count: int,
        symbols_copied: bool = False,
        nro_official: bool = False,
        mods_version: Optional[str] = None,
    ) -> str:
        os.makedirs(target_dir, exist_ok=True)
        log_path = os.path.join(target_dir, "carlnx_install.log")

        now_utc = datetime.now(timezone.utc).strftime("%Y-%m-%d %H:%M:%S UTC")
        machine_hash = cls.get_machine_hash()
        mod_list = ", ".join(validation.mod_findings) if validation.mod_findings else "none"
        piracy_list = ", ".join(validation.piracy_findings) if validation.piracy_findings else "none"
        manifest_lines, dump_total_bytes = cls.scan_full_dump_manifest(game_dir)
        dump_total_gb = round(dump_total_bytes / (1024 ** 3), 2)

        body_lines = [
            f"installer_version={AppConfig.APP_VERSION}",
            f"timestamp={now_utc}",
            f"build_profile={profile_name}",
            f"target_nro={profile_cfg['nro_name']}",
            f"platform_detected={validation.platform_label}",
            f"source_label={validation.source_label}",
            f"validation_status={validation.status}",
            f"support_eligible={'YES' if validation.support_eligible else 'NO'}",
            f"piracy_flagged={'YES' if validation.is_pirated else 'NO'}",
            f"piracy_findings={piracy_list}",
            f"mod_findings={mod_list}",
            f"exe_size_bytes={validation.exe_size}",
            f"streams_verified={validation.stream_count}/{len(AppConfig.REQUIRED_STREAMS)}",
            f"audio_size_gb={validation.audio_size_gb}",
            f"total_dump_files={len(manifest_lines)}",
            f"total_dump_size_gb={dump_total_gb}",
            f"total_copied_files={copied_files_count}",
            f"nro_copied={nro_copied}",
            f"nro_official={nro_official}",
            f"mp3_copied={mp3_copied}",
            f"symbols_copied={symbols_copied}",
            f"carlnx_mods={mods_version or 'none'}",
            f"machine_id_hash={machine_hash}",
            "[DUMP_FILE_MANIFEST]",
            *manifest_lines,
        ]
        payload = "\n".join(body_lines).encode("utf-8")
        signature = hashlib.sha256(payload + AppConfig.LOG_SIGNING_SALT.encode("utf-8")).hexdigest()[:16]

        full_text = "\n".join(body_lines + [f"log_signature={signature}"]) + "\n"
        with open(log_path, "w", encoding="utf-8") as f:
            f.write(full_text)

        return log_path


# ==============================================================================
# 5. ANTARMUKA GUI (CUSTOMTKINTER)
# ==============================================================================
class CarlNXInstallerApp(ctk.CTk):
    def __init__(self):
        super().__init__()
        ctk.set_appearance_mode("dark")
        ctk.set_default_color_theme("green")

        self.assets = AssetManager()
        self.available_profiles = AppConfig.get_available_profiles()
        self.mods_dir = self.assets.find_mods_package()

        self.validation = ValidationResult()
        self.is_installing = False
        self.cancel_event = threading.Event()
        self.current_lang = "EN"
        self.lang_var = ctk.StringVar(value="EN")
        self._progress_i18n: Optional[Tuple[str, dict]] = ("prog_ready", {})
        self.profile_title_label: Optional[ctk.CTkLabel] = None

        default_profile = next(iter(self.available_profiles.keys()))
        self.selected_profile_var = ctk.StringVar(value=default_profile)
        self.game_dir_var = ctk.StringVar(value="")
        self.sdcard_dir_var = ctk.StringVar(value="")
        self.install_nro_var = ctk.BooleanVar(value=True)
        self.install_mods_var = ctk.BooleanVar(value=False)
        self.copy_mp3_var = ctk.BooleanVar(value=False)
        self.mp3_dir_var = ctk.StringVar(value="")

        self.platform_badges: Dict[str, ctk.CTkFrame] = {}
        self.platform_labels: Dict[str, ctk.CTkLabel] = {}

        self.geometry("830x830")
        self.minsize(760, 750)
        self.configure(fg_color="#0B0F0D")
        self.protocol("WM_DELETE_WINDOW", self._on_close_window)

        self._window_ico_path = self.assets.find_window_icon()
        if self._window_ico_path:
            self._apply_window_icon()
            # CustomTkinter schedules its default icon after 200ms on Windows; re-apply ours after 250ms
            self.after(250, self._apply_window_icon)

        self._build_ui()
        self._apply_language_ui()
        self._update_platform_badges(None)

    def _apply_window_icon(self):
        if not self._window_ico_path:
            return
        try:
            if os.name == "nt":
                self.iconbitmap(self._window_ico_path)
            else:
                self._window_icon_image = tkinter.PhotoImage(file=self._window_ico_path)
                self.iconphoto(True, self._window_icon_image)
        except Exception:
            pass

    def _t(self, key: str, **kwargs) -> str:
        return tr(self.current_lang, key, **kwargs)

    def _build_ui(self):
        self.grid_columnconfigure(0, weight=1)
        self.grid_rowconfigure(3, weight=1)

        # --- HEADER ---
        header = ctk.CTkFrame(
            self,
            corner_radius=14,
            fg_color="#111A15",
            border_width=1,
            border_color="#1F3B2A",
        )
        header.grid(row=0, column=0, padx=18, pady=(16, 8), sticky="ew")
        header.grid_columnconfigure(0, weight=1)

        top_row = ctk.CTkFrame(header, fg_color="transparent")
        top_row.grid(row=0, column=0, padx=16, pady=(14, 6), sticky="ew")
        top_row.grid_columnconfigure(0, weight=1)

        self.title_label = ctk.CTkLabel(
            top_row,
            text=f"CarlNX Installer {AppConfig.APP_VERSION} {AppConfig.APP_CHANNEL}",
            font=ctk.CTkFont(size=18, weight="bold"),
            text_color="#22C55E",
        )
        self.title_label.grid(row=0, column=0, sticky="w")

        self.badge_label = ctk.CTkLabel(
            top_row,
            text="Project Ganton",
            font=ctk.CTkFont(size=12, weight="bold"),
            text_color="#86EFAC",
            fg_color="#173022",
            corner_radius=8,
            padx=12,
            pady=5,
        )
        self.badge_label.grid(row=0, column=1, padx=(0, 8), sticky="e")

        # Tako: satu-satunya link donasi (Indonesia & Internasional: kartu, QRIS, e-wallet)
        self.tako_btn = ctk.CTkButton(
            top_row,
            text=self._t("btn_tako"),
            width=124,
            height=34,
            fg_color="#F59E0B",
            hover_color="#D97706",
            text_color="#FFFFFF",
            font=ctk.CTkFont(size=12, weight="bold"),
            corner_radius=8,
            command=lambda: webbrowser.open(AppConfig.TAKO_URL),
        )
        self.tako_btn.grid(row=0, column=2, padx=(0, 8), sticky="e")

        self.discord_icon = self.assets.load_icon("discord.png", size=(18, 18))
        self.discord_btn = ctk.CTkButton(
            top_row,
            text="Discord" if self.discord_icon else self._t("btn_discord_no_icon"),
            image=self.discord_icon,
            compound="left",
            width=118,
            height=34,
            fg_color="#5865F2",
            hover_color="#4752C4",
            font=ctk.CTkFont(size=12, weight="bold"),
            corner_radius=8,
            command=lambda: webbrowser.open(AppConfig.DISCORD_INVITE_URL),
        )
        self.discord_btn.grid(row=0, column=3, padx=(0, 8), sticky="e")

        self.lang_switch = ctk.CTkSegmentedButton(
            top_row,
            values=["EN", "ID"],
            variable=self.lang_var,
            command=self._on_language_changed,
            height=34,
            fg_color="#16231B",
            selected_color="#16A34A",
            selected_hover_color="#15803D",
            unselected_color="#16231B",
            unselected_hover_color="#1F3327",
            text_color="#F1F5F9",
            font=ctk.CTkFont(size=12, weight="bold"),
            corner_radius=8,
        )
        self.lang_switch.grid(row=0, column=4, sticky="e")

        profile_row = ctk.CTkFrame(header, fg_color="transparent")
        profile_row.grid(row=1, column=0, padx=16, pady=(4, 14), sticky="ew")

        if len(self.available_profiles) > 1:
            self.profile_title_label = ctk.CTkLabel(
                profile_row,
                text=self._t("lbl_build_profile"),
                font=ctk.CTkFont(size=12, weight="bold"),
                text_color="#CBD5E1",
            )
            self.profile_title_label.pack(side="left", padx=(0, 8))

            ctk.CTkOptionMenu(
                profile_row,
                values=list(self.available_profiles.keys()),
                variable=self.selected_profile_var,
                command=lambda _val: self._on_profile_changed(),
                fg_color="#18261E",
                button_color="#16A34A",
                button_hover_color="#15803D",
                text_color="#F1F5F9",
                width=205,
            ).pack(side="left", padx=(0, 12))

        self.profile_target_label = ctk.CTkLabel(
            profile_row,
            text="",
            font=ctk.CTkFont(size=12),
            text_color="#94A3B8",
        )
        self.profile_target_label.pack(side="left")

        # --- SECTION 1: FOLDER GTA SA PC ---
        game_card = ctk.CTkFrame(
            self,
            corner_radius=14,
            fg_color="#121715",
            border_width=1,
            border_color="#222E27",
        )
        game_card.grid(row=1, column=0, padx=18, pady=6, sticky="ew")
        game_card.grid_columnconfigure(1, weight=1)

        head1 = ctk.CTkFrame(game_card, fg_color="transparent")
        head1.grid(row=0, column=0, columnspan=4, padx=14, pady=(12, 6), sticky="ew")
        head1.grid_columnconfigure(0, weight=1)

        self.sec1_title_label = ctk.CTkLabel(
            head1,
            text=self._t("sec1_title"),
            font=ctk.CTkFont(size=13, weight="bold"),
            text_color="#E2E8F0",
        )
        self.sec1_title_label.grid(row=0, column=0, sticky="w")

        badge_strip = ctk.CTkFrame(head1, fg_color="transparent")
        badge_strip.grid(row=0, column=1, sticky="e")

        for key, meta in AppConfig.PLATFORM_META.items():
            pill = ctk.CTkFrame(
                badge_strip,
                corner_radius=8,
                fg_color="#161D19",
                border_width=1,
                border_color="#27322C",
            )
            pill.pack(side="left", padx=(6, 0))
            icon_img = self.assets.load_icon(meta["icon"], size=(14, 14))
            lbl = ctk.CTkLabel(
                pill,
                text=meta["label"],
                image=icon_img,
                compound="left",
                padx=8,
                pady=3,
                font=ctk.CTkFont(size=11, weight="bold"),
                text_color="#64748B",
            )
            lbl.pack()
            self.platform_badges[key] = pill
            self.platform_labels[key] = lbl

        self.path_label = ctk.CTkLabel(game_card, text=self._t("lbl_path"), text_color="#94A3B8")
        self.path_label.grid(row=1, column=0, padx=(14, 6), pady=(0, 10), sticky="w")
        self.game_entry = ctk.CTkEntry(
            game_card,
            textvariable=self.game_dir_var,
            placeholder_text=self._t("ph_game_dir"),
        )
        self.game_entry.grid(row=1, column=1, padx=4, pady=(0, 10), sticky="ew")
        self.game_entry.bind("<FocusOut>", lambda _e: self.validate_game_folder())
        self.game_entry.bind("<Return>", lambda _e: self.validate_game_folder())

        self.browse_game_btn = ctk.CTkButton(
            game_card,
            text=self._t("btn_browse"),
            width=92,
            fg_color="#16A34A",
            hover_color="#15803D",
            command=self._browse_game_dir,
        )
        self.browse_game_btn.grid(row=1, column=2, padx=6, pady=(0, 10))

        self.auto_detect_btn = ctk.CTkButton(
            game_card,
            text=self._t("btn_auto_detect"),
            width=105,
            fg_color="#1E293B",
            hover_color="#334155",
            command=self._auto_detect_game,
        )
        self.auto_detect_btn.grid(row=1, column=3, padx=(0, 14), pady=(0, 10))

        status_box = ctk.CTkFrame(
            game_card, fg_color="#0D120F", corner_radius=10, border_width=1, border_color="#1D2721"
        )
        status_box.grid(row=2, column=0, columnspan=4, padx=14, pady=(0, 14), sticky="ew")
        status_box.grid_columnconfigure(0, weight=1)

        self.status_label = ctk.CTkLabel(
            status_box,
            text=self._t("status_waiting"),
            font=ctk.CTkFont(size=12),
            text_color="#94A3B8",
            justify="left",
            anchor="w",
        )
        self.status_label.grid(row=0, column=0, padx=12, pady=10, sticky="ew")

        self.downgrade_btn = ctk.CTkButton(
            status_box,
            text=self._t("btn_downgrade"),
            width=200,
            height=30,
            fg_color="#B45309",
            hover_color="#92400E",
            font=ctk.CTkFont(size=11, weight="bold"),
            command=lambda: webbrowser.open(AppConfig.DOWNGRADE_TOOLS_URL),
        )
        self.downgrade_btn.grid(row=0, column=1, padx=(6, 12), pady=10)
        self.downgrade_btn.grid_remove()

        # --- SECTION 2: TARGET SD CARD & OPSI ---
        sd_card = ctk.CTkFrame(
            self,
            corner_radius=14,
            fg_color="#121715",
            border_width=1,
            border_color="#222E27",
        )
        sd_card.grid(row=2, column=0, padx=18, pady=6, sticky="ew")
        sd_card.grid_columnconfigure(1, weight=1)

        self.sec2_title_label = ctk.CTkLabel(
            sd_card,
            text=self._t("sec2_title"),
            font=ctk.CTkFont(size=13, weight="bold"),
            text_color="#E2E8F0",
        )
        self.sec2_title_label.grid(row=0, column=0, columnspan=3, padx=14, pady=(12, 6), sticky="w")

        self.target_label = ctk.CTkLabel(sd_card, text=self._t("lbl_target"), text_color="#94A3B8")
        self.target_label.grid(row=1, column=0, padx=(14, 6), pady=(0, 10), sticky="w")
        self.sd_entry = ctk.CTkEntry(
            sd_card,
            textvariable=self.sdcard_dir_var,
            placeholder_text=self._t("ph_sd_dir"),
        )
        self.sd_entry.grid(row=1, column=1, padx=4, pady=(0, 10), sticky="ew")
        self.sd_entry.bind("<FocusOut>", lambda _e: self._apply_profile_ui())
        self.sd_entry.bind("<Return>", lambda _e: self._apply_profile_ui())

        self.browse_sd_btn = ctk.CTkButton(
            sd_card,
            text=self._t("btn_browse"),
            width=92,
            fg_color="#16A34A",
            hover_color="#15803D",
            command=self._browse_sdcard_dir,
        )
        self.browse_sd_btn.grid(row=1, column=2, padx=(6, 14), pady=(0, 10))

        opts = ctk.CTkFrame(sd_card, fg_color="transparent")
        opts.grid(row=2, column=0, columnspan=3, padx=14, pady=(0, 14), sticky="ew")
        opts.grid_columnconfigure(1, weight=1)

        self.nro_checkbox = ctk.CTkCheckBox(
            opts,
            text="",
            variable=self.install_nro_var,
            fg_color="#16A34A",
            hover_color="#15803D",
        )
        self.nro_checkbox.grid(row=0, column=0, columnspan=3, pady=(0, 8), sticky="w")

        self.mods_checkbox = ctk.CTkCheckBox(
            opts,
            text="",
            variable=self.install_mods_var,
            fg_color="#B45309",
            hover_color="#92400E",
        )
        self.mods_checkbox.grid(row=1, column=0, columnspan=3, pady=(0, 8), sticky="w")

        self.mp3_checkbox = ctk.CTkCheckBox(
            opts,
            text=self._t("chk_copy_mp3"),
            variable=self.copy_mp3_var,
            fg_color="#16A34A",
            hover_color="#15803D",
        )
        self.mp3_checkbox.grid(row=2, column=0, padx=(0, 8), sticky="w")

        self.mp3_entry = ctk.CTkEntry(opts, textvariable=self.mp3_dir_var, placeholder_text=self._t("ph_mp3_dir"))
        self.mp3_entry.grid(row=2, column=1, padx=4, sticky="ew")
        self.browse_mp3_btn = ctk.CTkButton(
            opts,
            text=self._t("btn_select_mp3"),
            width=88,
            fg_color="#1E293B",
            hover_color="#334155",
            command=self._browse_mp3_dir,
        )
        self.browse_mp3_btn.grid(row=2, column=2, padx=(6, 0), sticky="e")

        # --- SECTION 3: LOG, PROGRESS BAR & INSTALL ---
        log_card = ctk.CTkFrame(
            self,
            corner_radius=14,
            fg_color="#121715",
            border_width=1,
            border_color="#222E27",
        )
        log_card.grid(row=3, column=0, padx=18, pady=(6, 16), sticky="nsew")
        log_card.grid_columnconfigure(0, weight=1)
        log_card.grid_rowconfigure(0, weight=1)

        self.log_box = ctk.CTkTextbox(
            log_card,
            height=120,
            font=ctk.CTkFont(family="Consolas" if os.name == "nt" else "monospace", size=11),
            fg_color="#0D120F",
            border_width=1,
            border_color="#1D2721",
        )
        self.log_box.grid(row=0, column=0, padx=14, pady=(12, 8), sticky="nsew")
        self.log_box.configure(state="disabled")

        self.progress_label = ctk.CTkLabel(
            log_card,
            text=self._t("prog_ready"),
            font=ctk.CTkFont(size=12),
            text_color="#CBD5E1",
            anchor="w",
        )
        self.progress_label.grid(row=1, column=0, padx=14, pady=(0, 4), sticky="ew")

        self.progress_bar = ctk.CTkProgressBar(
            log_card,
            height=12,
            progress_color="#22C55E",
            fg_color="#1B2620",
        )
        self.progress_bar.grid(row=2, column=0, padx=14, pady=(0, 12), sticky="ew")
        self.progress_bar.set(0)

        action_row = ctk.CTkFrame(log_card, fg_color="transparent")
        action_row.grid(row=3, column=0, padx=14, pady=(0, 14), sticky="ew")
        action_row.grid_columnconfigure(0, weight=1)

        self.install_btn = ctk.CTkButton(
            action_row,
            text=self._t("btn_install"),
            height=44,
            state="disabled",
            fg_color="#16A34A",
            hover_color="#15803D",
            font=ctk.CTkFont(size=14, weight="bold"),
            corner_radius=10,
            command=self._start_install_thread,
        )
        self.install_btn.grid(row=0, column=0, sticky="ew")

        self.cancel_btn = ctk.CTkButton(
            action_row,
            text=self._t("btn_cancel"),
            width=96,
            height=44,
            state="disabled",
            fg_color="#991B1B",
            hover_color="#7F1D1D",
            font=ctk.CTkFont(size=13, weight="bold"),
            corner_radius=10,
            command=self._request_cancel,
        )
        self.cancel_btn.grid(row=0, column=1, padx=(10, 0), sticky="e")

    # --- UI HELPERS ---
    def _on_language_changed(self, selected_lang: str):
        if selected_lang not in I18N:
            return
        self.current_lang = selected_lang
        self._apply_language_ui()

    def _apply_language_ui(self):
        self.tako_btn.configure(text=self._t("btn_tako"))
        if not self.discord_icon:
            self.discord_btn.configure(text=self._t("btn_discord_no_icon"))
        if self.profile_title_label is not None:
            self.profile_title_label.configure(text=self._t("lbl_build_profile"))

        self.sec1_title_label.configure(text=self._t("sec1_title"))
        self.path_label.configure(text=self._t("lbl_path"))
        self.game_entry.configure(placeholder_text=self._t("ph_game_dir"))
        self.browse_game_btn.configure(text=self._t("btn_browse"))
        self.auto_detect_btn.configure(text=self._t("btn_auto_detect"))
        self.downgrade_btn.configure(text=self._t("btn_downgrade"))

        self.sec2_title_label.configure(text=self._t("sec2_title"))
        self.target_label.configure(text=self._t("lbl_target"))
        self.sd_entry.configure(placeholder_text=self._t("ph_sd_dir"))
        self.browse_sd_btn.configure(text=self._t("btn_browse"))
        self.mp3_checkbox.configure(text=self._t("chk_copy_mp3"))
        self.mp3_entry.configure(placeholder_text=self._t("ph_mp3_dir"))
        self.browse_mp3_btn.configure(text=self._t("btn_select_mp3"))

        self.install_btn.configure(text=self._t("btn_install"))
        self.cancel_btn.configure(text=self._t("btn_cancel"))

        self._apply_profile_ui()

        if self._progress_i18n is not None:
            p_key, p_kwargs = self._progress_i18n
            self.progress_label.configure(text=self._t(p_key, **p_kwargs))

        if self.game_dir_var.get().strip() or self.validation.status != "UNCHECKED":
            self.validate_game_folder(log_warnings=False)
        else:
            self.status_label.configure(text=self._t("status_waiting"), text_color="#94A3B8")

    def _on_close_window(self):
        if self.is_installing:
            if not messagebox.askyesno(
                self._t("dlg_installing_title"),
                self._t("dlg_installing_msg"),
            ):
                return
            self.cancel_event.set()
        self.destroy()

    def _append_log(self, message: str):
        ts = datetime.now().strftime("%H:%M:%S")

        def _insert():
            self.log_box.configure(state="normal")
            self.log_box.insert("end", f"[{ts}] {message}\n")
            self.log_box.see("end")
            self.log_box.configure(state="disabled")

        self.after(0, _insert)

    def _update_progress(self, pct: float, text: str, i18n_state: Optional[Tuple[str, dict]] = None):
        self._progress_i18n = i18n_state
        self.progress_bar.set(max(0.0, min(1.0, pct)))
        self.progress_label.configure(text=text)

    def _update_progress_i18n(self, pct: float, key: str, **kwargs):
        self._update_progress(pct, self._t(key, **kwargs), i18n_state=(key, kwargs))

    def _get_profile_config(self) -> dict:
        return self.available_profiles.get(
            self.selected_profile_var.get(),
            next(iter(self.available_profiles.values())),
        )

    def _resolve_target_dir(self, sd_root: str, prof: dict) -> str:
        norm = os.path.normpath(sd_root)
        folder_name = prof["folder_name"]
        base_lower = os.path.basename(norm).lower()
        if base_lower == folder_name.lower():
            return norm
        if base_lower == "switch":
            return os.path.join(norm, folder_name)
        return os.path.join(norm, "switch", folder_name)

    def _apply_profile_ui(self):
        prof = self._get_profile_config()
        folder_name = prof["folder_name"]
        nro_name = prof["nro_name"]
        self.title(prof["window_title"])
        self.title_label.configure(text=prof["header_title"])
        self.badge_label.configure(text=prof["project_label"])
        self.nro_checkbox.configure(text=self._t("chk_copy_nro", nro=nro_name))

        mods_ok = bool(self.mods_dir and prof.get("symbols_name"))
        if not mods_ok:
            self.install_mods_var.set(False)
        self.mods_checkbox.configure(
            text=self._t("chk_mods_available" if mods_ok else "chk_mods_unavailable"),
            state="normal" if mods_ok else "disabled",
        )

        sd_root = self.sdcard_dir_var.get().strip().strip('"')
        if sd_root and os.path.isdir(sd_root):
            resolved = self._resolve_target_dir(sd_root, prof)
            self.profile_target_label.configure(text=self._t("lbl_output_target", path=resolved))
        else:
            self.profile_target_label.configure(
                text=self._t("lbl_default_target", folder=folder_name, nro=nro_name)
            )

    def _update_platform_badges(self, active_key: Optional[str]):
        for key, meta in AppConfig.PLATFORM_META.items():
            pill = self.platform_badges[key]
            lbl = self.platform_labels[key]
            if key == active_key:
                pill.configure(fg_color=meta["active_bg"], border_color=meta["active_border"])
                lbl.configure(text_color=meta["active_fg"])
            else:
                pill.configure(fg_color="#161D19", border_color="#27322C")
                lbl.configure(text_color="#64748B")

    def _on_profile_changed(self):
        self._apply_profile_ui()
        self._append_log(self._t("log_profile_changed", profile=self.selected_profile_var.get()))
        if self.game_dir_var.get().strip():
            self.validate_game_folder()

    def _ask_directory(self, title: str) -> str:
        """Dialog folder. Di Linux dialog milik desktop (kdialog/zenity) jika ada: dialog Tk tidak menampilkan SD Card."""
        program = None
        if sys.platform.startswith("linux"):
            names = ["zenity", "kdialog"]
            if "KDE" in os.environ.get("XDG_CURRENT_DESKTOP", "").upper():
                names.reverse()
            program = next(filter(None, map(shutil.which, names)), None)
        if not program:
            return filedialog.askdirectory(title=title)

        if os.path.basename(program) == "kdialog":
            command = [program, "--title", title, "--getexistingdirectory", os.path.expanduser("~")]
        else:
            command = [program, "--file-selection", "--directory", f"--title={title}"]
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
            return filedialog.askdirectory(title=title)
        return folder if dialog.returncode == 0 else ""

    def _browse_game_dir(self):
        folder = self._ask_directory(self._t("dlg_browse_game"))
        if folder:
            self.game_dir_var.set(folder)
            self.validate_game_folder()

    def _browse_sdcard_dir(self):
        folder = self._ask_directory(self._t("dlg_browse_sd"))
        if folder:
            self.sdcard_dir_var.set(folder)
            self._apply_profile_ui()
            self._append_log(self._t("log_target_set", folder=folder))

    def _browse_mp3_dir(self):
        folder = self._ask_directory(self._t("dlg_browse_mp3"))
        if folder:
            self.mp3_dir_var.set(folder)
            self.copy_mp3_var.set(True)

    def _auto_detect_game(self):
        found_path, source = GameValidator.auto_detect_install()
        if found_path:
            self.game_dir_var.set(found_path)
            self._append_log(self._t("log_autodetect_found", source=source, path=found_path))
            self.validate_game_folder()
        else:
            self._append_log(self._t("log_autodetect_miss"))

    def validate_game_folder(self, log_warnings: bool = True) -> bool:
        path = self.game_dir_var.get().strip().strip('"')
        self.game_dir_var.set(path)

        self.validation = GameValidator.validate(path, lang=self.current_lang)
        self._update_platform_badges(self.validation.platform_key if os.path.isdir(path) else None)

        self.status_label.configure(text=self.validation.message, text_color=self.validation.color)
        self.install_btn.configure(state="normal" if (self.validation.valid and not self.is_installing) else "disabled")

        if self.validation.needs_downgrade:
            self.downgrade_btn.grid()
        else:
            self.downgrade_btn.grid_remove()

        if log_warnings and self.validation.is_pirated:
            self._append_log(
                self._t("log_piracy_warn", findings=", ".join(self.validation.piracy_findings[:3]))
            )

        return self.validation.valid

    def _request_cancel(self):
        if self.is_installing and not self.cancel_event.is_set():
            self.cancel_event.set()
            self.cancel_btn.configure(state="disabled")
            self._append_log(self._t("log_cancel_req"))

    # --- PROSES INSTALASI FULL GAME + CHUNKED COPY + PROGRESS BAR ---
    def _start_install_thread(self):
        if self.is_installing:
            return
        if not self.validate_game_folder():
            return

        sd_root = self.sdcard_dir_var.get().strip().strip('"')
        if not sd_root or not os.path.isdir(sd_root):
            messagebox.showwarning(self._t("dlg_no_target_title"), self._t("dlg_no_target_msg"))
            return

        if self.copy_mp3_var.get():
            mp3_src = self.mp3_dir_var.get().strip().strip('"')
            if not mp3_src or not os.path.isdir(mp3_src):
                messagebox.showwarning(self._t("dlg_bad_mp3_title"), self._t("dlg_bad_mp3_msg"))
                return

        install_mods = self.install_mods_var.get()
        if install_mods and not messagebox.askyesno(
            self._t("dlg_mods_title"), self._t("dlg_mods_confirm"), icon="warning", default="no"
        ):
            return

        game_dir = self.game_dir_var.get().strip().strip('"')
        profile_name = self.selected_profile_var.get()
        prof = self._get_profile_config()
        install_nro = self.install_nro_var.get()
        copy_mp3 = self.copy_mp3_var.get()
        mp3_src_dir = self.mp3_dir_var.get().strip().strip('"')

        self.is_installing = True
        self.cancel_event.clear()
        self.install_btn.configure(state="disabled")
        self.cancel_btn.configure(state="normal")
        self._update_progress_i18n(0.0, "prog_preparing")
        threading.Thread(
            target=self._run_install_process,
            args=(sd_root, game_dir, profile_name, prof, install_nro, copy_mp3, mp3_src_dir, install_mods),
            daemon=True,
        ).start()

    def _copy_file_chunked(
        self,
        src_path: str,
        dst_path: str,
        bytes_done_before: int,
        total_bytes: int,
        start_time: float,
        last_ui_update: List[float],
        file_idx: int,
        total_files: int,
    ) -> int:
        os.makedirs(os.path.dirname(dst_path), exist_ok=True)
        fname = os.path.basename(src_path)
        copied_this_file = 0

        with open(src_path, "rb") as fsrc, open(dst_path, "wb") as fdst:
            while True:
                if self.cancel_event.is_set():
                    break
                buf = fsrc.read(AppConfig.COPY_CHUNK_BYTES)
                if not buf:
                    break
                fdst.write(buf)
                copied_this_file += len(buf)

                now = time.monotonic()
                if now - last_ui_update[0] >= 0.08:
                    last_ui_update[0] = now
                    total_done = bytes_done_before + copied_this_file
                    pct = total_done / max(total_bytes, 1)
                    elapsed = max(now - start_time, 0.01)
                    speed_mb = (total_done / (1024 ** 2)) / elapsed
                    done_gb = total_done / (1024 ** 3)
                    tot_gb = total_bytes / (1024 ** 3)
                    self.after(
                        0,
                        self._update_progress,
                        pct,
                        f"{pct * 100:5.1f}% | {done_gb:.2f}/{tot_gb:.2f} GB ({speed_mb:.1f} MB/s) | [{file_idx}/{total_files}] {fname}",
                    )

        if self.cancel_event.is_set():
            try:
                if os.path.exists(dst_path):
                    os.remove(dst_path)
            except OSError:
                pass
            return copied_this_file

        # Aman untuk SD Card FAT32/exFAT (abaikan jika OS menolak ubah metadata)
        try:
            shutil.copystat(src_path, dst_path)
        except OSError:
            pass

        return copied_this_file

    def _run_install_process(
        self,
        sd_root: str,
        game_dir: str,
        profile_name: str,
        prof: dict,
        install_nro: bool,
        copy_mp3: bool,
        mp3_src: str,
        install_mods: bool = False,
    ):
        try:
            target_dir = self._resolve_target_dir(sd_root, prof)
            os.makedirs(target_dir, exist_ok=True)

            self._append_log(
                self._t(
                    "log_install_start",
                    version=AppConfig.APP_VERSION,
                    profile=profile_name,
                    target_dir=target_dir,
                )
            )

            files_to_copy: List[Tuple[str, str]] = []

            # 1. File root wajib (stream.ini)
            for rf in AppConfig.ROOT_FILES_TO_COPY:
                rf_src = GameValidator.find_child_ci(game_dir, rf)
                if rf_src and os.path.isfile(rf_src):
                    files_to_copy.append((rf_src, os.path.join(target_dir, rf)))

            # 2. Folder game wajib (anim, audio, data, models, text — movies/ di-skip)
            for folder in AppConfig.FOLDERS_TO_COPY:
                f_src = GameValidator.find_child_ci(game_dir, folder)
                if f_src and os.path.isdir(f_src):
                    for root, _dirs, files in os.walk(f_src):
                        rel_root = os.path.relpath(root, f_src)
                        dst_root = (
                            os.path.join(target_dir, folder)
                            if rel_root == "."
                            else os.path.join(target_dir, folder, rel_root)
                        )
                        for fname in files:
                            files_to_copy.append((os.path.join(root, fname), os.path.join(dst_root, fname)))

            # 3. Binary .nro (jika ada & dicentang)
            nro_copied = False
            nro_official = False
            symbols_copied = False
            symbols_name = prof.get("symbols_name")
            # Pasangan yang akan ada di SD Card setelah instalasi (dari installer, atau yang sudah ada di sana)
            final_nro = os.path.join(target_dir, prof["nro_name"])
            final_symbols = os.path.join(target_dir, symbols_name) if symbols_name else None
            if install_nro:
                candidate_nro = self.assets.find_nro_source(prof["nro_name"], prof.get("folder_name", "CarlNX"))
                if candidate_nro:
                    files_to_copy.append((candidate_nro, final_nro))
                    final_nro = candidate_nro
                    nro_copied = True
                    official = AppConfig.RELEASE_SHA256.get(prof["nro_name"])
                    if official:
                        nro_official = sha256_file(candidate_nro) == official
                        self._append_log(
                            self._t(
                                "log_nro_release" if nro_official else "log_nro_other",
                                nro=prof["nro_name"],
                                version=AppConfig.APP_VERSION,
                            )
                        )
                    # Symbols harus dari build yang sama, jadi hanya diambil dari folder .nro itu sendiri
                    if symbols_name and final_symbols:
                        candidate_symbols = os.path.join(os.path.dirname(candidate_nro), symbols_name)
                        if os.path.isfile(candidate_symbols):
                            files_to_copy.append((candidate_symbols, final_symbols))
                            final_symbols = candidate_symbols
                            symbols_copied = True
                        else:
                            self._append_log(self._t("log_symbols_missing", name=symbols_name, nro=prof["nro_name"]))
                else:
                    self._append_log(self._t("log_nro_missing", nro=prof["nro_name"]))

            # 4b. CarlNX-Mods (opsional): dicek seluruhnya sebelum ada satu file pun yang disalin
            mods: Optional[ModPackage] = None
            if install_mods and self.mods_dir and symbols_name:
                try:
                    mods = ModPackage(self.mods_dir)
                    mods.verify_game(final_nro, final_symbols)
                    mod_copies, mod_kept = mods.plan_copy(target_dir)
                except ModPackageError as mod_exc:
                    reason = self._t(mod_exc.i18n_key, **mod_exc.kwargs)
                    self._append_log(self._t("log_aborted", reason=reason.replace("\n", " ")))
                    self.after(0, lambda: self._update_progress_i18n(0.0, "prog_cancelled"))
                    self.after(0, lambda r=reason: messagebox.showerror(self._t("dlg_mods_title"), r))
                    return
                files_to_copy.extend(mod_copies)
                self._append_log(self._t("log_mods_active", version=mods.version, count=len(mod_copies)))
                for kept_name in mod_kept:
                    self._append_log(self._t("log_mods_kept", name=kept_name))
            elif nro_copied and symbols_name and ModPackage.has_installed_plugins(target_dir):
                self._append_log(self._t("log_mods_old"))

            # 4. MP3 User Tracks (opsional — target resmi: <target_dir>/user/User Tracks)
            mp3_copied = False
            if copy_mp3:
                ut_dst = os.path.join(target_dir, "user", "User Tracks")
                for fname in os.listdir(mp3_src):
                    if fname.lower().endswith(".mp3"):
                        full_mp3 = os.path.join(mp3_src, fname)
                        if os.path.isfile(full_mp3):
                            files_to_copy.append((full_mp3, os.path.join(ut_dst, fname)))
                            mp3_copied = True

            # Hitung total ukuran & cek kapasitas kosong SD Card
            total_files = max(len(files_to_copy), 1)
            total_bytes = 0
            for s_file, _d_file in files_to_copy:
                try:
                    total_bytes += os.path.getsize(s_file)
                except OSError:
                    pass

            try:
                free_bytes = shutil.disk_usage(target_dir).free
                required_bytes = total_bytes + AppConfig.DISK_SAFETY_MARGIN_BYTES
                if free_bytes < required_bytes:
                    need_gb = required_bytes / (1024 ** 3)
                    avail_gb = free_bytes / (1024 ** 3)
                    msg = self._t("dlg_disk_full_msg", need_gb=need_gb, avail_gb=avail_gb)
                    self._append_log(self._t("log_aborted", reason=msg.replace("\n", " ")))
                    self.after(0, lambda: self._update_progress_i18n(0.0, "prog_disk_full"))
                    self.after(
                        0,
                        lambda ng=need_gb, ag=avail_gb: messagebox.showerror(
                            self._t("dlg_disk_full_title"),
                            self._t("dlg_disk_full_msg", need_gb=ng, avail_gb=ag),
                        ),
                    )
                    return
            except OSError:
                pass

            self._append_log(
                self._t(
                    "log_copy_summary",
                    total_files=total_files,
                    total_gb=total_bytes / (1024 ** 3),
                    folders=", ".join(AppConfig.FOLDERS_TO_COPY),
                )
            )

            bytes_done = 0
            start_time = time.monotonic()
            last_ui_update = [0.0]

            for idx, (s_file, d_file) in enumerate(files_to_copy, 1):
                if self.cancel_event.is_set():
                    break
                copied = self._copy_file_chunked(
                    src_path=s_file,
                    dst_path=d_file,
                    bytes_done_before=bytes_done,
                    total_bytes=total_bytes,
                    start_time=start_time,
                    last_ui_update=last_ui_update,
                    file_idx=idx,
                    total_files=total_files,
                )
                bytes_done += copied

            if self.cancel_event.is_set():
                self._append_log(self._t("log_cancelled_user"))
                self.after(0, lambda: self._update_progress_i18n(0.0, "prog_cancelled"))
                self.after(
                    0,
                    lambda: messagebox.showinfo(self._t("dlg_cancelled_title"), self._t("dlg_cancelled_msg")),
                )
                return

            if mods is not None:
                mods.make_user_folders(target_dir)

            # 5b. Auto-patch intro WM & Community QR ke salinan models/txd/loadscs.txd (khusus CarlNX)
            if patch_loadscs_txd is not None and prof.get("folder_name") == "CarlNX":
                eax_img, nv_img = self.assets.find_splash_assets()
                models_dst = GameValidator.find_child_ci(target_dir, "models")
                txd_dst = GameValidator.find_child_ci(models_dst, "txd") if models_dst else None
                loadscs_dst = GameValidator.find_child_ci(txd_dst, "loadscs.txd") if txd_dst else None
                if loadscs_dst and (eax_img or nv_img):
                    try:
                        ok_txd, _patched_tex, txd_msg = patch_loadscs_txd(loadscs_dst, eax_img, nv_img)
                        if ok_txd:
                            self._append_log(f"Info: Intro splash TXD updated ({txd_msg}).")
                        else:
                            self._append_log(f"Warning: Intro splash TXD skipped ({txd_msg}).")
                    except Exception as txd_exc:
                        self._append_log(f"Warning: Intro splash TXD patch failed: {txd_exc}")

            # 5. Wajib tulis carlnx_install.log (full dump manifest) + signature
            self.after(0, lambda: self._update_progress_i18n(0.99, "prog_manifest"))
            self._append_log(self._t("log_scan_manifest"))
            log_path = InstallLogWriter.write_log(
                target_dir=target_dir,
                game_dir=game_dir,
                profile_name=profile_name,
                profile_cfg=prof,
                validation=self.validation,
                nro_copied=nro_copied,
                mp3_copied=mp3_copied,
                copied_files_count=total_files,
                symbols_copied=symbols_copied,
                nro_official=nro_official,
                mods_version=mods.version if mods is not None else None,
            )

            elapsed_total = time.monotonic() - start_time
            self._append_log(self._t("log_saved", log_path=log_path, elapsed=elapsed_total))
            self.after(0, lambda: self._update_progress_i18n(1.0, "prog_done"))

            support_hint_key = prof.get("support_hint_key", "support_hint_standard")

            def _show_done_dialog():
                support_msg = (
                    self._t(support_hint_key)
                    if self.validation.support_eligible
                    else self._t("support_void_note")
                )
                if mods is not None:
                    support_msg += "\n" + self._t("mods_done_hint")
                messagebox.showinfo(
                    self._t("dlg_done_title"),
                    self._t(
                        "dlg_done_msg",
                        version=AppConfig.APP_VERSION,
                        total_files=total_files,
                        elapsed=elapsed_total,
                        target_dir=target_dir,
                        status=self.validation.status,
                        mods=mods.version if mods is not None else self._t("val_no"),
                        log_path=log_path,
                        support_msg=support_msg,
                    ),
                )

            self.after(0, _show_done_dialog)
        except Exception as exc:
            err_str = str(exc)
            self._append_log(self._t("log_error", err=err_str))
            self.after(0, lambda e=err_str: self._update_progress_i18n(0.0, "prog_failed", err=e))
            self.after(
                0,
                lambda e=err_str: messagebox.showerror(
                    self._t("dlg_fail_title"),
                    self._t("dlg_fail_msg", err=e),
                ),
            )
        finally:
            self.is_installing = False
            self.after(0, lambda: self.cancel_btn.configure(state="disabled"))
            self.after(0, lambda: self.install_btn.configure(state="normal" if self.validation.valid else "disabled"))


def _self_test_install(tmpdir: str) -> List[str]:
    """Menjalankan proses instalasi sungguhan di folder sementara: vanilla, dengan mod, dan paket mod yang ditolak."""
    global messagebox
    failed: List[str] = []

    def check(ok: bool, label: str) -> None:
        if not ok:
            failed.append(label)

    def put(root: str, path: str, data: bytes) -> str:
        full = os.path.join(root, *path.split("/"))
        os.makedirs(os.path.dirname(full), exist_ok=True)
        with open(full, "wb") as f:
            f.write(data)
        return full

    def tree(root: str) -> Dict[str, str]:
        return {
            os.path.relpath(os.path.join(cur, n), root).replace("\\", "/"): sha256_file(os.path.join(cur, n))
            for cur, _dirs, names in os.walk(root)
            for n in names
        }

    class SilentBox:
        errors = 0

        def showerror(self, *_args, **_kwargs):
            self.errors += 1

        def showinfo(self, *_args, **_kwargs):
            pass

    game = os.path.join(tmpdir, "e2e_game")
    for folder in AppConfig.FOLDERS_TO_COPY:
        put(game, f"{folder}/file.bin", folder.encode())
    put(game, "stream.ini", b"memory 13500\n")

    bundle = os.path.join(tmpdir, "e2e_bundle")
    nro = put(bundle, "gta_sa.nro", b"NRO0 v1.0.0")
    symbols = put(bundle, "gta_sa.elf.symbols.txt", b"# symbols v1.0.0\n")

    sd = os.path.join(tmpdir, "e2e_sd")
    put(sd, "switch/CarlNX/user/GTASAsf1.b", b"SAVE")
    put(sd, "switch/CarlNX/user/settings.ini", b"MINE")
    put(sd, "switch/CarlNX/gta_sa.nro", b"NRO0 old")
    user_files = {k: v for k, v in tree(sd).items() if "/user/" in k}

    package = os.path.join(tmpdir, "e2e_parent", "CarlNX-Mods_v1.0.0", "CarlNX-Mods_v1.0.0")
    content = {
        "switch/CarlNX-ASI/CarlNX-ASI.nro": b"NRO0 loader",
        "switch/CarlNX/modloader.asi": b"modloader",
        "switch/CarlNX/cleo.asi": b"cleo",
        "switch/CarlNX/modloader/modloader.ini": b"default ini",
    }
    entries = [{"path": p, "sha256": sha256_file(put(package, p, data))} for p, data in content.items()]
    manifest = {
        "schema_version": 1,
        "version": "1.0.0",
        "game": {"gta_sa.nro": sha256_file(nro), "gta_sa.elf.symbols.txt": sha256_file(symbols)},
        "files": entries,
    }

    def write_manifest(**changes) -> None:
        put(package, ModPackage.MANIFEST_NAME, json.dumps(dict(manifest, **changes)).encode("utf-8"))

    write_manifest()

    real_box, box = messagebox, SilentBox()
    messagebox = box
    app = CarlNXInstallerApp()
    try:
        app.withdraw()
        check(not app.install_mods_var.get(), "mods option is not OFF by default")
        app.mods_dir = None
        app._apply_profile_ui()
        check(app.mods_checkbox.cget("state") == "disabled", "mods option enabled without a package")

        app.assets.base_dirs = [os.path.join(tmpdir, "e2e_parent", "CarlNX_Installer")]
        app.mods_dir = app.assets.find_mods_package()
        check(app.mods_dir is not None and os.path.samefile(app.mods_dir, package), "mods package not found")
        app._apply_profile_ui()
        check(app.mods_checkbox.cget("state") == "normal", "mods option disabled with a package")

        app.assets.find_nro_source = lambda *_args: nro  # type: ignore[method-assign]
        app.validation = ValidationResult(valid=True, status="CLEAN", support_eligible=True)
        profile = "Standard (CarlNX)"

        def install(with_mods: bool) -> Dict[str, str]:
            app._run_install_process(
                sd, game, profile, AppConfig.BUILD_PROFILES[profile], True, False, "", with_mods
            )
            app.update()
            return tree(sd)

        # Paket yang ditolak tidak boleh mengubah apa pun di SD Card
        before = tree(sd)
        put(package, "switch/CarlNX/cleo.asi", b"damaged")
        check(install(True) == before and box.errors == 1, "damaged plugin was not refused")
        put(package, "switch/CarlNX/cleo.asi", content["switch/CarlNX/cleo.asi"])
        write_manifest(game={"gta_sa.nro": "0" * 64, "gta_sa.elf.symbols.txt": sha256_file(symbols)})
        check(install(True) == before and box.errors == 2, "package for another gta_sa.nro was not refused")
        write_manifest(game={"gta_sa.nro": sha256_file(nro), "gta_sa.elf.symbols.txt": "0" * 64})
        check(install(True) == before and box.errors == 3, "package for other symbols was not refused")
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

        # Tanpa mod, di atas instalasi lama
        after = install(False)
        check(box.errors == 3, "vanilla install failed")
        check(after.get("switch/CarlNX/gta_sa.nro") == sha256_file(nro), "gta_sa.nro not updated")
        check(after.get("switch/CarlNX/gta_sa.elf.symbols.txt") == sha256_file(symbols), "symbols not installed")
        check(all(f"switch/CarlNX/{f}/file.bin" in after for f in AppConfig.FOLDERS_TO_COPY), "game files missing")
        check(not any(p in after for p in content), "mod files installed without the option")

        # Dengan mod: modloader.ini milik user tetap, sisanya terpasang
        own_ini = put(sd, "switch/CarlNX/modloader/modloader.ini", b"my own ini")
        after = install(True)
        check(box.errors == 3, "install with mods failed")
        for entry in entries:
            if entry["path"].endswith("modloader.ini"):
                check(after.get(entry["path"]) == sha256_file(own_ini) != entry["sha256"], "user's modloader.ini replaced")
            else:
                check(after.get(entry["path"]) == entry["sha256"], f"not installed: {entry['path']}")
        check(os.path.isdir(os.path.join(sd, "switch", "CarlNX", "cleo")), "cleo folder not made")
        check({k: v for k, v in after.items() if "/user/" in k} == user_files, "user/ was changed")
        with open(os.path.join(sd, "switch", "CarlNX", "carlnx_install.log"), encoding="utf-8") as f:
            log_text = f.read()
        check("\ncarlnx_mods=1.0.0\n" in log_text and "\nsymbols_copied=True\n" in log_text, "log lacks mods/symbols")
        install(False)
        check(tr("EN", "log_mods_old") in app.log_box.get("1.0", "end"), "no warning about older plugins")
    finally:
        messagebox = real_box
        app.destroy()

    return failed


def _self_test_sound_banks(tmpdir: str) -> List[str]:
    """Cek CONFIG & SFX: salinan yang cocok lolos, yang terpotong, tertukar, atau hilang ditolak dengan nama filenya."""
    failed: List[str] = []
    audio = os.path.join(tmpdir, "banks_audio")
    config, sfx = os.path.join(audio, "CONFIG"), os.path.join(audio, "SFX")
    os.makedirs(config)
    os.makedirs(sfx)

    def put(path: str, size: int, data: bytes = b"") -> None:
        with open(path, "wb") as f:
            f.write(data.ljust(size, b"\x00"))

    def expect(label: str, name: Optional[str]) -> None:
        for lang in I18N:
            error = GameValidator.check_sound_banks(audio, sfx, lang=lang)
            if (error is None) != (name is None) or (name and name not in str(error)):
                failed.append(f"{label} ({lang}): {error!r}")

    pak_count = len(AppConfig.SFX_FILES)
    bank_count = AppConfig.AUDIO_CONFIG_SIZES["BankLkup.dat"] // 12
    bank_bytes = AppConfig.SFX_BANK_HEADER_BYTES + 100
    lookup = b"".join(struct.pack("<B3xII", i % pak_count, i // pak_count * bank_bytes, 100) for i in range(bank_count))
    sfx_sizes = {
        name: len(range(pak, bank_count, pak_count)) * bank_bytes for pak, name in enumerate(AppConfig.SFX_FILES)
    }

    def reset() -> None:
        for name, size in AppConfig.AUDIO_CONFIG_SIZES.items():
            put(os.path.join(config, name), size, lookup if name == "BankLkup.dat" else b"")
        for name, size in sfx_sizes.items():
            put(os.path.join(sfx, name), size)

    reset()
    expect("matching sound banks refused", None)
    put(os.path.join(sfx, "GENRL"), sfx_sizes["GENRL"] - 1)
    expect("short GENRL accepted", "SFX/GENRL")
    put(os.path.join(sfx, "GENRL"), sfx_sizes["GENRL"] + 1)
    expect("another copy's GENRL accepted", "SFX/GENRL")
    os.remove(os.path.join(sfx, "GENRL"))
    expect("missing GENRL accepted", "SFX/GENRL")
    reset()
    put(os.path.join(config, "BankLkup.dat"), 4644, lookup[:4644])
    expect("short BankLkup.dat accepted", "CONFIG/BankLkup.dat")
    os.remove(os.path.join(config, "BankLkup.dat"))
    expect("missing BankLkup.dat accepted", "CONFIG/BankLkup.dat")
    return failed


def _run_self_test(out_path: str) -> int:
    import tempfile

    report: Dict[str, object] = {
        "ok": False,
        "app_version": AppConfig.APP_VERSION,
        "frozen": bool(getattr(sys, "frozen", False)),
        "executable": sys.executable,
        "ssl_excluded": False,
        "_ssl_excluded": False,
        "icons_loaded": {},
        "window_icon": None,
        "splash_assets": [],
        "language_toggle_ok": False,
        "webbrowser_ok": False,
        "log_signing_ok": False,
        "log_signature": "",
        "txd_patch_ok": False,
        "txd_patched_names": [],
        "nro_lookup_ok": False,
        "sound_bank_check_ok": False,
        "install_and_mods_ok": False,
        "errors": [],
    }
    errors: List[str] = report["errors"]  # type: ignore[assignment]

    try:
        import ssl  # noqa: F401
        report["ssl_excluded"] = False
    except ImportError:
        report["ssl_excluded"] = True

    try:
        import _ssl  # noqa: F401
        report["_ssl_excluded"] = False
    except ImportError:
        report["_ssl_excluded"] = True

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
    report["bundled_game_files"] = game_files
    if game_files:
        errors.append(f"game files are bundled: {game_files}")

    app: Optional[CarlNXInstallerApp] = None
    try:
        app = CarlNXInstallerApp()
        app.withdraw()
        app.update_idletasks()

        app._on_language_changed("ID")
        id_btn = app.install_btn.cget("text")
        app._on_language_changed("EN")
        en_btn = app.install_btn.cget("text")
        report["language_toggle_ok"] = (id_btn != en_btn and bool(id_btn) and bool(en_btn))
        if not report["language_toggle_ok"]:
            errors.append(f"language toggle check failed: id={id_btn!r}, en={en_btn!r}")

        icon_results = {}
        for icon_name in ("discord.png", "steam.png", "pcgames.png", "rockstar.png"):
            icon_results[icon_name] = app.assets.load_icon(icon_name, size=(16, 16)) is not None
        report["icons_loaded"] = icon_results
        if not all(icon_results.values()):
            errors.append(f"missing PNG icons: {icon_results}")

        win_ico = app.assets.find_window_icon()
        report["window_icon"] = win_ico
        if not win_ico or not os.path.isfile(win_ico):
            errors.append("window icon not found by AssetManager")

        eax_img, nv_img = app.assets.find_splash_assets()
        report["splash_assets"] = [eax_img, nv_img]
        if not (eax_img and nv_img and os.path.isfile(eax_img) and os.path.isfile(nv_img)):
            errors.append("splash_eax.jpeg or splash_nvidia_qr.jpeg not found by AssetManager")
        app.update_idletasks()
    except Exception as exc:
        errors.append(f"UI init/asset check failed: {exc}")
    finally:
        if app is not None:
            try:
                app.destroy()
            except Exception:
                pass

    try:
        browser = webbrowser.get()
        report["webbrowser_ok"] = browser is not None
    except Exception as exc:
        errors.append(f"webbrowser.get() failed: {exc}")

    with tempfile.TemporaryDirectory(prefix="carlnx_selftest_") as tmpdir:
        try:
            game_dir = os.path.join(tmpdir, "game")
            target_dir = os.path.join(tmpdir, "sd", "switch", "CarlNX")
            os.makedirs(os.path.join(game_dir, "models"), exist_ok=True)
            with open(os.path.join(game_dir, "stream.ini"), "w", encoding="utf-8") as f:
                f.write("memory 13500\n")

            dummy_val = ValidationResult(
                valid=True,
                status="CLEAN",
                support_eligible=True,
                platform_key="PCGAMES",
                platform_label="PCGAMES / Retail",
                source_label="Retail / Official / Manual Dump",
                exe_size=14383616,
                stream_count=16,
                audio_size_gb=3.20,
            )
            prof_cfg = AppConfig.BUILD_PROFILES["Standard (CarlNX)"]
            log_path = InstallLogWriter.write_log(
                target_dir=target_dir,
                game_dir=game_dir,
                profile_name="Standard (CarlNX)",
                profile_cfg=prof_cfg,
                validation=dummy_val,
                nro_copied=False,
                mp3_copied=False,
                copied_files_count=1,
            )
            with open(log_path, "r", encoding="utf-8") as f:
                log_text = f.read()
            sig_match = re.search(r"^log_signature=([0-9a-f]{16})$", log_text, re.MULTILINE)
            if sig_match:
                report["log_signing_ok"] = True
                report["log_signature"] = sig_match.group(1)
            else:
                errors.append("InstallLogWriter output missing valid 16-hex log_signature")
        except Exception as exc:
            errors.append(f"InstallLogWriter test failed: {exc}")

        try:
            if patch_loadscs_txd is None:
                raise RuntimeError("patch_loadscs_txd is None")
            eax_img, nv_img = report["splash_assets"]  # type: ignore[misc]
            if not (eax_img and nv_img):
                raise RuntimeError("splash assets unavailable for TXD patch test")

            def _make_tex_chunk(name: bytes) -> bytes:
                st = struct.pack("<II", 9, 0x02) + name.ljust(32, b"\x00") + (b"\x00" * 48)
                st_chunk = struct.pack("<III", 0x0001, len(st), 0x1803FFFF) + st
                return struct.pack("<III", 0x0015, len(st_chunk), 0x1803FFFF) + st_chunk

            txd_payload = _make_tex_chunk(b"eax") + _make_tex_chunk(b"nvidia")
            txd_bytes = struct.pack("<III", 0x0016, len(txd_payload), 0x1803FFFF) + txd_payload
            txd_file = os.path.join(tmpdir, "loadscs.txd")
            with open(txd_file, "wb") as f:
                f.write(txd_bytes)

            ok_txd, patched_names, txd_msg = patch_loadscs_txd(txd_file, eax_img, nv_img)
            report["txd_patch_ok"] = bool(ok_txd and "eax" in patched_names and "nvidia" in patched_names)
            report["txd_patched_names"] = patched_names
            if not report["txd_patch_ok"]:
                errors.append(f"patch_loadscs_txd test failed: ok={ok_txd}, names={patched_names}, msg={txd_msg}")
        except Exception as exc:
            errors.append(f"TXD patcher test failed: {exc}")

        try:
            nro_rel = os.path.join(tmpdir, "bundle_root", "switch", "CarlNX", "gta_sa.nro")
            os.makedirs(os.path.dirname(nro_rel), exist_ok=True)
            with open(nro_rel, "wb") as f:
                f.write(b"NRO0")
            sub_dir = os.path.join(tmpdir, "bundle_root", f"CarlNX_Installer_{AppConfig.APP_VERSION}")
            os.makedirs(sub_dir, exist_ok=True)
            am = AssetManager()
            am.base_dirs = [sub_dir]
            found_nro = am.find_nro_source("gta_sa.nro", "CarlNX")
            report["nro_lookup_ok"] = (
                found_nro is not None and os.path.normcase(os.path.abspath(found_nro)) == os.path.normcase(os.path.abspath(nro_rel))
            )
            if not report["nro_lookup_ok"]:
                errors.append(f"find_nro_source relative lookup mismatch: got={found_nro!r}, expected={nro_rel!r}")
            os.remove(nro_rel)
            nro_zip = os.path.join(tmpdir, "bundle_root", "gta_sa.nro")
            with open(nro_zip, "wb") as f:
                f.write(b"NRO0")
            am.base_dirs = [os.path.join(sub_dir, "nested")]
            os.makedirs(am.base_dirs[0])
            found_nro = am.find_nro_source("gta_sa.nro", "CarlNX")
            if found_nro is None or not os.path.samefile(found_nro, nro_zip):
                report["nro_lookup_ok"] = False
                errors.append(f"find_nro_source missed the release zip's gta_sa.nro: got={found_nro!r}")
        except Exception as exc:
            errors.append(f"find_nro_source test failed: {exc}")

        try:
            bank_errors = _self_test_sound_banks(tmpdir)
            report["sound_bank_check_ok"] = not bank_errors
            errors.extend(f"sound bank test: {e}" for e in bank_errors)
        except Exception as exc:
            errors.append(f"sound bank test failed: {type(exc).__name__}: {exc}")

        try:
            install_errors = _self_test_install(tmpdir)
            report["install_and_mods_ok"] = not install_errors
            errors.extend(f"install test: {e}" for e in install_errors)
        except Exception as exc:
            errors.append(f"install test failed: {type(exc).__name__}: {exc}")

    report["ok"] = len(errors) == 0
    out_dir = os.path.dirname(os.path.abspath(out_path))
    if out_dir:
        os.makedirs(out_dir, exist_ok=True)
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
    app = CarlNXInstallerApp()
    app.mainloop()