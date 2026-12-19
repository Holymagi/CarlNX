<div align="center">

<img src="https://files.catbox.moe/51ed1x.jpeg" alt="CarlNX Logo" width="420">

<h1>CarlNX (Project Ganton)</h1>

<p>
  <a href="README.md">🇬🇧 English</a> • <b>🇮🇩 Bahasa Indonesia</b>
</p>

<p>
  <b>Port Native Open-Source Nintendo Switch (HorizonOS / ARM64) untuk Grand Theft Auto: San Andreas (PC v1.0)</b><br>
  Dibangun dengan C++98 / C11 (<code>libnx</code>), <code>OpenGL ES 3.2 (Mesa)</code>, dan <code>OpenAL Soft</code> — berbasis dekompilasi <i>matching</i> <a href="https://github.com/Almamu/sa_modern">Almamu/sa_modern</a>.
</p>

<p>
  <a href="https://github.com/Holymagi/CarlNX/releases">
    <img src="https://img.shields.io/badge/Release-v0.6.0%20BETA-brightgreen?style=for-the-badge&logo=github" alt="v0.6.0 BETA">
  </a>
  <a href="LICENSE">
    <img src="https://img.shields.io/badge/License-GPL--3.0--or--later-orange?style=for-the-badge&logo=gnu" alt="GPL-3.0-or-later">
  </a>
  <img src="https://img.shields.io/badge/Platform-Nintendo%20Switch-E60012?style=for-the-badge&logo=nintendoswitch&logoColor=white" alt="Nintendo Switch">
  <img src="https://img.shields.io/badge/Policy-100%25%20Gratis%20%7C%20BYOA-blue?style=for-the-badge" alt="Gratis & BYOA">
  <a href="https://discord.gg/zmZqHVWUhZ">
    <img src="https://img.shields.io/badge/Discord-Gabung%20Komunitas-5865F2?style=for-the-badge&logo=discord&logoColor=white" alt="Discord">
  </a>
</p>

<p>
  <a href="#-unduh--instalasi">Unduh & Instalasi</a> •
  <a href="#-status-terkini-v060-beta">Status</a> •
  <a href="#-arsitektur--kompilasi-dari-source">Build dari Source</a> •
  <a href="#-faq-dukungan-mod">FAQ Mod</a> •
  <a href="#-info-antivirus--checksum-sha-256">SHA-256</a> •
  <a href="#-roadmap">Roadmap</a> •
  <a href="#-komunitas--kredit">Kredit</a> •
  <a href="#-lisensi">Lisensi</a>
</p>

</div>

---

> [!WARNING]
> **Disclaimer, Kebijakan BYOA & Anti-Pembajakan**
> - **100% GRATIS, Non-Komersial & Open-Source (`GPL-3.0-or-later`):** Jangan pernah membayar untuk CarlNX atau mendistribusikannya lewat *paywall*/*shortlink*.
> - **Murni BYOA (Bring Your Own Assets):** Nol aset game berhak cipta milik Rockstar Games / Take-Two Interactive, *executable*, paket `.nsp`, atau `prod.keys` yang disimpan di repositori ini maupun di GitHub Releases. Kamu wajib menggunakan file **GTA: San Andreas PC v1.0** legal milikmu sendiri.
> - **Cakupan Bantuan:** Bantuan *troubleshooting* hanya diberikan untuk instalasi PC v1.0 bersih yang terverifikasi. Salinan bajakan atau yang dimodifikasi berat bersifat **DWYOR** (*Do With Your Own Risk*).
> - *"NX"* merujuk murni pada **Nintendo Switch** (nama kode konsol Nintendo) dan tidak berafiliasi dengan pihak lain mana pun.

> [!IMPORTANT]
> **Wajib Title Takeover:** Selalu tahan **`R`** saat membuka game Switch yang terpasang untuk masuk ke Homebrew Menu dengan akses **Full RAM**. **Applet Mode (Album) TIDAK didukung.**

---

## ✨ Sorotan Utama (`v0.6.0 BETA`)
- **Rombakan Menu Debug, Cheat & Skin Changer 2-Kolom (`L3 + R3`):** Overlay *master-detail* baru dengan pratinjau dunia/skin langsung, cakupan `CCheat` native terkategori (`PLAYER`, `CHARACTER`, `WANTED`, `WEAPONS`, `VEHICLES`, `WORLD`, `PED / TRAFFIC`, `TELEPORT`, `AUDIO`, `SETTINGS`), **Ped Spawner & Safe Player Skin Changer** (wajib slot `RESTORE CJ` & pelindung *crash*), serta penyimpanan preferensi permanen ke `settings.ini`.
- **Radio Jalan Kaki ("Walkman Mode") & Penguatan User Tracks:** Dengarkan stasiun radio mana pun atau MP3 User Tracks saat berjalan kaki lewat tab **`AUDIO`** di Debug Menu tanpa menambah sumber OpenAL ekstra atau merusak *ambience* interior. Dilengkapi carryover stasiun masuk/keluar kendaraan (fallback `RS_POLICE_BAND`), *guard* skip siap-dekode (Debug Menu & tombol skip kendaraan), serta perbaikan bug `GetBeatInfo` penyebab *cap* FPS/crash User Tracks dan *edge case* decoder audio.
- **Navigasi Layar Sentuh (Touchscreen) Handheld Native:** Input sentuh C11 `libnx` (`hidGetTouchScreenStates()`) melalui `CarlNXTouch.cpp` untuk menu Pause/Utama (tap & slider), Peta Pause (geser pan, cubit 2 jari *pinch-zoom*, tahan lama *waypoint*), Debug Menu (tab, aksi 2x tap, geser gulir, ubah nilai), dan *skip* intro. Dinonaktifkan penuh saat gameplay normal & mode Docked, serta kursor panah mouse PC disembunyikan di Switch.
- **Perbaikan Kritis Heap Corruption Render-Queue:** Memperbaiki *memory overwrite* langka di `ES2Shader::Select()` ketika shader baru memasukkan 1.316 byte konstanta PC ke ruang reservasi lama Android 1.024 byte—kini diamankan menjadi 2.048 byte dengan pertumbuhan queue dinamis dan pencatatan pengaman `[RenderQueue] OVERRUN` (teruji lolos **soak test 3 jam 43 menit di Switch Handheld asli** tanpa *crash*/*overrun* dengan 459 lagu User Tracks di 51–60 FPS).
- **Panduan NRO-to-NSP Forwarder Lokal & Kebersihan Repo:** Menambahkan panduan ringkas, legal-safe, lokal murni *bring-your-own-keys* ([`docs/nro-to-nsp-forwarder.md`](docs/nro-to-nsp-forwarder.md)) serta menghapus biner lama `release/v0.3.0/gta_sa.nro` dari pelacakan git.
- **Fondasi Teruji (`v0.5.0` Dipertahankan):** Fix audio interior sunyi, konfigurasi OpenAL `alsoft.ini`, *deadzone* radial 2D + toggle layout `MODERN`/`PS2 CLASSIC`, telemetri FPS & resolusi **SaltyNX / Status Monitor** native C11, **58–60 FPS** Handheld (OC tipis) / **46–52 FPS rata-rata** (*stock*), HD Rumble, dan ikon Switch **Kenney CC0**.

---

## 📊 Status Terkini (`v0.6.0 BETA`)

| Komponen | Status | Keterangan |
| :--- | :---: | :--- |
| **Boot & Tampilan** | ✅ | Boot bersih via Title Takeover; auto-skala **720p Handheld / 1080p Docked**; splash intro RenderWare native |
| **In-Game / Free Roam** | ✅ | `cdstream` (`pread` + mutex) stabil; *heap overrun* uniform shader render-queue tuntas; 58–60 FPS (OC tipis) / 46–52 FPS rata-rata (*stock*) |
| **Audio (SFX, Dialog & Radio)** | ✅ | **OpenAL Soft 1.21.1** + **Vorbis** memakai folder `audio/` PC v1.0 asli; *stall* interior sunyi teratasi |
| **Walkman Mode (Radio Jalan Kaki)** | ✅ | Memakai ulang stream radio native saat jalan kaki (tab `AUDIO` di Debug Menu), *yield* interior, carryover mobil & simpan di `settings.ini` |
| **User Track Player** | ✅ | `.mp3` (`dr_mp3` + *seek table*), `.ogg`, `.wav` di `user/User Tracks/`; *guard* skip cepat & fix FPS/crash `GetBeatInfo` |
| **Touchscreen Handheld** | ✅ | Sentuh native C11 `libnx` untuk menu Pause/Utama, Peta (pan/pinch/waypoint) & Debug Menu; kursor PC disembunyikan; no-op di gameplay & Docked |
| **Menu Debug, Cheat & Skin** | ✅ | Tekan **`L3 + R3`** — menu 2-kolom *master-detail*, paket `CCheat` lengkap, **Ped Spawner & Safe Skin Changer** (`RESTORE CJ`), nol beban FPS saat tertutup |
| **Simpan / Muat & Timpa** | ✅ | Penyimpanan atomik `sdmc:/` — seluruh **8 slot PC v1.0** (`GTASAsf1..8.b`) & `settings.ini` |
| **Kontrol, Tempur & Getar** | ✅ | Deadzone radial 2D, toggle **`MODERN` / `PS2 CLASSIC`**, trigger analog `ZL`/`ZR`, HD Rumble, ikon Switch & senjata *scope* |
| **SaltyNX / Status Monitor** | ✅ | Live FPS & resolusi (`720p`/`1080p`) di Status Monitor / Ultrahand langsung dari `gta_sa.nro` (butuh SaltyNX ≥ 0.7.0) |
| **PC GUI Installer (`v0.5.0`)** | ✅ | Kompatibel dengan `v0.6.0 BETA`; installer Windows `--onedir` `.zip` dwibahasa **EN / ID** (`19.13 MiB`), metadata PE, cek PC v1.0 & 16 stream (`>= 2.4 GB`), patcher BYOA `loadscs.txd` |
| **Efek Visual PS2** | ✅ | Paket aset murni opsional (`timecyc.dat`, `SEABED.IPL`, `effects.fxp`, `effectsPC.txd`) — nol penurunan FPS |
| **Mod Manual & GXT** | ✅ | Mod timpa file langsung (`gta3.img`, tekstur, data, paket bahasa `.gxt`) didukung |
| **CLEO & ModLoader (`.asi`)** | ❌ | Belum didukung di Switch (**CLEO `.cs`** ditargetkan di **`v1.0.0-RC1`** setelah *vanilla feature freeze*; ModLoader riset jangka panjang) |
| **Logger Diagnostik & Keluar** | ✅ | `user/carlnx.log` aman-crash (rotasi `carlnx.prev.log`) & keluar bersih ke `hbmenu` / HOME Menu *(rombak penuh error/crash di `v0.7.0`)* |
| **Video Intro / Cutscene** | ⏸️ | Dilewati secara *default* (dijadwalkan perbaikan khusus di **`v0.7.0`**) |

---

## 🚀 Unduh & Instalasi

### Persyaratan
- Nintendo Switch dengan **Atmosphere CFW**
- File game asli **GTA: San Andreas PC v1.0** (termasuk seluruh 16 file `audio/streams`, `>= 2.4 GB`)
- **Penyimpanan Disarankan:** microSD **rating A2** berformat **FAT32** untuk kecepatan baca acak *streaming* optimal dan stabilitas HorizonOS
- *(Opsional)* **SaltyNX ≥ 0.7.0** + Status Monitor Overlay / Ultrahand untuk live FPS & resolusi (berjalan langsung dari `gta_sa.nro`)
- Rilis resmi hanya mendistribusikan **`.nro`** (bebas versi firmware, tanpa kunci *keygen*). Jika ingin pintasan HOME Menu, ikuti panduan lokal murni *bring-your-own-keys* di [`docs/nro-to-nsp-forwarder.md`](docs/nro-to-nsp-forwarder.md).

### Opsi 1: PC GUI Installer (Disarankan — Windows)
1. Unduh **`CarlNX_v0.6.0_BETA.zip`** dari [**GitHub Releases**](https://github.com/Holymagi/CarlNX/releases) dan [**`CarlNX_Installer_v0.5.0_win64.zip`**](https://github.com/Holymagi/CarlNX/releases/tag/v0.5.0-beta) dari rilis `v0.5.0-beta`, lalu ekstrak keduanya.
   - *`v0.6.0 BETA` adalah rilis khusus `.nro`:* installer `v0.5.0` tetap kompatibel penuh untuk pemasangan baru. **Sudah memakai `v0.5.0`?** Cukup timpa `sdmc:/switch/CarlNX/gta_sa.nro` dengan yang baru; tidak perlu instal ulang.
   - *Penting:* Biarkan folder `_internal/` tetap berada di sebelah `CarlNX_Installer.exe` (jangan memindahkan file `.exe` sendirian).
2. Jalankan **`CarlNX_Installer.exe`** (mendukung tombol ganti bahasa **EN / ID**; otomatis mendeteksi `gta_sa.nro` jika diletakkan di sebelah folder atau di `switch/CarlNX/`).
3. Pilih folder asli **GTA: San Andreas PC v1.0** dan folder tujuan SD Switch (`sdmc:/switch/CarlNX/`).
   - *Catatan:* Installer otomatis menambal salinan `models/txd/loadscs.txd` di SD card dengan watermark intro CarlNX & QR Komunitas 1:1 (file PC aslimu tidak pernah diubah).
4. *(Opsional)* Aktifkan **Efek Visual PS2** dan/atau pilih folder **MP3 User Tracks**.
5. Pastikan `sdmc:/switch/CarlNX/gta_sa.nro` sudah terpasang, lalu jalankan **CarlNX** lewat **Title Takeover**!

<details>
<summary><b>Opsi 2: Struktur Folder Manual (Klik untuk membuka)</b></summary>

```text
sdmc:/switch/CarlNX/
├── gta_sa.nro               # Biner homebrew CarlNX
├── anim/                    # [Wajib] Dari PC v1.0
├── audio/                   # [Wajib] CONFIG, SFX, streams dari PC v1.0
├── data/                    # [Wajib] Dari PC v1.0
├── models/                  # [Wajib] Dari PC v1.0
├── movies/                  # [Opsional] Dilewati default (diperbaiki di v0.7.0)
├── text/                    # [Wajib] Dari PC v1.0 (mod bahasa GXT di sini)
└── user/
    ├── User Tracks/         # Musik kustom .mp3 / .ogg / .wav
    ├── alsoft.ini           # Konfigurasi OpenAL Soft (otomatis)
    ├── settings.ini         # Otomatis (Kontrol, Deadzone, SaltyNX, Walkman, Debug Menu)
    ├── carlnx.log           # Log diagnostik runtime (rotasi ke carlnx.prev.log)
    ├── carlnx_install.log   # Dibuat oleh CarlNX Installer
    └── GTASAsf1..8.b        # Slot savegame (kompatibel PC v1.0)
```

</details>

### Kontrol Cepat
- **`L3 + R3`**: Buka / Tutup **Menu Debug, Cheat, Skin & Walkman (`AUDIO`)** 2-kolom
- **Touchscreen Handheld**: Ketuk menu Pause/Utama & slider; geser untuk *pan*, cubit 2 jari untuk *zoom*, dan tahan lama untuk pasang/hapus *waypoint* di Peta; ketuk tab/item & geser gulir di Debug Menu
- **Options → Controller Setup**: Pilih layout **`MODERN`** atau **`PS2 CLASSIC`** serta atur **`STICK DEADZONE`** (`10% / 14% / 18% / 22%`)
- **`ZL` / `ZR`**: Bidik / *Lock-On* (dengan indikator nyawa NPC 3-segitiga) & Tembak *(Jalan Kaki, termasuk senjata scope)*; Rem/Mundur & Gas Analog *(Kendaraan)*
- **`L` / `R` / `A` (Kendaraan)**: Lihat Kiri (`L`), Lihat Kanan (`R`), Lihat Belakang (`L + R`), Rem Tangan (`A`)

---

## 🏗️ Arsitektur & Kompilasi dari Source

CarlNX menjaga kompatibilitas desktop upstream sembari mengisolasi kode Nintendo Switch (`#ifdef __SWITCH__`) dalam lapisan platform yang rapi:
- **Engine & Game Core (`src/Game/`)**: Dikompilasi ketat di `-std=gnu++98` (mengikuti `sa_modern`), termasuk `CarlNXDebugMenu`, `CarlNXWalkman`, dan `CarlNXTouch`.
- **Isolasi HorizonOS C11 (`port/linux/platform/switch_boot.c`, `switch_saltynx.c`)**: Mengisolasi header `libnx`, query sistem, HD Rumble `HidVibrationDeviceHandle`, polling layar sentuh `hidGetTouchScreenStates()`, serta telemetri IPC/*shared-memory* SaltyNX di balik `extern "C"` agar bebas konflik ABI C++98/C11.
- **Grafis, Streaming & Audio (`port/linux/`)**: SDL2 + Mesa `libdrm_nouveau` OpenGL ES 3.2 (RWMBR dengan reservasi queue uniform yang diperkuat & pertumbuhan dinamis), `cdstream` asinkron `pread` + mutex, OpenAL Soft 1.21.1 (`ALSOFT_CONF`) + Vorbis + `dr_mp3` User Tracks.
- **Tooling BYOA Open-Source (`tools/installer/`)**: Installer Python (`CustomTkinter` + `Pillow`) `--onedir` (`build_public.ps1`, `version_info.txt`) dan patcher splash RenderWare `.txd` (`carlnx_txd_patcher.py`) yang dapat diaudit terbuka.

### Cross-Compile `.nro` dengan devkitPro (`devkitA64`)
Pasang **devkitPro** (`switch-dev`, `switch-sdl2`, `switch-mesa`, `switch-openal`, `switch-libvorbis`, `switch-libpng`, `switch-libjpeg-turbo`, `switch-zlib`), lalu jalankan:

```bash
cmake -S port/linux -B build/switch \
  -DCMAKE_TOOLCHAIN_FILE=/opt/devkitpro/cmake/devkitA64.cmake \
  -DGTASA_PORT_AUDIO=openal \
  -DGTASA_PORT_USERTRACKS=drmp3 \
  -DCARLNX_BETA_BUILD=ON \
  -DGTASA_NRO_VERSION=0.6.0

cmake --build build/switch --target gta_sa_nro -j$(nproc)
```

Output biner: `build/switch/gta_sa.nro`. Lihat [`CONTRIBUTING.md`](CONTRIBUTING.md) untuk panduan gaya kode, alur branch, dan Pull Request.

---

## 🧩 FAQ Dukungan Mod
- **Apakah mod timpa file manual bisa jalan?**
  **Bisa.** Penggantian skin/kendaraan di `models/gta3.img`, edit tekstur, ubahan data, dan paket bahasa `.gxt` kustom dapat berjalan bila diterapkan ke file PC v1.0 sebelum disalin ke Switch. *(Mod berat bersifat DWYOR dan umumnya berjalan sekitar 38–45 FPS.)*
- **Apakah CLEO dan ModLoader (`.asi`) didukung?**
  **Belum.** Plugin `.asi` dikompilasi untuk Windows x86 sehingga memerlukan porting khusus ARM64 — dukungan **CLEO `.cs`** native dijadwalkan pada **`v1.0.0-RC1`** (dibangun di atas *baseline* vanilla `v0.8.0` bekerja sama dengan **FuraHan**), sementara ModLoader masuk riset jangka panjang.

---

## 🛡️ Info Antivirus & Checksum SHA-256

> [!NOTE]
> **Info *False-Positive* `CarlNX_Installer`:** Mulai `v0.5.0`, installer Windows dikemas memakai **PyInstaller `--onedir --noupx`** dalam arsip `.zip` bersih dengan metadata PE `FileVersionInfo` lengkap dan modul yang dipangkas. Karena merupakan build open-source tanpa sertifikat *code-signing* berbayar, beberapa engine heuristik agresif di VirusTotal mungkin masih menandai `CarlNX_Installer.exe`—sementara **SentinelOne Static ML** dan antivirus utama (`BitDefender`, `CrowdStrike`, `Avast`, `AVG`, `Windows Defender`, `ClamAV`, dll.) melaporkannya **Undetected (Aman)**.
> Kamu selalu dapat memeriksa atau menjalankan kode Python open-source-nya secara langsung: [`tools/installer/carlnx_installer.py`](tools/installer/carlnx_installer.py) dan [`tools/installer/carlnx_txd_patcher.py`](tools/installer/carlnx_txd_patcher.py).

| File (`v0.6.0 BETA` — Checksum Rilis) | SHA-256 |
| :--- | :--- |
| `CarlNX_v0.6.0_BETA.zip` | `64d6b8f036fb40bc2b53cd7eb63edb56cf7098e68239f12fdc84b2319d5a3a2f` |
| `switch/CarlNX/gta_sa.nro` | `87fb1c72159865435e47fce3044005f4cc06b453a173304ddce44a8f45753b7a` |
| `CarlNX_Installer_v0.5.0_win64.zip` *(dari `v0.5.0-beta`, kompatibel)* | `7b86d9bfe1715c50e1dc94078d23861667e7451cefba24d29a4729fb518580c2` |

---

## 🐞 Isu yang Diketahui

### Target Perbaikan `v0.7.0 BETA`
- Sesekali terjadi lonjakan frame render-queue (`rq_wait`) saat berkendara, teleportasi peta, jepretan Kamera/Galeri, atau adegan hujan/alpha padat (mis. Lowrider Bounce-Off Cesar Vialpando).
- Jeda *flush* SD periodik 10 detik pada `carlnx.log` serta belum lengkapnya pelacakan error engine/offset crash (dituntaskan oleh Diagnostic Logging Overhaul di `v0.7.0`).
- File `alsoft.ini` lama masih dapat membuat OpenAL berjalan di `44100 Hz`, dan jeda audio 1–4 detik sesekali muncul saat transisi Walkman/kendaraan atau pemuatan *cutscene*.
- Video intro/cutscene `.mpg` di `movies/` masih dilewati secara *default* (dijadwalkan di `v0.7.0`).

---

## 🛠️ Roadmap

### Aktif & Mendatang
- **`v0.6.0 BETA` (QA Akhir & Tagging)**
  - [x] Rombakan Menu Debug/Cheat 2-kolom + Ped Spawner & Safe Player Skin Changer (`RESTORE CJ`)
  - [x] Walkman Mode (radio jalan kaki) + penguatan skip User Tracks & fix FPS/crash `GetBeatInfo`
  - [x] Dukungan Touchscreen Handheld menu/peta + sembunyikan kursor mouse PC + fix *heap* render-queue `ES2Shader::Select()`
  - [x] Panduan lokal BYO-keys NRO-to-NSP Forwarder & penghapusan biner lama `v0.3.0`
  - [x] Checksum SHA-256 rilis (rilis khusus `.nro`, memakai ulang installer `v0.5.0`)
  - [ ] QA *hardware* akhir (**Poro**) & tag `v0.6.0-beta`
- **`v0.7.0 BETA` (Overhaul Log Diagnostik, Video Intro & Optimasi Performa/Audio)**
  - [ ] **PR #1 — Diagnostic Logging Overhaul (`carlnx.log`)**: Audit path & config saat boot, deteksi Switch Asli vs Emulator aman-privasi (HOS FW, model konsol, Atmosphere/Exosphere, clock), I/O telemetri *non-blocking*, penangkapan error engine/OpenAL/GL, dan offset crash `__libnx_exception_handler`
  - [ ] **PR #2 — Perbaikan Video Intro Boot**: Pemutaran ringan `movies/Logo.mpg` & `movies/GTAtitles.mpg` dengan fallback aman BYOA serta skip tombol/touchscreen
  - [ ] **PR #3 — Optimasi Frame Pacing & Audio**: Penegakan `alsoft.ini` `48000 Hz`, perbaikan jeda audio Walkman/cutscene, pengurangan lonjakan `rq_wait`, dan tuning 60 FPS *stock clock*
- **`v0.8.0 BETA` (Kontrol & Vanilla Feature Freeze)**
  - [ ] **PR #1 — Custom Button Remapping**: Pengaturan ulang tombol Jalan Kaki & Kendaraan tersimpan di `settings.ini` dengan ikon Switch dinamis
  - [ ] **PR #2 — Gyro Aiming Opsional**: Bidikan sensor 6-sumbu C11 `libnx` (`HidSixAxisSensorState`, OFF secara *default*) untuk *free-aim* & senjata *scope*
  - [ ] **PR #3 — Sapu Bersih Misi Cerita**: Stabilisasi misi cerita/minigame vanilla dan kunci kompatibilitas save PC v1.0 100%
- **`v1.0.0-RC1` → `v1.0.0 Stable` (Integrasi CLEO & Release Candidate)**
  - [ ] **Dukungan Native ARM64 CLEO `.cs`**: Dibangun bersih di atas *baseline* vanilla `v0.8.0` bekerja sama dengan **FuraHan**, dilengkapi error log CLEO, *crash breadcrumb*, dan toggle isolasi vanilla/mod
- **`v1.0.1` (Dukungan CJK / Multi-Bahasa)**
  - [ ] Dukungan UTF-8/GBK pada `CText` + atlas font TTF dinamis (`stb_truetype` / FreeType)
- **`v1.2.0` (PS2 Menu Style)**
  - [ ] *Backport* selektif aman-C++98 untuk **PlayStation 2 Menu Style** + tata letak Display Settings dengan fallback GXT aman
- **Riset Jangka Panjang**
  - [ ] Evaluasi migrasi backend grafis **`deko3d`** & porting ModLoader

<details>
<summary><b>Rilis Selesai (v0.2.0 – v0.5.0 BETA)</b></summary>

- [x] **`v0.2.0 BETA`**: Fix crash New Game, boot Switch asli, save atomik 8 slot `sdmc:/`, audio OpenAL Soft + Vorbis, User Tracks `dr_mp3`, kunci Joypad + ikon Switch Kenney, `carlnx.log`
- [x] **`v0.3.0 – v0.3.1 BETA`**: HD Rumble `libnx` native, baseline `cdstream` (`pread` + mutex) stabil, fix *double-free* `CAETrackLoader`, keluar bersih ke `hbmenu` / HOME Menu
- [x] **`v0.4.0 BETA`**: Windows GUI Installer dwibahasa (**EN / ID**), **Efek Visual PS2** aset murni opsional, **Menu Debug & Cheat** 2-kolom (`L3 + R3`), indikator nyawa *lock-on* NPC 3-segitiga, dukungan lokalisasi GXT terverifikasi, stabilitas *stress-test* 8+ jam
- [x] **`v0.4.1 BETA`**: Fix *input bleed* Debug Menu, split tombol kendaraan `R`/`A` + auto-migrasi, perbaikan prompt Barbershop/Mod Shop/Wager, tembak *scope* (`ZL` + `ZR`) & fix audio tembak cepat, penyatuan versi `0.4.1` & rotasi `carlnx.prev.log`, splash intro RenderWare native & QR Komunitas 1:1 via patcher BYOA TXD, serta installer `--noupx`
- [x] **`v0.5.0 BETA`**: Fix *stall* interior sunyi ~2,8 detik & log nama radio, OpenAL `48000 Hz` (`alsoft.ini`), *seek table* `dr_mp3`, deadzone radial 2D & toggle layout `MODERN`/`PS2 CLASSIC`, trigger analog `ZL`/`ZR`, dukungan overlay **SaltyNX / Status Monitor** native C11, serta installer `--onedir` `.zip` dengan metadata PE & payload ramping

</details>

---

## 🐛 Pelaporan Bug
Saat membuka *issue* untuk *crash*, *freeze*, atau bug audio, mohon sertakan:
1. Versi firmware Switch / Atmosphere, detail kartu microSD, dan profil clock (*stock* vs. OC).
2. Langkah jelas untuk mereproduksi masalah.
3. File `carlnx.log` (serta `carlnx.prev.log` jika sempat *crash*) dan `carlnx_install.log` dari `sdmc:/switch/CarlNX/user/`.

---

## 🤝 Komunitas & Kredit

Kami terbuka untuk **Beta Tester *hardware* asli** dan **Developer C++ / Switch Homebrew**! Silakan baca [`CONTRIBUTING.md`](CONTRIBUTING.md) sebelum membuka Pull Request.

- **Discord** *(NS3DX+ / CarlNX)*: [https://discord.gg/zmZqHVWUhZ](https://discord.gg/zmZqHVWUhZ)
- **Saluran WhatsApp**: [https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L](https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L)
- **Grup WhatsApp**: [https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H](https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H)

### Kredit
- **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** — Dekompilasi *matching* C++ upstream GTA: San Andreas PC v1.0
- **devkitPro / libnx** — Toolchain homebrew Nintendo Switch
- **OpenAL Soft** — Backend pemutaran audio
- **[MasaGratoR](https://github.com/masagrator)** — Protokol SaltyNX & Status Monitor Overlay
- **[Kenney](https://kenney.nl/assets/input-prompts)** — Ikon tombol Nintendo Switch (`CC0`)
- **dr_mp3 (mackron)** — Dekoder MP3 *single-header* untuk User Tracks
- **Kishishako Magi / Holymagi (MoeDev / Project Ganton)** — Developer utama, port Nintendo Switch & pemeliharaan
- **[FuraHan](https://github.com/FuraHan) (NS3DX+)** — Kontributor & pengujian beta (GInput, referensi log diagnostik via `Fura3DXPlus`, riset CLEO/ModLoader)
- **Beta Tester & Komunitas** — **Poro**, **multifucctional**, **TwinFauza**, **StevensND** (referensi overlay homebrew SaltyNX), **Maulana Alif Ramadhan** (mod Bahasa Indonesia GXT teruji di CarlNX), dan komunitas NS3DX+ / CarlNX
- **Claude** — Kontributor AI (porting, arsitektur, *root-cause debugging* & bantuan kode)
- **Gemini** — Kontributor AI (*debugging*, analisis log telemetri, perencanaan rilis & dokumentasi)

---

## 📄 Lisensi

- **CarlNX (Project Ganton)** lapisan platform Nintendo Switch (`port/linux/`), skrip build, tooling installer BYOA (`tools/installer/`), dan dokumentasi:
  **Hak Cipta © 2026 Kishishako Magi / Holymagi (Project Ganton)**
- **Basis Engine Upstream (`sa_modern`)**:
  Dibangun di atas **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** beserta para kontributornya.

Seluruh kode sumber asli dan *tooling* dalam repositori ini adalah perangkat lunak bebas berlisensi **GNU General Public License v3.0 atau lebih baru (`GPL-3.0-or-later`)** — lihat file [LICENSE](LICENSE) untuk teks lengkapnya.

Lisensi ini **tidak** mencakup, dan tidak memberikan hak apa pun atas:
- **Grand Theft Auto: San Andreas**: Seluruh *executable*, data, audio, dan aset game asli adalah milik Rockstar Games dan Take-Two Interactive. Nol file game berhak cipta atau ROM yang disertakan di repositori ini — **murni BYOA**.
- **Pustaka & aset pihak ketiga**: Pustaka di `thirdparty/` (`zlib`, `libpng`, `libjpeg`, `dr_mp3`, dll.), `devkitPro`/`libnx`, `OpenAL Soft`, dan ikon input Switch **Kenney** (`CC0`) tetap tunduk pada lisensinya masing-masing.
