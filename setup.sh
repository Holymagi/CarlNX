#!/usr/bin/env bash
# ==============================================================================
# CarlNX v0.3.0 BETA (Root Source Repo) - GTA: San Andreas PC -> Switch Setup
# Hanya menerima instalasi GTA: San Andreas PC ORIGINAL / CLEAN (Tanpa Mod /
# Bukan GTA Extreme Indonesia / Tanpa CLEO / Tanpa ModLoader).
# ==============================================================================
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
CYAN='\033[0;36m'
NC='\033[0m'

echo -e "${CYAN}==============================================================${NC}"
echo -e "${CYAN}  CarlNX v0.3.0 BETA - Nintendo Switch Setup & Validator      ${NC}"
echo -e "${CYAN}==============================================================${NC}"
echo ""

# Cari hasil build gta_sa.nro (prioritas: release/v0.3.0 -> release/v0.2.0 -> build/switch -> root)
NRO_FILE=""
if [[ -f "${ROOT_DIR}/release/v0.3.0/gta_sa.nro" ]]; then
    NRO_FILE="${ROOT_DIR}/release/v0.3.0/gta_sa.nro"
elif [[ -f "${ROOT_DIR}/release/v0.2.0/gta_sa.nro" ]]; then
    NRO_FILE="${ROOT_DIR}/release/v0.2.0/gta_sa.nro"
elif [[ -f "${ROOT_DIR}/build/switch/gta_sa.nro" ]]; then
    NRO_FILE="${ROOT_DIR}/build/switch/gta_sa.nro"
elif [[ -f "${ROOT_DIR}/gta_sa.nro" ]]; then
    NRO_FILE="${ROOT_DIR}/gta_sa.nro"
fi

if [[ -z "${NRO_FILE}" ]]; then
    echo -e "${RED}[ERROR] Binary gta_sa.nro belum ditemukan!${NC}"
    echo "Jika Anda clone dari source repo, silakan build terlebih dahulu:"
    echo "  cmake -S port/linux -B build/switch -DCMAKE_TOOLCHAIN_FILE=port/linux/cmake/aarch64-none-elf-switch.cmake -DGTASA_PORT_AUDIO=openal -DGTASA_PORT_USERTRACKS=drmp3"
    echo "  cmake --build build/switch --target gta_sa_nro -j\$(nproc)"
    echo "Atau gunakan paket rilis siap pakai di folder release/v0.3.0/."
    exit 1
fi

echo -e "Menggunakan NRO: ${GREEN}${NRO_FILE}${NC}"
echo ""

SRC_DIR="${1:-}"
OUT_ROOT="${2:-}"

if [[ -z "${SRC_DIR}" ]]; then
    echo "Masukkan path folder instalasi GTA: San Andreas PC (CLEAN / Tanpa Mod):"
    read -r -p "> " SRC_DIR
fi

SRC_DIR="${SRC_DIR%\"}"
SRC_DIR="${SRC_DIR#\"}"
SRC_DIR="${SRC_DIR%\'}"
SRC_DIR="${SRC_DIR#\'}"

if [[ ! -d "${SRC_DIR}" ]]; then
    echo -e "${RED}[ERROR] Folder tidak ditemukan: ${SRC_DIR}${NC}"
    exit 1
fi

if [[ -z "${OUT_ROOT}" ]]; then
    echo ""
    echo "Masukkan folder tujuan / root SD Card (tekan ENTER untuk default: ${ROOT_DIR}/SDCARD_READY):"
    read -r -p "> " OUT_ROOT
    if [[ -z "${OUT_ROOT}" ]]; then
        OUT_ROOT="${ROOT_DIR}/SDCARD_READY"
    fi
fi

OUT_ROOT="${OUT_ROOT%\"}"
OUT_ROOT="${OUT_ROOT#\"}"
OUT_ROOT="${OUT_ROOT%\'}"
OUT_ROOT="${OUT_ROOT#\'}"

find_ci() {
    local rel="$1"
    find "${SRC_DIR}" -maxdepth 3 -ipath "${SRC_DIR}/${rel}" -print -quit 2>/dev/null || true
}

echo ""
echo -e "${CYAN}[1/3] Memeriksa kelengkapan file utama GTA: San Andreas PC...${NC}"

MISSING=()
for req in "models/gta3.img" "data/gta.dat" "data/script/main.scm" "anim/ped.ifp" "text/american.gxt"; do
    if [[ -z "$(find_ci "${req}")" ]]; then
        MISSING+=("${req}")
    fi
done

if (( ${#MISSING[@]} > 0 )); then
    echo -e "${RED}[GAGAL] Folder ini bukan instalasi GTA: San Andreas PC yang lengkap!${NC}"
    echo "File wajib yang tidak ditemukan:"
    for m in "${MISSING[@]}"; do
        echo "  - ${m}"
    done
    exit 1
fi

echo -e "${CYAN}[2/3] Memeriksa keaslian file (Deteksi Mod / GTA Extreme Indo / CLEO)...${NC}"

MODS_FOUND=()

for mod_dir in "cleo" "modloader" "moonloader" "scripts" "plugins" "samp" "mta" "enbseries"; do
    hit="$(find "${SRC_DIR}" -maxdepth 2 -type d -iname "${mod_dir}" -print -quit 2>/dev/null || true)"
    if [[ -n "${hit}" ]]; then
        MODS_FOUND+=("Folder mod: $(basename "${hit}")/")
    fi
done

while IFS= read -r -d '' f; do
    MODS_FOUND+=("File mod: $(basename "${f}")")
done < <(find "${SRC_DIR}" -maxdepth 2 -type f \( \
    -iname "*.asi" -o \
    -iname "vorbishooked.dll" -o \
    -iname "modloader.log" -o \
    -iname "cleo.log" -o \
    -iname "d3d9.dll" -o \
    -iname "dxgi.dll" -o \
    -iname "samp.dll" -o \
    -iname "samp.exe" -o \
    -iname "*extreme*indo*" -o \
    -iname "*gta*extreme*" -o \
    -iname "*gtaind*" \
\) -print0 2>/dev/null)

MAIN_SCM_PATH="$(find_ci "data/script/main.scm")"
if [[ -n "${MAIN_SCM_PATH}" ]]; then
    SCM_SIZE=$(wc -c < "${MAIN_SCM_PATH}" | tr -d ' ')
    if (( SCM_SIZE < 2900000 || SCM_SIZE > 3200000 )); then
        MODS_FOUND+=("data/script/main.scm terdeteksi sudah dimodifikasi (ukuran ${SCM_SIZE} bytes, bukan vanilla ~3.07 MB)")
    fi
fi

if (( ${#MODS_FOUND[@]} > 0 )); then
    echo -e "${RED}==============================================================${NC}"
    echo -e "${RED}  [DITOLAK] TERDETEKSI MOD / GTA EXTREME INDONESIA!           ${NC}"
    echo -e "${RED}==============================================================${NC}"
    echo "CarlNX hanya mendukung file GTA: San Andreas PC yang 100% CLEAN (Vanilla/Original)."
    echo "Mod PC (CLEO, ModLoader, .asi, d3d9, atau paket GTA Extreme Indonesia)"
    echo "akan menyebabkan crash, tekstur rusak, atau error script di Nintendo Switch."
    echo ""
    echo "Komponen non-vanilla yang terdeteksi:"
    for item in "${MODS_FOUND[@]}"; do
        echo -e "  ${YELLOW}* ${item}${NC}"
    done
    echo ""
    echo "Solusi: Gunakan instalasi GTA: San Andreas PC v1.0 yang masih bersih (clean/unmodded)."
    exit 1
fi

echo -e "${GREEN}[OK] Instalasi GTA: San Andreas terverifikasi CLEAN (bebas mod).${NC}"

if [[ -z "$(find_ci "audio/streams")" || -z "$(find_ci "audio/sfx")" ]]; then
    echo -e "${YELLOW}[PERINGATAN] Folder audio/SFX atau audio/STREAMS tidak lengkap (versi RIP).${NC}"
    echo -e "${YELLOW}             Game tetap bisa jalan, tapi suara SFX/Radio tidak akan lengkap.${NC}"
fi

DEST_CARLNX="${OUT_ROOT%/}/switch/CarlNX"
echo ""
echo -e "${CYAN}[3/3] Menyalin file game bersih & CarlNX ke: ${DEST_CARLNX}${NC}"

mkdir -p "${DEST_CARLNX}/user/User Tracks"

cp -f "${NRO_FILE}" "${DEST_CARLNX}/gta_sa.nro"
[[ -f "${ROOT_DIR}/port/switch/icon.jpg" ]] && cp -f "${ROOT_DIR}/port/switch/icon.jpg" "${DEST_CARLNX}/icon.jpg"
[[ -f "${ROOT_DIR}/README-CarlNX.md" ]] && cp -f "${ROOT_DIR}/README-CarlNX.md" "${DEST_CARLNX}/README.md"
[[ -f "${ROOT_DIR}/LICENSE-CarlNX.md" ]] && cp -f "${ROOT_DIR}/LICENSE-CarlNX.md" "${DEST_CARLNX}/LICENSE-CarlNX.md"

for folder in "anim" "audio" "data" "models" "movies" "text"; do
    src_sub="$(find "${SRC_DIR}" -maxdepth 1 -type d -iname "${folder}" -print -quit 2>/dev/null || true)"
    if [[ -n "${src_sub}" ]]; then
        target_name="$(echo "${folder}" | tr '[:upper:]' '[:lower:]')"
        echo "  -> Menyalin ${target_name}/ ..."
        mkdir -p "${DEST_CARLNX}/${target_name}"
        cp -rf "${src_sub}/." "${DEST_CARLNX}/${target_name}/"
    fi
done

find "${DEST_CARLNX}" -type f \( -iname "thumbs.db" -o -iname ".ds_store" -o -iname "desktop.ini" -o -iname "*.asi" -o -iname "*.dll" -o -iname "*.exe" \) -delete 2>/dev/null || true

echo ""
echo -e "${GREEN}==============================================================${NC}"
echo -e "${GREEN}  SELESAI! Paket CarlNX siap dipasang ke Nintendo Switch.     ${NC}"
echo -e "${GREEN}==============================================================${NC}"
echo "Lokasi hasil konversi:"
echo "  ${OUT_ROOT%/}/switch/CarlNX/"
echo ""
echo "Langkah terakhir untuk pemula:"
echo "  1. Salin folder 'switch' dari '${OUT_ROOT%/}' ke root microSD Switch Anda"
echo "     (sehingga menjadi sdmc:/switch/CarlNX/gta_sa.nro)."
echo "  2. (Opsional) Taruh lagu .mp3/.ogg/.wav di sdmc:/switch/CarlNX/user/User Tracks/"
echo "  3. Di Nintendo Switch, buka hbmenu lewat TITLE TAKEOVER"
echo "     (TAHAN tombol R sambil membuka game apa saja di HOME Menu), lalu jalankan CarlNX!"
