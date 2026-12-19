<div align="center">

<img src="https://files.catbox.moe/51ed1x.jpeg" alt="CarlNX Logo" width="420">

<h1>CarlNX (Project Ganton)</h1>

<p>
  <a href="README.md">🇬🇧 English</a> • <b>🇮🇩 Bahasa Indonesia</b>
</p>

<p>
  <b>Port Platform Native Open-Source Nintendo Switch (HorizonOS / ARM64) untuk Grand Theft Auto: San Andreas (PC v1.0)</b><br>
  Dibangun dengan C++98 / C11 (<code>libnx</code>), <code>OpenGL ES 3.2 (Mesa)</code>, dan <code>OpenAL Soft</code> — berbasis dekompilasi matching <a href="https://github.com/Almamu/sa_modern">Almamu/sa_modern</a>.
</p>

<p>
  <a href="https://github.com/Holymagi/CarlNX/releases">
    <img src="https://img.shields.io/badge/Rilis-v0.6.0%20BETA-brightgreen?style=for-the-badge&logo=github" alt="v0.6.0 BETA">
  </a>
  <a href="LICENSE">
    <img src="https://img.shields.io/badge/Lisensi-GPL--3.0--or--later-orange?style=for-the-badge&logo=gnu" alt="GPL-3.0-or-later">
  </a>
  <img src="https://img.shields.io/badge/Platform-Nintendo%20Switch-E60012?style=for-the-badge&logo=nintendoswitch&logoColor=white" alt="Nintendo Switch">
  <img src="https://img.shields.io/badge/Kebijakan-100%25%20Gratis%20%7C%20BYOA-blue?style=for-the-badge" alt="Gratis & BYOA">
  <a href="https://discord.gg/zmZqHVWUhZ">
    <img src="https://img.shields.io/badge/Discord-Gabung%20Komunitas-5865F2?style=for-the-badge&logo=discord&logoColor=white" alt="Discord">
  </a>
</p>

<p>
  <a href="#-unduh--pemasangan">Unduh & Pasang</a> •
  <a href="#-status-saat-ini-v060-beta">Status</a> •
  <a href="#-arsitektur--build-dari-source">Build dari Source</a> •
  <a href="#-faq-dukungan-mod">FAQ Mod</a> •
  <a href="#-catatan-antivirus--checksum-sha-256">SHA-256</a> •
  <a href="#-peta-jalan-roadmap">Roadmap</a> •
  <a href="#-komunitas--kredit">Kredit</a> •
  <a href="#-lisensi">Lisensi</a>
</p>

</div>

---

> [!WARNING]
> **Penafian, Kebijakan BYOA & Anti-Pembajakan**
> - **100% GRATIS, Non-Komersial & Open-Source (`GPL-3.0-or-later`):** Jangan pernah membayar untuk CarlNX atau mendistribusikannya di balik *paywall*/*shortlink* berbayar.
> - **Sepenuhnya BYOA (Bring Your Own Assets):** Tidak ada aset game berhak cipta milik Rockstar Games / Take-Two Interactive, file executable, paket `.nsp`, maupun `prod.keys` yang disimpan di repositori ini atau di GitHub Releases. Anda wajib menyediakan file **GTA: San Andreas PC v1.0** legal milik Anda sendiri.
> - **Batasan Dukungan:** Bantuan *troubleshooting* hanya diberikan untuk instalasi bersih PC v1.0 yang terverifikasi. Salinan bajakan atau yang sudah dimodifikasi berat bersifat **DWYOR** (*Do With Your Own Risk*).
> - *"NX"* merujuk murni pada **Nintendo Switch** (kode nama konsol dari Nintendo) dan tidak berafiliasi dengan grup mana pun.

> [!IMPORTANT]
> **Wajib Title Takeover:** Selalu tahan tombol **`R`** saat membuka game Switch yang terpasang untuk masuk ke Homebrew Menu dengan **akses Full RAM**. **Applet Mode (Album) TIDAK didukung.**

---

## ✨ Sorotan Utama (`v0.6.0 BETA`)
- **Mode Walkman:** Dengarkan stasiun radio apa pun atau User Tracks Anda **saat berjalan kaki**. Stasiun di mobil tetap berlanjut ketika Anda turun, dan musik otomatis mengalah pada suara latar interior serta cutscene. Aktifkan di kategori **`AUDIO`** pada Menu Debug.
- **Layar Sentuh Handheld:** Ketuk dan geser di menu Utama/Pause, peta (geser, cubit untuk zoom, tekan lama untuk waypoint), dan Menu Debug. Nonaktif saat bermain dan di mode Docked, dan pointer mouse PC tidak lagi muncul di menu.
- **Perombakan Menu Debug & Cheat (`L3 + R3`):** 10 kategori dalam tata letak 2 kolom, **Ped Spawner**, dan **Player Skin Changer Aman** dengan preset cepat serta `RESTORE CJ`. Preferensi tersimpan di `settings.ini`.
- **Perbaikan Crash Render Queue:** Memperbaiki *heap overrun* yang bisa merusak memori ketika sebuah shader pertama kali dipakai saat *render queue* hampir penuh. Kapasitas *queue* kini juga bertambah otomatis untuk data berukuran besar.
- **Perbaikan User Tracks:** Menghapus batas ~30 FPS yang bisa muncul saat User Tracks diputar, dan membuat pergantian lagu aman ketika lagu berikutnya masih dimuat.
- **Soak Test di Perangkat Asli:** Sesi Handheld **3 jam 43 menit** pada **50–60 FPS** dengan **459 User Tracks**, termasuk sekitar satu jam *sleep/wake*, keluar dengan bersih tanpa *overrun* pada *render queue*.

---

## 📊 Status Saat Ini (`v0.6.0 BETA`)

| Komponen | Status | Detail |
| :--- | :---: | :--- |
| **Boot & Tampilan** | ✅ | Boot bersih lewat Title Takeover; auto-skala **720p Handheld / 1080p Docked**; splash intro RenderWare native |
| **In-Game / Free Roam** | ✅ | `cdstream` stabil (`pread` + mutex); *stall* interior hening dan *heap overrun* pada *render queue* tuntas; 50–60 FPS Handheld pada *soak test* `v0.6.0` |
| **Audio (SFX, Dialog & Radio)** | ✅ | **OpenAL Soft 1.21.1** (`48000 Hz` asli via auto-`alsoft.ini`) + **Vorbis** dari file `audio/` PC v1.0 asli |
| **User Track Player** | ✅ | Mendukung `.mp3` (`dr_mp3` dengan *seek table*), `.ogg`, dan `.wav` di `user/User Tracks/`; pergantian lagu yang aman |
| **Mode Walkman** | ✅ | Radio & User Tracks saat berjalan kaki; pengaktifan dan pilihan stasiun di kategori `AUDIO` pada Menu Debug |
| **Layar Sentuh Handheld** | ✅ | Menu Utama/Pause, peta & Menu Debug; nonaktif saat bermain dan di mode Docked |
| **Simpan / Muat & Timpa** | ✅ | Penyimpanan atomik `sdmc:/` — seluruh **8 slot PC v1.0** (`GTASAsf1..8.b`) & `settings.ini` |
| **PC GUI Installer (`v0.5.0`)** | ✅ | Installer Windows dwibahasa **EN / ID** (`--onedir` `.zip`, `19,13 MiB`), metadata PE, cek PC v1.0 & 16-stream (`>= 2,4 GB`), patcher BYOA `loadscs.txd` |
| **Kontrol, Pertarungan & Rumble** | ✅ | 2D radial deadzone, pilihan **`MODERN` / `PS2 CLASSIC`**, analog `ZL`/`ZR` terkalibrasi, HD Rumble, ikon Switch & senjata ber-scope |
| **SaltyNX / Status Monitor** | ✅ | Menampilkan FPS & resolusi (`720p`/`1080p`) langsung dari `gta_sa.nro`, tanpa forwarder (butuh SaltyNX ≥ 0.7.0; aman nonaktif otomatis jika tidak ada) |
| **PS2 Visual Effects** | ✅ | Paket opsional aset murni (`timecyc.dat`, `SEABED.IPL`, `effects.fxp`, `effectsPC.txd`) |
| **Menu Debug & Cheat** | ✅ | Tekan **`L3 + R3`** — 10 kategori, Ped Spawner & Player Skin Changer Aman; nol beban FPS saat ditutup |
| **Mod Manual & GXT** | ✅ | Mod pengganti file langsung (`gta3.img`, tekstur, data, `.gxt`) didukung |
| **CLEO & ModLoader (`.asi`)** | ❌ | Belum didukung di Switch (ditargetkan untuk riset & kolaborasi komunitas pada `v0.8.0–v1.0.0`) |
| **Log Diagnostik & Keluar** | ✅ | `user/carlnx.log` aman dari crash (rotasi `carlnx.prev.log`, nama radio bersih) & keluar rapi ke `hbmenu` / HOME Menu |
| **Video Intro / Cutscene** | ⏸️ | Dilewati secara default (sengaja ditunda demi menjaga ukuran `.nro` tetap ramping serta stabilitas audio/frame saat boot) |

---

## 🚀 Unduh & Pemasangan

### Persyaratan
- Nintendo Switch dengan **Atmosphere CFW**
- File game asli **GTA: San Andreas PC v1.0** (termasuk seluruh 16 file `audio/streams`, `>= 2,4 GB`)
- **Rekomendasi Penyimpanan:** **microSD kelas A2** berformat **FAT32** untuk kecepatan baca acak (*streaming*) optimal dan stabilitas HorizonOS
- *(Opsional)* **SaltyNX ≥ 0.7.0** + Status Monitor Overlay / Ultrahand untuk telemetri FPS & resolusi (berfungsi langsung dari `gta_sa.nro`, tanpa forwarder)
- Rilis resmi hanya mendistribusikan **`.nro`** (independen terhadap versi firmware, tanpa kunci *keygen*)

### Opsi 1: PC GUI Installer (Direkomendasikan — Windows)
1. Unduh **`CarlNX_v0.6.0_BETA.zip`** dan **`CarlNX_Installer_v0.5.0_win64.zip`** dari [**GitHub Releases**](https://github.com/Holymagi/CarlNX/releases), lalu ekstrak kedua arsipnya. *(Sampai `v0.6.0 BETA` di-tag, unduhan terbaru adalah [`v0.5.0 BETA`](https://github.com/Holymagi/CarlNX/releases/tag/v0.5.0-beta).)*
   - *Penting:* Biarkan folder `_internal/` tetap berada di dalam `CarlNX_Installer_v0.5.0/` berdampingan dengan `CarlNX_Installer.exe` (jangan memindahkan file `.exe` sendirian).
2. Jalankan **`CarlNX_Installer.exe`** (mendukung pergantian bahasa **EN / ID** secara langsung; otomatis mendeteksi `gta_sa.nro` jika diletakkan di sebelah folder atau di `switch/CarlNX/`).
3. Pilih folder asli **GTA: San Andreas PC v1.0** Anda dan folder tujuan di SD Switch (`sdmc:/switch/CarlNX/`).
   - *Catatan:* Installer otomatis mem-patch salinan `models/txd/loadscs.txd` di kartu SD Anda dengan watermark intro CarlNX & QR Komunitas 1:1 (file PC asli Anda tidak pernah diubah).
4. *(Opsional)* Aktifkan **PS2 Visual Effects** dan/atau pilih folder **MP3 User Tracks** Anda.
5. Pastikan `sdmc:/switch/CarlNX/gta_sa.nro` sudah terpasang, lalu jalankan **CarlNX** lewat **Title Takeover**!

<details>
<summary><b>Opsi 2: Struktur Folder Manual (Klik untuk membuka)</b></summary>

```text
sdmc:/switch/CarlNX/
├── gta_sa.nro               # Binary homebrew CarlNX
├── anim/                    # [Wajib] Dari PC v1.0
├── audio/                   # [Wajib] CONFIG, SFX, streams dari PC v1.0
├── data/                    # [Wajib] Dari PC v1.0
├── models/                  # [Wajib] Dari PC v1.0
├── movies/                  # [Opsional] Dilewati secara default
├── text/                    # [Wajib] Dari PC v1.0 (mod bahasa GXT ditaruh di sini)
└── user/
    ├── User Tracks/         # Musik kustom .mp3 / .ogg / .wav
    ├── alsoft.ini           # Dibuat otomatis (frequency=48000) untuk OpenAL Soft
    ├── settings.ini         # Dibuat otomatis (ControllerLayout, StickDeadzone, SaltyNXOverlay, WalkmanEnabled)
    ├── carlnx.log           # Log diagnostik runtime (rotasi ke carlnx.prev.log)
    ├── carlnx_install.log   # Dibuat oleh CarlNX Installer
    └── GTASAsf1..8.b        # Slot savegame (kompatibel PC v1.0)
```

</details>

### Opsional: Forwarder HOME Menu
Title Takeover saja sudah cukup. Jika ingin ikon di HOME Menu, lihat [**panduan NRO-to-NSP forwarder lokal**](docs/nro-to-nsp-forwarder.md) (berbahasa Inggris; buat sendiri dengan kunci milik Anda; tidak ada `.nsp` atau kunci yang didistribusikan di sini).

### Kontrol Cepat
- **`L3 + R3`**: Buka / Tutup **Menu Debug & Cheat** 2 kolom (Mode Walkman ada di kategori **`AUDIO`**)
- **Layar Sentuh (khusus menu di mode Handheld)**: Ketuk opsi & geser slider; di peta, geser untuk berpindah, cubit untuk zoom, dan tekan lama untuk memasang waypoint
- **Options → Controller Setup**: Pilih layout **`MODERN`** atau **`PS2 CLASSIC`** serta atur **`STICK DEADZONE`** (`10% / 14% / 18% / 22%`)
- **`ZL` / `ZR`**: Bidik / *Lock-On* (dengan indikator nyawa NPC 3 segitiga) & Tembak *(Jalan Kaki, termasuk senjata ber-scope)*; Rem/Mundur & Gas Analog *(Kendaraan)*
- **`L` / `R` / `A` (Kendaraan)**: Lihat Kiri (`L`), Lihat Kanan (`R`), Lihat Belakang (`L + R`), Rem Tangan (`A`)

---

## 🏗️ Arsitektur & Build dari Source

CarlNX tetap menjaga kompatibilitas desktop upstream sembari mengisolasi kode Nintendo Switch (`#ifdef __SWITCH__`) ke lapisan platform yang bersih:
- **Engine & Inti Game (`src/Game/`)**: Dikompilasi ketat di bawah `-std=gnu++98` (mengikuti `sa_modern`).
- **Isolasi C11 HorizonOS (`port/linux/platform/switch_boot.c`, `switch_saltynx.c`)**: Mengisolasi header `libnx`, *query* sistem, HD Rumble `HidVibrationDeviceHandle`, serta telemetri IPC/shared-memory SaltyNX di balik *hook* `extern "C"` agar bebas konflik ABI C++98/C11.
- **Grafis, Streaming & Audio (`port/linux/`)**: SDL2 + Mesa `libdrm_nouveau` OpenGL ES 3.2 (RWMBR), `cdstream` asinkron `pread` + mutex, OpenAL Soft 1.21.1 (`48000 Hz` lewat `ALSOFT_CONF`) + Vorbis + User Tracks `dr_mp3`.
- **Perangkat BYOA Open-Source (`tools/installer/`)**: Installer Python (`CustomTkinter` + `Pillow`) mode `--onedir` yang terbuka untuk diaudit (`build_public.ps1`, `version_info.txt`) serta patcher splash RenderWare `.txd` (`carlnx_txd_patcher.py`).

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

Binary keluaran: `build/switch/gta_sa.nro`. Lihat [`CONTRIBUTING.md`](CONTRIBUTING.md) untuk panduan gaya kode, alur branch, dan Pull Request.

---

## 🧩 FAQ Dukungan Mod
- **Apakah mod pengganti file manual bisa jalan?**
  **Ya.** Penggantian skin/kendaraan di `models/gta3.img`, edit tekstur, ubahan data, dan paket bahasa `.gxt` kustom berfungsi selama diterapkan ke file PC v1.0 Anda sebelum disalin ke Switch. *(Mod berat bersifat DWYOR dan umumnya berjalan di kisaran 38–45 FPS.)*
- **Apakah CLEO dan ModLoader (`.asi`) sudah didukung?**
  **Belum.** Plugin `.asi` dikompilasi untuk Windows x86, sehingga dukungan native di Switch memerlukan porting khusus (direncanakan pada riset & kolaborasi komunitas `v0.8.0–v1.0.0`).

---

## 🛡️ Catatan Antivirus & Checksum SHA-256

> [!NOTE]
> **Info *False Positive* `CarlNX_Installer`:** Mulai `v0.5.0`, installer Windows dikemas menggunakan **PyInstaller `--onedir --noupx`** di dalam arsip `.zip` bersih dengan metadata PE `FileVersionInfo` lengkap serta pemangkasan modul native. Karena merupakan *build* open-source tanpa sertifikat *code-signing* berbayar, **2/69** mesin heuristik agresif di VirusTotal (`SecureAge`, `Skyhigh (SWG)`) mungkin masih menandai `CarlNX_Installer.exe`—sementara **SentinelOne Static ML** dan seluruh antivirus utama (`BitDefender`, `CrowdStrike`, `Avast`, `AVG`, `Windows Defender`, `ClamAV`, dll.) melaporkan **Undetected (Bersih)**.
> Anda selalu dapat memeriksa atau menjalankan skrip Python sumber terbukanya secara langsung: [`tools/installer/carlnx_installer.py`](tools/installer/carlnx_installer.py) dan [`tools/installer/carlnx_txd_patcher.py`](tools/installer/carlnx_txd_patcher.py).

| File | SHA-256 |
| :--- | :--- |
| `CarlNX_v0.6.0_BETA.zip` | `TBD` |
| `switch/CarlNX/gta_sa.nro` (`v0.6.0 BETA`) | `TBD` |
| `CarlNX_v0.5.0_BETA.zip` | `353bfee5798db9736d5dbc7e8c891f85b271db03bf9e769937a957900d67a2a2` |
| `switch/CarlNX/gta_sa.nro` (`v0.5.0 BETA`) | `8371a320c92071b831a77bb19f208a23fb66384091d10b05fe2c818f72473743` |
| `CarlNX_Installer_v0.5.0_win64.zip` | `7b86d9bfe1715c50e1dc94078d23861667e7451cefba24d29a4729fb518580c2` |
| `CarlNX_Installer_v0.5.0/CarlNX_Installer.exe` | `ed966eec598dd0f58a223d922989d2733707f8eb1bb2dd7670fc0b916a12859b` |

---

## 🐞 Masalah yang Diketahui

### Ditargetkan untuk `v0.7.0`
- Sesekali terjadi lonjakan frame akibat *render queue* (`rq_wait`) saat teleportasi peta, jepretan Kamera/Galeri, atau adegan padat hujan/alpha (terpisah dari *heap overrun* yang sudah diperbaiki di `v0.6.0`).
- Video intro/cutscene `.mpg` di `movies/` tetap dilewati secara default demi menjaga ukuran `.nro` dan stabilitas boot.

---

## 🛠️ Peta Jalan (Roadmap)

### Aktif & Mendatang
- **`v0.6.0 BETA` (Menu Debug, Walkman, Layar Sentuh & Dokumentasi)**
  - [x] **Menu Debug & Cheat** 2 kolom berkategori (`Player`, `Character`, `Wanted`, `Weapons`, `Vehicles`, `World`, `Ped/Traffic`, `Teleport`, `Settings`, `Audio`) + preferensi permanen di `settings.ini`
  - [x] **Ped Spawner & Player Skin Changer Aman** (dengan `RESTORE CJ`, pengaman *crash* *streaming*/pakaian & preset cepat)
  - [x] **Mode Walkman** (radio & User Tracks saat berjalan kaki) serta perbaikan pergantian lagu / *frame rate* User Tracks
  - [x] Dukungan **Layar Sentuh** Handheld untuk menu, peta & Menu Debug (`hidGetTouchScreenStates()` di C11)
  - [x] Perbaikan *heap overrun* pada *render queue* (`ES2Shader::Select()`) dengan kapasitas *queue* dinamis
  - [x] [Panduan **NRO-to-NSP Forwarder**](docs/nro-to-nsp-forwarder.md) lokal buatan pengguna (murni BYO keys; tidak pernah didistribusikan di sini)
  - [x] Sinkronisasi dokumentasi dwibahasa (`README.md` / `README_ID.md`)
  - [ ] QA akhir oleh beta tester, checksum rilis & tag `v0.6.0-beta`
- **`v0.7.0 BETA` (Grafis & Frame Pacing)**
  - [ ] Optimasi *frame pacing* Handheld (720p) & Docked (1080p), pengurangan lonjakan `rq_wait`, serta penyetelan 60 FPS di clock standar
- **`v0.8.0 – v1.0.0` (Feature Freeze, Riset CLEO, RC & Stabil)**
  - [ ] Penyisiran misi cerita penuh, kustomisasi *remapping* tombol, evaluasi **Gyro Aiming** opsional (`HidSixAxisSensorState` di C11), serta perombakan **CLEO** berbasis kolaborasi komunitas
- **`v1.0.1` (Dukungan CJK / Multi-Bahasa)**
  - [ ] Dukungan UTF-8/GBK pada `CText` + atlas font TTF dinamis (`stb_truetype` / FreeType)
- **`v1.2.0` (Gaya Menu PS2)**
  - [ ] Backport selektif aman C++98 untuk **PlayStation 2 Menu Style** + tata letak Display Settings dengan *fallback* GXT yang aman
- **Riset Jangka Panjang**
  - [ ] Evaluasi migrasi backend grafis **`deko3d`** & porting ModLoader

<details>
<summary><b>Rilis Selesai (v0.2.0 – v0.5.0 BETA)</b></summary>

- [x] **`v0.2.0 BETA`**: Perbaikan crash New Game, boot native di Switch, save atomik 8-slot `sdmc:/`, audio OpenAL Soft + Vorbis, User Tracks `dr_mp3`, kunci Joypad + ikon Switch Kenney, `carlnx.log`
- [x] **`v0.3.0 – v0.3.1 BETA`**: HD Rumble native `libnx`, basis `cdstream` stabil (`pread` + mutex), perbaikan double-free `CAETrackLoader`, keluar bersih ke `hbmenu` / HOME Menu
- [x] **`v0.4.0 BETA`**: Installer GUI Windows dwibahasa (**EN / ID**), paket aset murni **PS2 Visual Effects** opsional, **Menu Debug & Cheat** 2 kolom (`L3 + R3`), indikator nyawa NPC 3 segitiga saat *lock-on*, dukungan lokalisasi GXT terverifikasi, stabilitas *stress-test* 8+ jam
- [x] **`v0.4.1 BETA`**: Perbaikan kebocoran input Menu Debug, pemisahan kontrol kendaraan `R`/`A` dengan migrasi otomatis, perbaikan *prompt* Barbershop/Mod Shop/Wager, perbaikan menembak senjata ber-scope (`ZL` + `ZR`) & audio *quick-fire*, penyatuan versi `0.4.1` & rotasi `carlnx.prev.log`, splash intro RenderWare native & QR Komunitas 1:1 tajam lewat patcher BYOA TXD, serta installer `--noupx` tanpa *false flag*
- [x] **`v0.5.0 BETA`**: Perbaikan *stall* interior hening ~2,8 detik & format nama radio di log, OpenAL `48000 Hz` asli (`alsoft.ini`), *seek table* `dr_mp3`, 2D radial deadzone & pilihan layout `MODERN`/`PS2 CLASSIC`, analog `ZL`/`ZR` terkalibrasi, dukungan overlay **SaltyNX / Status Monitor** native C11, serta installer `--onedir` `.zip` dengan metadata PE & pemangkasan *payload* (`movies/` dievaluasi & ditunda)

</details>

---

## 🐛 Pelaporan Bug
Saat membuka *issue* untuk crash, *freeze*, atau bug audio, mohon sertakan:
1. Versi firmware Switch / Atmosphere, detail kartu microSD, dan profil clock (standar vs. OC).
2. Langkah jelas untuk mereproduksi masalah.
3. File `carlnx.log` (dan `carlnx.prev.log` jika crash) serta `carlnx_install.log` dari `sdmc:/switch/CarlNX/user/`.

---

## 🤝 Komunitas & Kredit

Kami menyambut **Beta Tester perangkat asli (real-hardware)** dan **Developer C++ / Switch Homebrew**! Harap baca [`CONTRIBUTING.md`](CONTRIBUTING.md) sebelum membuka Pull Request.

- **Discord** *(NS3DX+ / CarlNX)*: [https://discord.gg/zmZqHVWUhZ](https://discord.gg/zmZqHVWUhZ)
- **Saluran WhatsApp**: [https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L](https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L)
- **Grup WhatsApp**: [https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H](https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H)

### Kredit
- **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** — Dekompilasi C++ matching upstream untuk GTA: San Andreas PC v1.0
- **devkitPro / libnx** — Toolchain homebrew Nintendo Switch
- **OpenAL Soft** — Backend pemutaran audio
- **[MasaGratoR](https://github.com/masagrator)** — Protokol SaltyNX & Status Monitor Overlay
- **[Kenney](https://kenney.nl/assets/input-prompts)** — Ikon prompt input Nintendo Switch (`CC0`)
- **dr_mp3 (mackron)** — Dekoder MP3 single-header untuk User Tracks
- **Kishishako Magi / Holymagi (MoeDev / Project Ganton)** — Lead developer, porting Nintendo Switch & pemeliharaan
- **[FuraHan](https://github.com/FuraHan) (NS3DX+)** — Kontributor & pengujian beta (GInput, riset eksperimental ModLoader/CLEO)
- **Beta Tester & Komunitas** — **Poro**, **multifucctional**, **TwinFauza**, **StevensND** (referensi overlay homebrew SaltyNX), **Maulana Alif Ramadhan** (mod GXT Bahasa Indonesia yang diuji di CarlNX), serta komunitas NS3DX+ / CarlNX
- **Claude** — Kontributor AI (porting, arsitektur & bantuan kode)
- **Gemini** — Kontributor AI (*debugging*, analisis log telemetri & dokumentasi)

---

## 📄 Lisensi

- **CarlNX (Project Ganton)** lapisan platform Nintendo Switch (`port/linux/`), skrip build, perangkat installer BYOA (`tools/installer/`), dan dokumentasi:
  **Copyright © 2026 Kishishako Magi / Holymagi (Project Ganton)**
- **Basis Engine Upstream (`sa_modern`)**:
  Dibangun di atas **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** beserta para kontributornya.

Seluruh kode sumber asli dan perangkat di repositori ini merupakan perangkat lunak bebas berlisensi **GNU General Public License v3.0 or later (`GPL-3.0-or-later`)** — lihat file [LICENSE](LICENSE) untuk teks lengkapnya.

Lisensi ini **tidak** mencakup dan tidak memberikan hak apa pun atas:
- **Grand Theft Auto: San Andreas**: Seluruh file executable, data, audio, dan aset asli game adalah milik Rockstar Games dan Take-Two Interactive. Tidak ada file game berhak cipta atau ROM yang disertakan dalam repositori ini — **sepenuhnya BYOA**.
- **Pustaka & aset pihak ketiga**: Pustaka di `thirdparty/` (`zlib`, `libpng`, `libjpeg`, `dr_mp3`, dll.), `devkitPro`/`libnx`, `OpenAL Soft`, serta ikon input Switch **Kenney** (`CC0`) tetap tunduk pada lisensinya masing-masing.
