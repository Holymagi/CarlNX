<div align="center">

<img src="https://files.catbox.moe/51ed1x.jpeg" alt="Logo CarlNX" width="420">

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
  <a href="https://tako.id/hananookleafproject/gift">
    <img src="https://img.shields.io/badge/Dukung-Tako-FF5E5B?style=for-the-badge" alt="Dukung di Tako">
  </a>
</p>

<p>
  <a href="#-unduh--instalasi">Unduh & Instalasi</a> •
  <a href="#-status-terkini-v060-beta--progres-v070">Status</a> •
  <a href="#-arsitektur--build-dari-source">Build dari Source</a> •
  <a href="#-faq-dukungan-mod">FAQ Mod</a> •
  <a href="#-info-antivirus--checksum-sha-256">SHA-256</a> •
  <a href="#-roadmap">Roadmap</a> •
  <a href="#-komunitas-dukungan--kredit">Kredit</a> •
  <a href="#-lisensi">Lisensi</a>
</p>

</div>

---

> [!WARNING]
> **Penafian, Kebijakan BYOA & Anti-Pembajakan**
> - **100% GRATIS, Non-Komersial & Open-Source (`GPL-3.0-or-later`):** Jangan pernah membayar untuk mendapatkan CarlNX atau mendistribusikannya di balik *paywall* / *shortlink*.
> - **Strictly BYOA (Bring Your Own Assets):** Tidak ada satu pun aset gim berhak cipta milik Rockstar Games / Take-Two Interactive, file `.exe`, paket `.nsp`, ataupun `prod.keys` yang disimpan di repositori ini maupun di GitHub Releases. Anda wajib menyediakan sendiri file **GTA: San Andreas PC v1.0** yang diperoleh secara legal.
> - **Cakupan Bantuan:** Bantuan *troubleshooting* hanya diberikan untuk instalasi PC v1.0 bersih yang terverifikasi. Salinan bajakan atau modifikasi berat berlaku **DWYOR** (*Do With Your Own Risk*).
> - *"NX"* merujuk khusus pada **Nintendo Switch** (nama kode konsol Nintendo) dan tidak berafiliasi dengan grup lain mana pun.

> [!IMPORTANT]
> **Wajib Title Takeover:** Selalu tahan tombol **`R`** saat meluncurkan gim Switch apa pun untuk masuk ke Homebrew Menu dengan akses **Full RAM**. **Applet Mode (Album) TIDAK didukung.**

---

## ✨ Sorotan Utama

### Rilis Publik Aktif (`v0.6.0 BETA`)
- **Rombak Total Debug, Cheat & Skin Changer 2 Kolom (`L3 + R3`):** *Overlay master-detail* dengan pratinjau dunia/skin langsung, cakupan native `CCheat` terkategori (`PLAYER`, `CHARACTER`, `WANTED`, `WEAPONS`, `VEHICLES`, `WORLD`, `PED / TRAFFIC`, `TELEPORT`, `AUDIO`, `SETTINGS`), **Ped Spawner & Safe Player Skin Changer** (dilengkapi tombol wajib `RESTORE CJ` & pengaman *crash*), serta penyimpanan preferensi di `settings.ini`.
- **Radio Jalan Kaki ("Walkman Mode") & Penguatan User Tracks:** Dengarkan stasiun radio atau lagu MP3 User Tracks sambil berjalan kaki lewat tab **`AUDIO`** di Debug Menu tanpa menambah *source* OpenAL ataupun merusak *ambience* interior/luar ruangan. Dilengkapi *carryover* stasiun saat naik/turun kendaraan (fallback `RS_POLICE_BAND`), pengaman *skip* trek cepat, serta perbaikan *crash* & batas FPS `GetBeatInfo`.
- **Navigasi Layar Sentuh Handheld Native:** Input sentuh C11 `libnx` (`hidGetTouchScreenStates()`) melalui `CarlNXTouch.cpp` untuk menu Pause/Utama (ketuk & *slider*), Peta Pause (geser *pan*, cubit 2 jari *zoom*, tekan tahan *waypoint*), Debug Menu (tab, aksi 2 ketuk, gulir, ubah nilai), dan *skip* intro. Dinonaktifkan sepenuhnya saat *gameplay* normal dan mode Docked, dengan kursor mouse PC disembunyikan di Switch.
- **Perbaikan Kritis Korupsi Heap Render-Queue:** Mengatasi *memory overwrite* intermiten pada `ES2Shader::Select()` (reservasi ditingkatkan ke 2.048 byte dengan pertumbuhan antrean dinamis dan log pengaman `[RenderQueue] OVERRUN` — teruji *soak test* berjam-jam di Switch asli tanpa *crash*).
- **Panduan Lokal Forwarder NRO-ke-NSP & Fondasi Stabil:** Panduan aman lokal *bring-your-own-keys* ([`docs/nro-to-nsp-forwarder.md`](docs/nro-to-nsp-forwarder.md)), perbaikan *stall* interior bisu, *deadzone* radial 2D + pilihan tata letak `MODERN`/`PS2 CLASSIC`, telemetri C11 **SaltyNX / Status Monitor**, HD Rumble, dan ikon Switch **Kenney CC0**.

### Segera Hadir di `v0.7.0 BETA` (PR #1–#3 Lolos Uji Hardware / Berikutnya PR #4)
- **Rombak Total Diagnostic Logging & Laporan Crash (Sudah Merged):** Pencatat log RAM 64 KB non-blocking di core 2 (menghapus *hitch* simpan SD tiap 10 detik), sidik jari *hardware*/emulator Switch aman privasi, audit jalur & konfigurasi *startup*, tangkapan penuh error `stderr`/OpenAL/GL/pool, serta *crash dump* `__libnx_exception_handler` dengan *offset* `addr2line` relatif `.nro` & 32 *breadcrumb*.
- **Pemulihan Video Intro Boot (Sudah Merged):** Pemutar video MPEG-1/MP2 ringan berbasis MIT **`pl_mpeg`** untuk file `movies/Logo.mpg` & `movies/GTAtitles.mpg` milik pengguna dengan rasio aspek terjaga (bilah hitam), *skip latch* 150 ms anti-drift analog, pembersihan rapi saat keluar dari HOME, dan fallback BYOA satu baris bila folder kosong (terverifikasi di Switch V2 Handheld clock standar dengan **0 dropped frames**).
- **Polesan Frame Pacing & Audio (Lolos QA Hardware):** *Caching header* trek SD minigame Lowrider/ritme (mengatasi drop 16–17 FPS kembali mulus ke 30 FPS), permintaan trek radio non-blocking, *wrapper* SDL OpenAL native **`48000 Hz`** Switch, *readback* Kamera Gallery 1 panggilan *in-place* (menghilangkan *freeze* foto 1,1 detik), *profiling* `rq_wait`, serta filter *sleep/wake*.

---

## 📊 Status Terkini (`v0.6.0 BETA` & Progres `v0.7.0`)

| Komponen | Status | Keterangan |
| :--- | :---: | :--- |
| **Boot & Tampilan** | ✅ | Boot bersih via Title Takeover; otomatis **720p Handheld / 1080p Docked**; *splash* intro native RenderWare |
| **Video Intro (`Logo.mpg` / `GTAtitles.mpg`)** | ✅ | Dipulihkan di `main` (`v0.7.0`) via `pl_mpeg` (MIT) — 0 *dropped frames* di Switch V2 clock standar; fallback BYOA jika tidak ada |
| **In-Game / Free Roam** | ✅ | `cdstream` stabil (`pread` + mutex); korupsi heap *render-queue* tuntas; **58–60 FPS** (OC ringan) / **46–52 FPS rata-rata** (clock standar) |
| **Audio (SFX, Dialog & Radio)** | ✅ | **OpenAL Soft 1.21.1** + **Vorbis** memakai file `audio/` asli PC v1.0; *stall* interior bisu tuntas; `48000 Hz` native & perbaikan *stall retuning* terverifikasi di *hardware* (`v0.7.0`) |
| **Walkman Mode (Radio Jalan Kaki)** | ✅ | Memakai *stream* radio native saat jalan kaki (tab `AUDIO` di Debug Menu), mengalah ke *ambience* interior, *carryover* kendaraan & tersimpan di `settings.ini` |
| **User Track Player** | ✅ | `.mp3` (`dr_mp3` + *seek table*), `.ogg`, `.wav` di `user/User Tracks/`; pengaman *skip* cepat & perbaikan FPS/crash `GetBeatInfo` |
| **Layar Sentuh Handheld** | ✅ | Input sentuh native C11 `libnx` untuk menu Pause/Utama, Peta (*pan/pinch/waypoint*) & Debug Menu; kursor PC tersembunyi; nonaktif di *gameplay* & Docked |
| **Debug, Cheat & Skin Menu** | ✅ | Tekan **`L3 + R3`** — menu 2 kolom, paket lengkap `CCheat`, **Ped Spawner & Safe Skin Changer** (`RESTORE CJ`), tanpa penurunan FPS saat tertutup |
| **Save / Load & Timpa Slot** | ✅ | Simpan atomik `sdmc:/` — seluruh **8 slot PC v1.0** (`GTASAsf1..8.b`) & `settings.ini` (100% kompatibel PC v1.0) |
| **Kontrol, Tempur & Rumble** | ✅ | *Deadzone* radial 2D, opsi **`MODERN` / `PS2 CLASSIC`**, analog `ZL`/`ZR` terkalibrasi, HD Rumble, ikon Switch & senjata *scope* |
| **SaltyNX / Status Monitor** | ✅ | FPS & resolusi langsung (`720p`/`1080p`) di Status Monitor / Ultrahand langsung dari `gta_sa.nro` (butuh SaltyNX ≥ 0.7.0) |
| **Diagnostic Logger & Laporan Crash** | ✅ | `user/carlnx.log` aman crash (rotasi `carlnx.prev.log`); *writer* non-blocking core 2 + *offset* `__libnx_exception_handler` sudah merged di `main` (`v0.7.0`) |
| **Installer GUI PC (`v0.5.0`)** | ✅ | Kompatibel dengan `v0.6.0 BETA`; Windows `--onedir` `.zip` dwibahasa **EN / ID** (`19,13 MiB`), metadata PE, cek PC v1.0 & 16 stream (`>= 2,4 GB`), *patcher* BYOA `loadscs.txd` |
| **Efek Visual PS2** | ✅ | Paket aset murni opsional (`timecyc.dat`, `SEABED.IPL`, `effects.fxp`, `effectsPC.txd`) — tanpa penurunan FPS |
| **Mod Manual & GXT** | ✅ | Mendukung mod ganti file langsung (`gta3.img`, tekstur, data, `.gxt`) |
| **CLEO & ModLoader (`.asi`)** | ❌ | Belum didukung di Switch (**CLEO `.cs`** ditargetkan untuk **`v1.0.0-RC1`** setelah *vanilla feature freeze* `v0.8.0`; ModLoader riset jangka panjang) |

---

## 🚀 Unduh & Instalasi

### Persyaratan
- Nintendo Switch dengan **Atmosphere CFW**
- File gim asli **GTA: San Andreas PC v1.0** (termasuk seluruh 16 file `audio/streams`, `>= 2,4 GB`)
- **Rekomendasi Penyimpanan:** **microSD kelas A2** berformat **FAT32** untuk kecepatan baca acak (*streaming*) dan stabilitas HorizonOS yang optimal
- *(Opsional)* **SaltyNX ≥ 0.7.0** + Status Monitor Overlay / Ultrahand untuk telemetri FPS & resolusi langsung dari `gta_sa.nro`
- Rilis resmi hanya membagikan **`.nro`** (bebas versi firmware, tanpa kunci *keygen*). Jika ingin pintasan di HOME Menu, ikuti panduan lokal *bring-your-own-keys* di [`docs/nro-to-nsp-forwarder.md`](docs/nro-to-nsp-forwarder.md).

### Opsi 1: Installer GUI PC (Disarankan — Windows)
1. Unduh **`CarlNX_v0.6.0_BETA.zip`** dan **`CarlNX_Installer_v0.5.0_win64.zip`** dari [**GitHub Releases**](https://github.com/Holymagi/CarlNX/releases), lalu ekstrak kedua arsip tersebut.
   - *Upgrade dari versi CarlNX sebelumnya?* Cukup timpa file `sdmc:/switch/CarlNX/gta_sa.nro` dengan `.nro` terbaru; tidak perlu instal ulang dari awal.
   - *Penting:* Biarkan folder `_internal/` tetap berada satu folder dengan `CarlNX_Installer.exe` (jangan pindahkan file `.exe` sendirian).
2. Jalankan **`CarlNX_Installer.exe`** (mendukung ganti bahasa **EN / ID** langsung; otomatis mendeteksi `gta_sa.nro` jika diletakkan di sebelah folder atau di `switch/CarlNX/`).
3. Pilih folder asli **GTA: San Andreas PC v1.0** Anda dan folder target SD Switch (`sdmc:/switch/CarlNX/`).
   - *Catatan:* Installer otomatis menambal salinan `models/txd/loadscs.txd` di kartu SD dengan *watermark* intro CarlNX & QR Komunitas 1:1 (file PC asli Anda tidak pernah diubah).
4. *(Opsional)* Aktifkan **Efek Visual PS2** dan/atau pilih folder **MP3 User Tracks** Anda.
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
├── movies/                  # [Opsional] Logo.mpg & GTAtitles.mpg dari PC v1.0 (diputar di v0.7.0+)
├── text/                    # [Wajib] Dari PC v1.0 (mod bahasa GXT ditaruh di sini)
└── user/
    ├── User Tracks/         # Musik kustom .mp3 / .ogg / .wav
    ├── alsoft.ini           # Konfigurasi OpenAL Soft (dibuat otomatis)
    ├── settings.ini         # Dibuat otomatis (Kontrol, Deadzone, SaltyNX, Walkman, Debug Menu)
    ├── carlnx.log           # Log diagnostik runtime (rotasi ke carlnx.prev.log)
    ├── carlnx_install.log   # Dibuat oleh CarlNX Installer
    └── GTASAsf1..8.b        # Slot savegame (kompatibel PC v1.0)
```

</details>

### Ringkasan Kontrol
- **`L3 + R3`**: Buka / Tutup **Debug, Cheat, Skin & Walkman (`AUDIO`) Menu** 2 kolom
- **Layar Sentuh Handheld**: Ketuk menu Pause/Utama & *slider*; geser untuk *pan*, cubit 2 jari untuk *zoom*, dan tekan tahan untuk *waypoint* di Peta; ketuk tab/item & gulir di dalam Debug Menu
- **Options → Controller Setup**: Pilih tata letak **`MODERN`** atau **`PS2 CLASSIC`** serta atur **`STICK DEADZONE`** (`10% / 14% / 18% / 22%`)
- **`ZL` / `ZR`**: Bidik / Lock-On (dengan indikator darah NPC 3 segitiga) & Tembak *(Jalan Kaki, termasuk senjata scope)*; Rem/Mundur & Gas Analog *(Kendaraan)*
- **`L` / `R` / `A` (Kendaraan)**: Lihat Kiri (`L`), Lihat Kanan (`R`), Lihat Belakang (`L + R`), Rem Tangan (`A`)

---

## 🏗️ Arsitektur & Build dari Source

CarlNX menjaga kompatibilitas desktop *upstream* sambil mengisolasi kode Nintendo Switch (`#ifdef __SWITCH__`) ke dalam lapisan platform yang bersih:
- **Core Engine & Gim (`src/Game/`)**: Dikompilasi ketat di bawah `-std=gnu++98` (sesuai `sa_modern`), termasuk `CarlNXDebugMenu`, `CarlNXWalkman`, dan `CarlNXTouch`.
- **Isolasi C11 HorizonOS (`port/linux/platform/switch_boot.c`, `switch_saltynx.c`, `switch_diag.c`)**: Mengisolasi *header* `libnx`, kueri sistem/sidik jari *hardware*, *crash dump* `__libnx_exception_handler`, HD Rumble `HidVibrationDeviceHandle`, input sentuh `hidGetTouchScreenStates()`, serta telemetri IPC/*shared memory* SaltyNX di balik `extern "C"` demi menghindari konflik ABI C++98/C11.
- **Grafis, Streaming, Video & Audio (`port/linux/`)**: SDL2 + Mesa `libdrm_nouveau` OpenGL ES 3.2 (RWMBR dengan pengamanan reservasi *uniform queue* & pertumbuhan dinamis), `cdstream` asinkron `pread` + mutex, OpenAL Soft 1.21.1 (`ALSOFT_CONF`) + Vorbis + User Tracks `dr_mp3`, dan `pl_mpeg` (MIT) di `port/linux/movie/` untuk pemutaran video intro.
- **Alat BYOA Open-Source (`tools/installer/`)**: Installer Python (`CustomTkinter` + `Pillow`) `--onedir` yang dapat diaudit terbuka (`build_public.ps1`, `version_info.txt`) serta *patcher splash* RenderWare `.txd` (`carlnx_txd_patcher.py`).

### Cross-Compile `.nro` dengan devkitPro (`devkitA64`)
Pasang **devkitPro** (`switch-dev`, `switch-sdl2`, `switch-mesa`, `switch-openal`, `switch-libvorbis`, `switch-libpng`, `switch-libjpeg-turbo`, `switch-zlib`), lalu jalankan:

```bash
cmake -S port/linux -B build/switch \
  -DCMAKE_TOOLCHAIN_FILE=/opt/devkitpro/cmake/devkitA64.cmake \
  -DGTASA_PORT_AUDIO=openal \
  -DGTASA_PORT_USERTRACKS=drmp3 \
  -DCARLNX_BETA_BUILD=ON \
  -DGTASA_NRO_VERSION=0.7.0

cmake --build build/switch --target gta_sa_nro -j$(nproc)
```

Hasil biner: `build/switch/gta_sa.nro`. Lihat [`CONTRIBUTING.md`](CONTRIBUTING.md) untuk panduan gaya kode, alur *branch*, dan PR.

---

## 🧩 FAQ Dukungan Mod
- **Apakah mod ganti file manual bisa berjalan?**
  **Ya.** Penggantian skin/kendaraan di `models/gta3.img`, edit tekstur, ubahan data, dan paket bahasa `.gxt` kustom dapat berjalan bila diterapkan langsung ke file PC v1.0 Anda sebelum disalin ke Switch. *(Instalasi mod berat berlaku DWYOR dan umumnya berjalan di kisaran 38–45 FPS.)*
- **Apakah CLEO dan ModLoader (`.asi`) sudah didukung?**
  **Belum.** Plugin `.asi` dikompilasi untuk Windows x86 sehingga dukungan native Switch memerlukan porting ARM64 khusus — dukungan native **CLEO `.cs`** dijadwalkan untuk **`v1.0.0-RC1`** (dibangun di atas *baseline* vanilla `v0.8.0` yang sudah beku bekerja sama dengan **FuraHan**), sementara ModLoader masuk riset jangka panjang.

---

## 🛡️ Info Antivirus & Checksum SHA-256

> [!NOTE]
> **Info False-Positive `CarlNX_Installer`:** Mulai `v0.5.0`, installer Windows dikemas memakai **PyInstaller `--onedir --noupx`** di dalam arsip `.zip` bersih dengan metadata PE `FileVersionInfo` lengkap serta modul native yang dipangkas. Karena merupakan *build open-source* tanpa sertifikat *code-signing* berbayar, satu-dua mesin heuristik agresif di VirusTotal mungkin masih menandai `CarlNX_Installer.exe` — sementara **SentinelOne Static ML** dan vendor antivirus utama (`BitDefender`, `CrowdStrike`, `Avast`, `AVG`, `Windows Defender`, `ClamAV`, dll.) melaporkannya **Undetected / Bersih**.
> Anda selalu dapat memeriksa atau menjalankan kode sumber Python-nya secara langsung: [`tools/installer/carlnx_installer.py`](tools/installer/carlnx_installer.py) dan [`tools/installer/carlnx_txd_patcher.py`](tools/installer/carlnx_txd_patcher.py).

| File (`v0.6.0 BETA` — Checksum Rilis Aktif) | SHA-256 |
| :--- | :--- |
| `CarlNX_v0.6.0_BETA.zip` | `64d6b8f036fb40bc2b53cd7eb63edb56cf7098e68239f12fdc84b2319d5a3a2f` |
| `switch/CarlNX/gta_sa.nro` | `87fb1c72159865435e47fce3044005f4cc06b453a173304ddce44a8f45753b7a` |
| `CarlNX_Installer_v0.5.0_win64.zip` *(kompatibel)* | `7b86d9bfe1715c50e1dc94078d23861667e7451cefba24d29a4729fb518580c2` |

---

## 🐞 Masalah yang Diketahui

### Sedang Diselesaikan di `v0.7.0 BETA`
- Patah-patah singkat sesekali saat ngebut di San Fierro, disebabkan *upload* tekstur di Mesa/nouveau (*profiling* `v0.7.0` memastikan kompilasi *shader* tidak terlibat) — *pacing upload* tekstur ditargetkan di `v0.8.0`.
- Jeda *handoff* audio langka saat memuat *cutscene* / *beat-track* di dalam `AudioEngine.cpp` (sedang dipantau pada QA *hardware* `v0.7.0`).
- Pada `v0.6.0 BETA` (diperbaiki di `v0.7.0` mendatang): penurunan 16–17 FPS minigame Lowrider/ritme, *stall retuning* radio, inisialisasi OpenAL `44100 Hz`, *freeze* foto Kamera Gallery 1,1 detik, *hitch* simpan log 10 detik, serta video intro `.mpg` yang dilewati.

---

## 🛠️ Roadmap

### Aktif & Mendatang
- **`v0.7.0 BETA` (Diagnostic Logging, Video Intro, Polesan Performa/Audio & Cheat — Berikutnya PR #4, Lalu Rilis)**
  - [x] **PR #1 — Rombak Total Diagnostic Logging (`carlnx.log`)**: Audit jalur & konfigurasi *startup*, sidik jari *hardware* vs emulator Switch aman privasi, *writer thread* non-blocking 64 KB di core 2, tangkapan error engine/OpenAL/GL, dan *offset* crash `__libnx_exception_handler`
  - [x] **PR #2 — Pemulihan Video Intro Boot**: Pemutaran `movies/Logo.mpg` & `movies/GTAtitles.mpg` via `pl_mpeg` (MIT) dengan fallback BYOA dan *skip* kontroler/layar sentuh anti-drift (terverifikasi 0 *dropped frames* di Switch V2 clock standar)
  - [x] **PR #3 — Polesan Frame Pacing & Audio *(Lolos QA Hardware)***: *Cache header* trek 30 FPS minigame Lowrider, *retuning* radio non-blocking, *wrapper* SDL OpenAL native `48000 Hz`, *readback* Kamera Gallery 1 panggilan, *profiling* shader/upload `rq_wait`, serta filter *sleep* & ringkasan SD write
  - [ ] **PR #4 — Keyboard Cheat PC & Vehicle Spawner**: Input kode cheat resmi PC v1.0 lewat *keyboard* Switch native (`swkbd`), kelengkapan cheat *spawn* kendaraan, serta Quick Vehicle & Motorcycle Spawner di Debug Menu
- **`v0.8.0 BETA RC` (Kontrol & Vanilla Feature Freeze)**
  - [ ] **PR #1 — Custom Button Remapping**: Pemetaan tombol kustom terpisah Jalan Kaki & Kendaraan yang tersimpan di `settings.ini` dengan ikon tombol Switch dinamis
  - [ ] **PR #2 — Gyro Aiming Opsional**: Bidikan sensor *six-axis* C11 `libnx` (`HidSixAxisSensorState`, mati secara bawaan) untuk *free-aim* & senjata *scope*
  - [ ] **PR #3 — Sapu Bersih Misi Cerita**: Stabilisasi menyeluruh misi cerita/minigame vanilla dan penguncian kompatibilitas save 100% PC v1.0
- **`v1.0.0-RC1` → `v1.0.0 Stable` (Integrasi CLEO & Release Candidate)**
  - [ ] **Dukungan Native ARM64 CLEO `.cs`**: Dibangun bersih di atas *baseline* vanilla `v0.8.0` bekerja sama dengan **FuraHan**, dilengkapi log error CLEO, *crash breadcrumb*, dan *toggle* isolasi vanilla/mod
- **`v1.0.1` (Dukungan CJK / Multibahasa)**
  - [ ] Dukungan UTF-8/GBK pada `CText` + atlas font TTF dinamis (`stb_truetype` / FreeType)
- **`v1.2.0` (Gaya Menu PS2)**
  - [ ] *Backport* selektif aman C++98 untuk **PlayStation 2 Menu Style** + tata letak Display Settings dengan fallback GXT aman
- **Riset Jangka Panjang**
  - [ ] Evaluasi migrasi *backend* grafis **`deko3d`**, dukungan codec Opus untuk User Tracks, & porting ModLoader

<details>
<summary><b>Rilis yang Telah Selesai (v0.2.0 – v0.6.0 BETA)</b></summary>

- [x] **`v0.2.0 BETA`**: Perbaikan *crash* New Game, boot Switch asli, simpan atomik 8 slot `sdmc:/`, audio OpenAL Soft + Vorbis, User Tracks `dr_mp3`, kunci Joypad + ikon Switch Kenney, `carlnx.log`
- [x] **`v0.3.0 – v0.3.1 BETA`**: HD Rumble native `libnx`, fondasi `cdstream` stabil (`pread` + mutex), perbaikan *double-free* `CAETrackLoader`, keluar bersih ke `hbmenu` / HOME Menu
- [x] **`v0.4.0 BETA`**: Installer GUI Windows dwibahasa (**EN / ID**), **Efek Visual PS2** aset murni opsional, **Debug & Cheat Menu** 2 kolom (`L3 + R3`), indikator darah lock-on NPC 3 segitiga, dukungan lokalisasi GXT terverifikasi, uji ketahanan 8+ jam
- [x] **`v0.4.1 BETA`**: Perbaikan bocor input Debug Menu, pemisahan kontrol kendaraan `R`/`A` dengan migrasi otomatis, perbaikan prompt Barbershop/Mod Shop/Wager, tembakan senjata *scope* (`ZL` + `ZR`) & audio tembak cepat, penyatuan versi `0.4.1` & rotasi `carlnx.prev.log`, *splash* intro native RenderWare & QR Komunitas 1:1 tajam lewat *patcher* BYOA TXD, serta installer `--noupx`
- [x] **`v0.5.0 BETA`**: Perbaikan *stall* interior bisu ~2,8 detik & log nama radio, konfigurasi OpenAL `alsoft.ini`, *seek table* `dr_mp3`, *deadzone* radial 2D & opsi `MODERN`/`PS2 CLASSIC`, analog `ZL`/`ZR` terkalibrasi, dukungan overlay native C11 **SaltyNX / Status Monitor**, serta installer `--onedir` `.zip` dengan metadata PE
- [x] **`v0.6.0 BETA`**: Rombak Debug/Cheat Menu 2 kolom + Ped Spawner & Safe Skin Changer (`RESTORE CJ`), Walkman Mode (radio jalan kaki) + penguatan *skip* User Tracks & `GetBeatInfo`, navigasi Layar Sentuh Handheld native + kursor PC tersembunyi, perbaikan korupsi heap *render-queue* `ES2Shader::Select()`, panduan lokal BYO-keys Forwarder NRO-ke-NSP & pembersihan biner lama

</details>

---

## 🐛 Pelaporan Bug
Saat membuka *issue* untuk *crash*, *freeze*, atau bug audio, mohon sertakan:
1. Versi firmware Switch / Atmosphere, detail kartu microSD, dan profil *clock* (standar vs. OC).
2. Langkah jelas untuk mereproduksi masalah.
3. File `carlnx.log` Anda (serta `carlnx.prev.log` + laporan crash Atmosphère jika terjadi *crash*) ditambah `carlnx_install.log` dari `sdmc:/switch/CarlNX/user/`.

---

## 🤝 Komunitas, Dukungan & Kredit

Kami menyambut **Beta Tester *hardware* asli** dan **Developer C++ / Switch Homebrew**! Mohon baca [`CONTRIBUTING.md`](CONTRIBUTING.md) sebelum membuka Pull Request.

- **Discord** *(NS3DX+ / CarlNX)*: [https://discord.gg/zmZqHVWUhZ](https://discord.gg/zmZqHVWUhZ)
- **Grup WhatsApp**: [https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H](https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H)
- **Saluran WhatsApp**: [https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L](https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L)
- **Donasi Opsional (Tako)**: [https://tako.id/hananookleafproject/gift](https://tako.id/hananookleafproject/gift) — mendukung pembayaran dari **Indonesia & Internasional** (Kartu, QRIS, e-wallet) *(100% sukarela — CarlNX akan selalu gratis sepenuhnya dan open-source)*

### Kredit
- **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** — Dekompilasi C++ *matching* *upstream* GTA: San Andreas PC v1.0
- **devkitPro / libnx** — *Toolchain* homebrew Nintendo Switch
- **OpenAL Soft** — *Backend* pemutaran audio
- **[pl_mpeg](https://github.com/phoboslab/pl_mpeg) (Dominic Szablewski)** — Dekoder MPEG-1/MP2 *single-header* berlisensi MIT untuk video intro
- **[MasaGratoR](https://github.com/masagrator)** — Protokol SaltyNX & Status Monitor Overlay
- **[Kenney](https://kenney.nl/assets/input-prompts)** — Ikon tombol input Nintendo Switch (`CC0`)
- **dr_mp3 (mackron)** — Dekoder MP3 *single-header* untuk User Tracks
- **Kishishako Magi / Holymagi (MoeDev / Project Ganton)** — Developer utama, porting Nintendo Switch & pemeliharaan
- **[FuraHan](https://github.com/FuraHan) (NS3DX+)** — Kontributor & *beta testing* (GInput, referensi diagnostic logging via `Fura3DXPlus`, riset CLEO/ModLoader)
- **Beta Tester & Komunitas** — **Poro**, **multifucctional**, **TwinFauza**, **StevensND** (referensi overlay homebrew SaltyNX), **Maulana Alif Ramadhan** (mod Bahasa Indonesia GXT yang teruji di CarlNX), dan komunitas NS3DX+ / CarlNX
- **Claude** — Kontributor AI (porting, arsitektur, *root-cause debugging* & bantuan kode)
- **Gemini** — Kontributor AI (*debugging*, analisis log telemetri, perencanaan rilis & dokumentasi)

---

## 📄 Lisensi

- **CarlNX (Project Ganton)** lapisan platform Nintendo Switch (`port/linux/`), skrip *build*, perangkat installer BYOA (`tools/installer/`), dan dokumentasi:
  **Hak Cipta © 2026 Kishishako Magi / Holymagi (Project Ganton)**
- **Basis Engine Upstream (`sa_modern`)**:
  Dibangun di atas **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** beserta para kontributornya.

Seluruh kode sumber asli dan perkakas di repositori ini adalah perangkat lunak bebas berlisensi **GNU General Public License v3.0 atau lebih baru (`GPL-3.0-or-later`)** — lihat file [LICENSE](LICENSE) untuk teks lengkapnya.

Lisensi ini **tidak** mencakup, dan tidak memberikan hak apa pun atas:
- **Grand Theft Auto: San Andreas**: Seluruh *executable*, data, audio, dan aset gim asli merupakan milik Rockstar Games dan Take-Two Interactive. Tidak ada satu pun file gim berhak cipta atau ROM yang disertakan dalam repositori ini — **strictly BYOA**.
- **Pustaka & aset pihak ketiga**: Pustaka di `thirdparty/` dan `port/linux/movie/` (`zlib`, `libpng`, `libjpeg`, `dr_mp3`, `pl_mpeg`, dll.), `devkitPro`/`libnx`, `OpenAL Soft`, dan ikon tombol Switch **Kenney** (`CC0`) tetap tunduk pada lisensinya masing-masing.
