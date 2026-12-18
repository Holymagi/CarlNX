<div align="center">

<img src="https://files.catbox.moe/51ed1x.jpeg" alt="Logo CarlNX" width="420">

<h1>CarlNX (Project Ganton)</h1>

<p>
  <a href="README.md">🇬🇧 English</a> • <b>🇮🇩 Bahasa Indonesia</b>
</p>

<p>
  <b>Port Platform Native Open-Source Nintendo Switch (HorizonOS / ARM64) untuk Grand Theft Auto: San Andreas (PC v1.0)</b><br>
  Dibangun dengan C++98 / C11 (<code>libnx</code>), <code>OpenGL ES 3.2 (Mesa)</code>, dan <code>OpenAL Soft</code> — berbasis dekompilasi matching <a href="https://github.com/Almamu/sa_modern">Almamu/sa_modern</a>.
</p>

<p>
  <a href="https://github.com/Holymagi/CarlNX/releases/tag/v0.4.1-beta">
    <img src="https://img.shields.io/badge/Release-v0.4.1%20BETA-brightgreen?style=for-the-badge&logo=github" alt="v0.4.1 BETA">
  </a>
  <a href="LICENSE">
    <img src="https://img.shields.io/badge/License-GPL--3.0--or--later-orange?style=for-the-badge" alt="GPL-3.0-or-later">
  </a>
  <img src="https://img.shields.io/badge/Platform-Nintendo%20Switch-E60012?style=for-the-badge&logo=nintendoswitch&logoColor=white" alt="Nintendo Switch">
  <img src="https://img.shields.io/badge/Policy-100%25%20Gratis%20%7C%20BYOA-blue?style=for-the-badge" alt="Gratis & BYOA">
  <a href="https://discord.gg/zmZqHVWUhZ">
    <img src="https://img.shields.io/badge/Discord-Gabung%20Komunitas-5865F2?style=for-the-badge&logo=discord&logoColor=white" alt="Discord">
  </a>
</p>

<p>
  <a href="#-unduh--pemasangan">Unduh & Pemasangan</a> •
  <a href="#-status-saat-ini-v041-beta">Status</a> •
  <a href="#-arsitektur--build-dari-source">Build dari Source</a> •
  <a href="#-faq-dukungan-mod">FAQ Mod</a> •
  <a href="#-pemberitahuan-antivirus--checksum-sha-256">SHA-256</a> •
  <a href="#-roadmap">Roadmap</a> •
  <a href="#-komunitas--kredit">Kredit</a> •
  <a href="#-lisensi">Lisensi</a>
</p>

</div>

---

> [!WARNING]
> **Disclaimer, BYOA & Kebijakan Anti-Pembajakan**
> - **100% GRATIS, Non-Komersial & Open-Source (`GPL-3.0-or-later`):** Jangan pernah membayar untuk CarlNX atau mendistribusikannya di balik *paywall* / *shortlink*.
> - **Wajib BYOA (Bring Your Own Assets):** Tidak ada aset game berhak cipta milik Rockstar Games / Take-Two Interactive, berkas eksekusi asli, paket `.nsp`, atau `prod.keys` yang disimpan di repositori ini maupun di GitHub Releases. Kamu wajib menyediakan sendiri file **GTA: San Andreas PC v1.0** yang diperoleh secara legal.
> - **Batasan Dukungan:** Bantuan *troubleshooting* hanya diberikan untuk instalasi PC v1.0 bersih yang terverifikasi. Salinan bajakan atau yang sudah dimodifikasi berat bersifat **DWYOR** (*Do With Your Own Risk*).
> - *"NX"* merujuk sepenuhnya pada **Nintendo Switch** (nama kode konsol dari Nintendo) dan tidak berafiliasi dengan grup mana pun.

> [!IMPORTANT]
> **Wajib Title Takeover:** Selalu tahan tombol **`R`** saat membuka game Switch yang terpasang untuk masuk ke Homebrew Menu dengan **akses Full RAM**. **Applet Mode (Album) TIDAK didukung.**

---

## ✨ Fitur Utama (`v0.4.1 BETA`)
- **Perbaikan Kontrol & Pertarungan:** Memulihkan tembakan *scope* Rocket Launcher / Sniper Rifle (`ZL` + `ZR`), *lock-on* Heat-Seeker, dan audio *quick-fire*; memperbaiki *input bleed* pada Debug Menu (`L3 + R3`); memisahkan Look Right (`R`) dan Handbrake (`A`) pada kendaraan dengan migrasi otomatis; serta menyelaraskan tombol dan *prompt* di Barbershop, Wardrobe/Gym, Mod Shop, dan Wager.
- **Splash Intro Native & QR Komunitas (100% BYOA):** PC Installer `v0.4.1` otomatis mem-patch `models/txd/loadscs.txd` di folder target (`1024×1024` uncompressed BGRA via `carlnx_txd_patcher.py`) sehingga watermark CarlNX dan QR Komunitas 1:1 tampil tajam secara native melalui RenderWare tanpa konflik *blackscreen* OpenGL.
- **PC GUI Installer Lebih Bersih (`v0.4.1`):** Installer Windows *open-source* dwibahasa (**EN / ID**) yang dibangun tanpa UPX (`--noupx`) untuk menekan *false positive* antivirus, dengan validasi audio/pembajakan yang diperhalus (`>= 2.4 GB`, pengecekan *word-boundary*, `unins000` dihapus) agar instalasi bersih Steam/downgrade lolos tanpa salah deteksi.
- **Telemetri `v0.4.1` Terpadu & Logging Aman-Crash:** Banner *startup* tersinkronisasi (`CarlNX v0.4.1 BETA`) dengan rotasi otomatis `carlnx.log` → `carlnx.prev.log`.
- **58–60 FPS** di mode Handheld (OC ringan) / rata-rata **46–52 FPS** di *stock clock* dengan **stabilitas uji ketahanan 8+ jam**, 338 User Tracks MP3 (`dr_mp3`), opsi **PS2 Visual Effects** (tanpa penurunan FPS), **HD Rumble** native `libnx`, dan ikon Switch **Kenney CC0**.

---

## 📊 Status Saat Ini (`v0.4.1 BETA`)

| Komponen | Status | Detail |
| :--- | :---: | :--- |
| **Boot & Tampilan** | ✅ | Boot bersih via Title Takeover; auto-scale **720p Handheld / 1080p Docked**; *splash* intro RenderWare native |
| **In-Game / Free Roam** | ✅ | `cdstream` stabil (`pread` + mutex); 58–60 FPS (OC ringan) / rata-rata 46–52 FPS (*stock clock*) |
| **Audio (SFX, Dialog & Radio)** | ✅ | **OpenAL Soft 1.21.1 + Vorbis** menggunakan file `audio/` asli PC v1.0 |
| **User Track Player** | ✅ | Mendukung `.mp3` (`dr_mp3`), `.ogg`, dan `.wav` di `user/User Tracks/` |
| **Save / Load & Overwrite** | ✅ | Save atomik ke `sdmc:/` — seluruh **8 slot PC v1.0** (`GTASAsf1..8.b`) & `settings.ini` |
| **PC GUI Installer (`v0.4.1`)** | ✅ | Installer Windows dwibahasa **EN / ID** (`--noupx`), validasi PC v1.0 & 16-stream (`>= 2.4 GB`), patcher splash `loadscs.txd` BYOA |
| **PS2 Visual Effects** | ✅ | Paket aset opsional murni (`timecyc.dat`, `SEABED.IPL`, `effects.fxp`, `effectsPC.txd`) |
| **Debug & Cheat Menu** | ✅ | Tekan **`L3 + R3`** — *input bleed* sudah diperbaiki, nol beban FPS saat ditutup |
| **Kontrol, Combat & Rumble** | ✅ | HD Rumble, ikon Switch, `ZL` lock-on, senjata *scope* (`ZL` + `ZR`), pemisahan tombol kendaraan `R`/`A` & *prompt* toko |
| **Mod Manual & GXT** | ✅ | Mod pengganti file langsung (`gta3.img`, tekstur, data, `.gxt`) didukung |
| **CLEO & ModLoader (`.asi`)** | ❌ | Belum didukung di Switch (menunggu kontributor porting komunitas) |
| **Diagnostic Logger & Exit** | ✅ | `user/carlnx.log` aman dari crash (rotasi `carlnx.prev.log`) & keluar bersih ke `hbmenu` / HOME Menu |
| **Video Intro / Cutscene** | ⏸️ | Dilewati secara default (dijadwalkan ulang ke `v0.5.0` / evaluasi RC) |

---

## 🚀 Unduh & Pemasangan

### Persyaratan
- Nintendo Switch dengan **Atmosphere CFW**
- File game asli **GTA: San Andreas PC v1.0** (termasuk seluruh 16 file `audio/streams`, `>= 2.4 GB`)
- **Penyimpanan Disarankan:** **microSD kelas A2** berformat **FAT32** untuk kecepatan *random-read streaming* optimal dan stabilitas HorizonOS
- Rilis resmi hanya mendistribusikan **`.nro` saja** (bebas ketergantungan firmware, tanpa kunci keygen)

### Opsi 1: PC GUI Installer (Disarankan — Windows)
1. Unduh **`CarlNX_v0.4.1_BETA.zip`** dari [**GitHub Release v0.4.1 BETA**](https://github.com/Holymagi/CarlNX/releases/tag/v0.4.1-beta) lalu ekstrak.
2. Salin folder `switch/` ke *root* kartu microSD Switch kamu (`sdmc:/switch/CarlNX/gta_sa.nro`).
3. Jalankan **`CarlNX_Installer_v0.4.1.exe`** di Windows (mendukung pergantian bahasa langsung **EN / ID**).
4. Pilih folder **GTA: San Andreas PC v1.0** asli milikmu dan folder target SD Switch (`sdmc:/switch/CarlNX/`).
   - *Catatan:* Installer otomatis mem-patch salinan `models/txd/loadscs.txd` di kartu SD kamu dengan watermark intro CarlNX & QR Komunitas (file PC aslimu tidak pernah diubah).
5. *(Opsional)* Aktifkan **PS2 Visual Effects** dan/atau pilih folder **MP3 User Tracks** kamu.
6. Jalankan **CarlNX** melalui **Title Takeover**!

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
    ├── settings.ini         # Dibuat otomatis saat pertama kali dijalankan
    ├── carlnx.log           # Log diagnostik runtime (rotasi ke carlnx.prev.log)
    ├── carlnx_install.log   # Dibuat oleh CarlNX Installer
    └── GTASAsf1..8.b        # Slot savegame (kompatibel dengan PC v1.0)
```

</details>

### Kontrol Cepat
- **`L3 + R3`**: Buka / Tutup **Debug & Cheat Menu** 2 kolom
- **`ZL` / `ZR`**: Bidik / Lock-On (dengan indikator darah NPC 3 segitiga) & Tembak *(Jalan Kaki, termasuk senjata scope)*; Rem/Mundur & Gas *(Kendaraan)*
- **`L` / `R` / `A` (Kendaraan)**: Lihat Kiri (`L`), Lihat Kanan (`R`), Lihat Belakang (`L + R`), Rem Tangan (`A`)

---

## 🏗️ Arsitektur & Build dari Source

CarlNX menjaga kompatibilitas desktop upstream sembari mengisolasi kode khusus Nintendo Switch (`#ifdef __SWITCH__`) ke dalam lapisan platform yang bersih:
- **Inti Engine & Game (`src/Game/`)**: Dikompilasi ketat menggunakan `-std=gnu++98` (menyamai `sa_modern`).
- **Isolasi C11 HorizonOS (`port/linux/platform/switch_boot.c`)**: Mengisolasi header `libnx`, kueri sistem, dan HD Rumble (`HidVibrationDeviceHandle`) di balik *hook* `extern "C"` untuk menghindari konflik ABI C++98/C11.
- **Grafis, Streaming & Audio (`port/linux/`)**: SDL2 + Mesa `libdrm_nouveau` OpenGL ES 3.2 (RWMBR), `cdstream` asinkron (`pread` + mutex), OpenAL Soft 1.21.1 + Vorbis + User Tracks `dr_mp3`.
- **Tooling BYOA Open-Source (`tools/installer/`)**: Installer Python (`CustomTkinter` + `Pillow`) dan patcher *splash* RenderWare `.txd` yang sepenuhnya terbuka untuk diaudit.

### Cross-Compile `.nro` dengan devkitPro (`devkitA64`)
Pasang **devkitPro** (`switch-dev`, `switch-sdl2`, `switch-mesa`, `switch-openal`, `switch-libvorbis`, `switch-libpng`, `switch-libjpeg-turbo`, `switch-zlib`), lalu jalankan:

```bash
cmake -S port/linux -B build/switch \
  -DCMAKE_TOOLCHAIN_FILE=/opt/devkitpro/cmake/devkitA64.cmake \
  -DGTASA_PORT_AUDIO=openal \
  -DGTASA_PORT_USERTRACKS=drmp3 \
  -DCARLNX_BETA_BUILD=ON

cmake --build build/switch --target gta_sa_nro -j$(nproc)
```

File hasil build: `build/switch/gta_sa.nro`. Lihat [`CONTRIBUTING.md`](CONTRIBUTING.md) untuk gaya kode, alur *branch*, dan panduan Pull Request.

---

## 🧩 FAQ Dukungan Mod
- **Apakah mod pengganti file manual bisa berjalan?**
  **Bisa.** Penggantian skin/kendaraan di `models/gta3.img`, edit tekstur, penyesuaian file data, dan paket bahasa `.gxt` kustom dapat berjalan bila diterapkan langsung ke file PC v1.0 sebelum disalin ke Switch. *(Setup mod berat bersifat DWYOR dan umumnya berjalan di kisaran 38–45 FPS.)*
- **Apakah CLEO dan ModLoader (`.asi`) didukung?**
  **Belum.** Plugin `.asi` dikompilasi untuk Windows x86, sehingga dukungan native di Switch memerlukan upaya porting khusus dari kontributor.

---

## 🛡️ Pemberitahuan Antivirus & Checksum SHA-256

> [!NOTE]
> **Info False-Positive `CarlNX_Installer_v0.4.1.exe`:** Installer Windows dikemas dengan **PyInstaller (`--onefile --noupx`)** tanpa sertifikat *code-signing* berbayar. Kompresi UPX telah dinonaktifkan pada `v0.4.1` untuk meminimalkan deteksi palsu *(hasil VirusTotal: `2/69` — hanya `SecureAge` & `SentinelOne Static ML` heuristik/AI; Windows Defender dan 67 engine lainnya bersih)*.
> Kamu selalu bisa memeriksa atau menjalankan skrip open-source-nya langsung via Python: [`tools/installer/carlnx_installer.py`](tools/installer/carlnx_installer.py) (dan [`tools/installer/carlnx_txd_patcher.py`](tools/installer/carlnx_txd_patcher.py)). Peningkatan pengemasan lebih lanjut (`--onedir` / Nuitka) direncanakan untuk `v0.5.0`.

| File (`v0.4.1 BETA`) | SHA-256 |
| :--- | :--- |
| `CarlNX_Installer_v0.4.1.exe` | `da14bcdf4168b74a47b4a858b6f1bd61a8d8a5e613b92a91ea6ab9ffd6654529` |
| `switch/CarlNX/gta_sa.nro` | `3a2816806ec931ca1228423dbbed9cc6d49d621e5eeec21a2b98ca1bea167de5` |

---

## 🐞 Masalah yang Diketahui

### Ditargetkan untuk `v0.5.0`
- Tersendat / *input lag* berkala sekitar ~2,8 detik di dalam interior sunyi seperti rumah CJ (terkonfirmasi berasal dari *stall* audio/streaming di sisi port, bukan masalah format SD card).
- Sedikit kejanggalan format nama stasiun radio di dalam `carlnx.log`.

---

## 🛠️ Roadmap

### Aktif & Mendatang
- **`v0.5.0 BETA` (Kontrol, Audio, Stabilitas Interior & Overlay)**
  - [ ] Investigasi & perbaiki *stall* ~2,8 detik di interior sunyi (rumah CJ); haluskan transisi *sample-rate* `48000Hz` OpenAL / `dr_mp3` User Tracks
  - [ ] Kalibrasi penuh *deadzone* radial 2D Joy-Con / Pro Controller & opsi tata letak PS2 vs. Modern
  - [ ] Kompatibilitas overlay **SaltyNX** (telemetri FPS / resolusi / frame untuk Status Monitor & Ultrahand)
  - [ ] Mitigasi *false-positive* AV installer (`--onedir` / Nuitka) & evaluasi pemutaran `movies/`
- **`v0.6.0 BETA` (Perombakan Debug & Alur Forwarder)**
  - [ ] Debug & Cheat Menu berkategori + **Ped Spawner / Player Skin Changer** + penyimpanan konfigurasi permanen
  - [ ] Dukungan layar sentuh Handheld untuk menu & dokumentasi pembuatan **NRO-to-NSP Forwarder** mandiri secara lokal (wajib BYO keys; tidak pernah didistribusikan di sini)
- **`v0.7.0 BETA` (Grafis & Frame Pacing)**
  - [ ] Penyetelan *frame-pacing* Handheld (720p) & Docked (1080p), pengurangan *stall* *render-queue*, serta performa *stock clock*
- **`v0.8.0 – v1.0.0` (Feature Freeze, RC & Stabil)**
  - [ ] Pengujian menyeluruh misi cerita utama, *remapping* tombol kustom, evaluasi opsi **Gyro Aiming** (`libnx` six-axis)
- **`v1.0.1` (Dukungan CJK / Multi-Bahasa)**
  - [ ] Dukungan UTF-8/GBK di `CText` + atlas font TTF dinamis (`stb_truetype` / FreeType)
- **`v1.2.0` (Gaya Menu PS2)**
  - [ ] Backport selektif **PlayStation 2 Menu Style** + tata letak Display Settings dengan *fallback* GXT yang aman
- **Riset Jangka Panjang**
  - [ ] Evaluasi migrasi backend grafis **`deko3d`** & porting CLEO/ModLoader berbasis kolaborasi komunitas

<details>
<summary><b>Rilis Selesai (v0.2.0 – v0.4.1 BETA)</b></summary>

- [x] **`v0.2.0 BETA`**: Perbaikan crash New Game, boot asli Switch, save atomik 8 slot `sdmc:/`, audio OpenAL Soft + Vorbis, `dr_mp3` User Tracks, kunci Joypad + ikon Switch Kenney, `carlnx.log`
- [x] **`v0.3.0 – v0.3.1 BETA`**: HD Rumble native `libnx`, fondasi `cdstream` stabil (`pread` + mutex), perbaikan *double-free* `CAETrackLoader`, keluar bersih ke `hbmenu` / HOME Menu
- [x] **`v0.4.0 BETA`**: Windows GUI Installer dwibahasa (**EN / ID**), opsi aset murni **PS2 Visual Effects**, **Debug & Cheat Menu** 2 kolom (`L3 + R3`), indikator darah lock-on NPC 3 segitiga, dukungan lokalisasi GXT terverifikasi, stabilitas uji 8+ jam
- [x] **`v0.4.1 BETA`**: Perbaikan *input bleed* Debug Menu, pemisahan tombol kendaraan `R`/`A` dengan migrasi otomatis, perbaikan *prompt* Barbershop/Mod Shop/Wager, perbaikan tembakan senjata *scope* (`ZL` + `ZR`) & audio *quick-fire*, penyatuan versi `0.4.1` & rotasi `carlnx.prev.log`, splash intro RenderWare native & QR Komunitas tajam 1:1 via patcher TXD BYOA, serta installer `--noupx` dengan perbaikan salah deteksi

</details>

---

## 🐛 Pelaporan Bug
Saat membuka *issue* untuk crash, freeze, atau bug audio, mohon sertakan:
1. Versi firmware Switch / Atmosphere, detail kartu microSD, dan profil clock (*stock* vs. OC).
2. Langkah jelas untuk mereproduksi masalah.
3. File `carlnx.log` (dan `carlnx.prev.log` jika crash) serta `carlnx_install.log` dari `sdmc:/switch/CarlNX/user/`.

---

## 🤝 Komunitas & Kredit

Kami menyambut **Beta Tester perangkat asli (real-hardware)** dan **Developer C++ / Switch Homebrew**! Silakan baca [`CONTRIBUTING.md`](CONTRIBUTING.md) sebelum membuka Pull Request.

- **Discord** *(NS3DX+ / CarlNX)*: [https://discord.gg/zmZqHVWUhZ](https://discord.gg/zmZqHVWUhZ)
- **WhatsApp Channel**: [https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L](https://whatsapp.com/channel/0029VbEK9YIJJhzdSMyR4B3L)
- **WhatsApp Group**: [https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H](https://chat.whatsapp.com/LQ6Cns1es4vDcpIZIrSj9H)

### Kredit
- **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** — Dekompilasi matching C++ upstream untuk GTA: San Andreas PC v1.0
- **devkitPro / libnx** — Toolchain homebrew Nintendo Switch
- **OpenAL Soft** — Backend pemutaran audio
- **[Kenney](https://kenney.nl/assets/input-prompts)** — Ikon prompt input Nintendo Switch (`CC0`)
- **dr_mp3 (mackron)** — Dekoder MP3 single-header untuk User Tracks
- **Kishishako Magi / Holymagi (MoeDev / Project Ganton)** — Developer utama, port Nintendo Switch & pemeliharaan
- **[FuraHan](https://github.com/FuraHan) (NS3DX+)** — Kontributor & beta testing (GInput, riset eksperimental ModLoader/CLEO)
- **Beta Tester & Komunitas** — **Poro**, **multifucctional**, **StevensND** (tips SaltyNX), **Maulana Alif Ramadhan** (mod GXT Bahasa Indonesia yang diuji di CarlNX), dan komunitas NS3DX+ / CarlNX
- **Claude** — Kontributor AI (porting, arsitektur & bantuan kode)
- **Gemini** — Kontributor AI (debugging, analisis log telemetri & dokumentasi)

---

## 📄 Lisensi

- **CarlNX (Project Ganton)** — lapisan platform Nintendo Switch (`port/linux/`), skrip build, installer BYOA (`tools/installer/`), dan dokumentasi:
  **Copyright © 2026 Kishishako Magi / Holymagi (Project Ganton)**
- **Basis Engine Upstream (`sa_modern`)**:
  Dibangun di atas **[Almamu/sa_modern](https://github.com/Almamu/sa_modern)** beserta para kontributornya.

Seluruh kode sumber dan *tooling* asli dalam repositori ini merupakan perangkat lunak bebas di bawah lisensi **GNU General Public License v3.0 atau lebih baru (`GPL-3.0-or-later`)** — lihat file [LICENSE](LICENSE) untuk teks lengkapnya.

Lisensi ini **tidak** mencakup dan tidak memberikan hak atas:
- **Grand Theft Auto: San Andreas**: Seluruh berkas eksekusi, data, audio, dan aset asli game adalah milik Rockstar Games dan Take-Two Interactive. Tidak ada file game berhak cipta atau ROM di dalam repositori ini — **wajib BYOA**.
- **Pustaka & aset pihak ketiga**: Pustaka di `thirdparty/` (`zlib`, `libpng`, `libjpeg`, `dr_mp3`, dll.), `devkitPro`/`libnx`, `OpenAL Soft`, serta ikon tombol Switch dari **Kenney** (`CC0`) tetap tunduk pada lisensinya masing-masing.
