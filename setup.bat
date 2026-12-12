@echo off
setlocal EnableExtensions EnableDelayedExpansion
cd /d "%~dp0"
title CarlNX v0.3.0 BETA - GTA San Andreas PC to Switch Setup

set "ROOT_DIR=%~dp0"
if "!ROOT_DIR:~-1!"=="\" set "ROOT_DIR=!ROOT_DIR:~0,-1!"

echo ==============================================================
echo   CarlNX v0.3.0 BETA - Nintendo Switch Setup ^& Validator
echo ==============================================================
echo.

:: Urutan deteksi NRO: release\v0.3.0 -> release\v0.2.0 -> build\switch -> root
set "NRO_FILE="
if not defined NRO_FILE if exist "%~dp0release\v0.3.0\gta_sa.nro" set "NRO_FILE=%~dp0release\v0.3.0\gta_sa.nro"
if not defined NRO_FILE if exist "%~dp0release\v0.2.0\gta_sa.nro" set "NRO_FILE=%~dp0release\v0.2.0\gta_sa.nro"
if not defined NRO_FILE if exist "%~dp0build\switch\gta_sa.nro" set "NRO_FILE=%~dp0build\switch\gta_sa.nro"
if not defined NRO_FILE if exist "%~dp0gta_sa.nro" set "NRO_FILE=%~dp0gta_sa.nro"

if not defined NRO_FILE goto :err_no_nro

echo Menggunakan NRO: "!NRO_FILE!"
echo.

set "SRC_DIR=%~1"
set "OUT_ROOT=%~2"

if not defined SRC_DIR (
    echo Masukkan lokasi folder GTA: San Andreas PC Anda ^(CLEAN / Tanpa Mod^)
    echo ^(Tips: Anda bisa drag ^& drop folder GTA San Andreas ke jendela ini lalu tekan ENTER^):
    set /p "SRC_DIR=> "
)

if defined SRC_DIR set "SRC_DIR=!SRC_DIR:"=!"
if not defined SRC_DIR goto :err_no_src
if "!SRC_DIR:~-1!"=="\" set "SRC_DIR=!SRC_DIR:~0,-1!"

if not exist "!SRC_DIR!\" goto :err_no_src

if not defined OUT_ROOT (
    echo.
    echo Masukkan drive SD Card ^(misal E:\^) atau tekan ENTER untuk simpan ke:
    echo   "!ROOT_DIR!\SDCARD_READY"
    set /p "OUT_ROOT=> "
)
if defined OUT_ROOT set "OUT_ROOT=!OUT_ROOT:"=!"
if not defined OUT_ROOT set "OUT_ROOT=!ROOT_DIR!\SDCARD_READY"
if "!OUT_ROOT:~-1!"=="\" set "OUT_ROOT=!OUT_ROOT:~0,-1!"

echo.
echo [1/3] Memeriksa kelengkapan file utama GTA: San Andreas PC...

set "MISSING=0"
for %%F in (
    "models\gta3.img"
    "data\gta.dat"
    "data\script\main.scm"
    "anim\ped.ifp"
    "text\american.gxt"
) do (
    if not exist "!SRC_DIR!\%%~F" (
        echo   [HILANG] %%~F
        set "MISSING=1"
    )
)

if "!MISSING!"=="1" goto :err_incomplete

echo [2/3] Memeriksa keaslian file ^(Deteksi Mod / GTA Extreme Indo / CLEO^)...

set "MOD_DETECTED=0"

for %%D in (cleo modloader moonloader scripts plugins SAMP MTA ENBSeries) do (
    if exist "!SRC_DIR!\%%D\" (
        echo   [MOD TERDETEKSI] Folder: %%D\
        set "MOD_DETECTED=1"
    )
)

if exist "!SRC_DIR!\*.asi" (
    for %%A in ("!SRC_DIR!\*.asi") do (
        echo   [MOD TERDETEKSI] Plugin ASI: %%~nxA
        set "MOD_DETECTED=1"
    )
)

for %%M in (
    "vorbisHooked.dll"
    "modloader.log"
    "cleo.log"
    "d3d9.dll"
    "dxgi.dll"
    "samp.dll"
    "samp.exe"
    "*extreme*indo*"
    "*gta*extreme*"
    "*gtaind*"
) do (
    if exist "!SRC_DIR!\%%~M" (
        for %%H in ("!SRC_DIR!\%%~M") do (
            echo   [MOD TERDETEKSI] File non-vanilla: %%~nxH
            set "MOD_DETECTED=1"
        )
    )
)

for %%S in ("!SRC_DIR!\data\script\main.scm") do (
    set "SCM_SIZE=%%~zS"
    if !SCM_SIZE! LSS 2900000 (
        echo   [MOD TERDETEKSI] data\script\main.scm bukan original ^(ukuran !SCM_SIZE! bytes^)
        set "MOD_DETECTED=1"
    )
    if !SCM_SIZE! GTR 3200000 (
        echo   [MOD TERDETEKSI] data\script\main.scm bukan original ^(ukuran !SCM_SIZE! bytes^)
        set "MOD_DETECTED=1"
    )
)

if "!MOD_DETECTED!"=="1" goto :err_modded

echo [OK] Instalasi GTA: San Andreas terverifikasi CLEAN ^(bebas mod^).

if not exist "!SRC_DIR!\audio\STREAMS\" (
    echo [PERINGATAN] Folder audio\STREAMS tidak ditemukan ^(versi RIP^). Radio mungkin bisu.
)
if not exist "!SRC_DIR!\audio\SFX\" (
    echo [PERINGATAN] Folder audio\SFX tidak ditemukan ^(versi RIP^). Efek suara mungkin bisu.
)

set "DEST_CARLNX=!OUT_ROOT!\switch\CarlNX"
echo.
echo [3/3] Menyalin file game bersih ^& CarlNX ke:
echo   "!DEST_CARLNX!"
echo Mohon tunggu ^(penyalinan ~4.7 GB memakan waktu beberapa menit^)...
echo.

if not exist "!DEST_CARLNX!\user\User Tracks\" mkdir "!DEST_CARLNX!\user\User Tracks"

copy /Y "!NRO_FILE!" "!DEST_CARLNX!\gta_sa.nro" >nul
if errorlevel 1 goto :err_copy

if exist "%~dp0port\switch\icon.jpg" (
    copy /Y "%~dp0port\switch\icon.jpg" "!DEST_CARLNX!\icon.jpg" >nul
) else if exist "%~dp0release\v0.3.0\icon.jpg" (
    copy /Y "%~dp0release\v0.3.0\icon.jpg" "!DEST_CARLNX!\icon.jpg" >nul
) else if exist "%~dp0release\v0.2.0\icon.jpg" (
    copy /Y "%~dp0release\v0.2.0\icon.jpg" "!DEST_CARLNX!\icon.jpg" >nul
)
if exist "%~dp0README-CarlNX.md" copy /Y "%~dp0README-CarlNX.md" "!DEST_CARLNX!\README.md" >nul
if exist "%~dp0LICENSE-CarlNX.md" copy /Y "%~dp0LICENSE-CarlNX.md" "!DEST_CARLNX!\LICENSE-CarlNX.md" >nul

for %%G in (anim audio data models movies text) do (
    if exist "!SRC_DIR!\%%G\" (
        echo   -^> Menyalin folder %%G\ ...
        robocopy "!SRC_DIR!\%%G" "!DEST_CARLNX!\%%G" /E /XF *.exe *.dll *.asi Thumbs.db desktop.ini .DS_Store /NFL /NDL /NJH /NJS /NC /NS /NP >nul
        if !ERRORLEVEL! GEQ 8 (
            echo [ERROR] Gagal menyalin folder %%G ^(robocopy code !ERRORLEVEL!^). Pastikan ruang disk cukup.
            pause
            exit /b 1
        )
    )
)

echo.
echo ==============================================================
echo   SELESAI! Paket CarlNX siap dipasang ke Nintendo Switch.
echo ==============================================================
echo Lokasi hasil siap pakai:
echo   "!DEST_CARLNX!"
echo.
echo Langkah terakhir untuk pemula:
echo   1. Jika belum langsung ke SD Card, salin folder "switch" dari:
echo      "!OUT_ROOT!"
echo      ke root microSD Nintendo Switch Anda ^(menjadi sdmc:/switch/CarlNX/gta_sa.nro^).
echo   2. ^(Opsional^) Taruh lagu .mp3 / .ogg / .wav di:
echo      sdmc:/switch/CarlNX/user/User Tracks/
echo   3. Di Nintendo Switch, buka hbmenu lewat TITLE TAKEOVER
echo      ^(TAHAN tombol R sambil membuka game apa saja di HOME Menu^), lalu jalankan CarlNX!
echo.
pause
exit /b 0

:err_no_nro
echo [ERROR] Binary gta_sa.nro belum ditemukan!
echo Script sudah mengecek lokasi berikut:
echo   1. "%~dp0release\v0.3.0\gta_sa.nro"
echo   2. "%~dp0build\switch\gta_sa.nro"
echo   3. "%~dp0gta_sa.nro"
echo.
pause
exit /b 1

:err_no_src
echo.
echo [ERROR] Folder GTA San Andreas tidak ditemukan: "!SRC_DIR!"
echo.
pause
exit /b 1

:err_incomplete
echo.
echo [GAGAL] Folder tersebut bukan instalasi GTA: San Andreas PC yang lengkap!
echo Pastikan Anda memilih folder utama GTA San Andreas ^(yang berisi models, data, anim, audio, text^).
echo.
pause
exit /b 1

:err_modded
echo.
echo ==============================================================
echo   [DITOLAK] TERDETEKSI MOD / GTA EXTREME INDONESIA!
echo ==============================================================
echo CarlNX hanya mendukung GTA: San Andreas PC yang 100%% CLEAN ^(Vanilla/Original^).
echo Instalasi dengan CLEO, ModLoader, file .asi, d3d9.dll, atau paket modifikasi
echo seperti GTA Extreme Indonesia AKAN CRASH di Nintendo Switch.
echo.
echo Solusi: Gunakan instalasi GTA: San Andreas PC v1.0 yang masih bersih ^(tanpa mod^).
echo.
pause
exit /b 1

:err_copy
echo.
echo [ERROR] Gagal menyalin gta_sa.nro ke "!DEST_CARLNX!".
echo.
pause
exit /b 1
